/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include <isa.h>
#include <memory/vaddr.h>
/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
enum {
    TK_NOTYPE = 256,
    TK_EQ,
    TK_NEQ,
    TK_AND,
    TK_DEC,
    TK_HEX,
    TK_REG,
    TK_NEG,
    TK_DEREF,
};
static struct rule {
    const char *regex;
    int token_type;
} rules[] = {
    {" +", TK_NOTYPE},

    {"==", TK_EQ},
    {"!=", TK_NEQ},
    {"&&", TK_AND},

    {"0[xX][0-9a-fA-F]+[uU]?", TK_HEX},
    {"\\$[a-zA-Z0-9]+", TK_REG},

    {"\\+", '+'},
    {"-", '-'},
    {"\\*", '*'},
    {"/", '/'},
    {"\\(", '('},
    {"\\)", ')'},

    {"[0-9]+[uU]?", TK_DEC},
};
#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
    int i;
    char error_msg[128];
    int ret;

    for (i = 0; i < NR_REGEX; i ++) {
        ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
        if (ret != 0) {
            regerror(ret, &re[i], error_msg, 128);
            panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
        }
    }
}

typedef struct token {
    int type;
    char str[32];
} Token;
#define MAX_TOKENS 65536
static Token tokens[MAX_TOKENS] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
    int position = 0;
    int i;
    regmatch_t pmatch;

    nr_token = 0;

    while (e[position] != '\0') {
        /* Try all rules one by one. */
        for (i = 0; i < NR_REGEX; i ++) {
            if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
                char *substr_start = e + position;
                int substr_len = pmatch.rm_eo;

                Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
                        i, rules[i].regex, position, substr_len, substr_len, substr_start);

                position += substr_len;

                /* TODO: Now a new token is recognized with rules[i]. Add codes
                 * to record the token in the array `tokens'. For certain types
                 * of tokens, some extra actions should be performed.
                 */
                if (rules[i].token_type != TK_NOTYPE) {
                    if (nr_token >= MAX_TOKENS) {
                        printf("Too many tokens\n");
                        return false;
                    }
                }
                switch (rules[i].token_type) {
                    case TK_NOTYPE:
                        break;

                    case TK_DEC:
                    case TK_HEX:
                    case TK_REG:
                        tokens[nr_token].type = rules[i].token_type;

                        if (substr_len >= sizeof(tokens[nr_token].str)) {
                            printf("Token too long\n");
                            return false;
                        }

                        strncpy(tokens[nr_token].str, substr_start, substr_len);
                        tokens[nr_token].str[substr_len] = '\0';

                        nr_token++;
                        break;
                    default:
                        tokens[nr_token].type = rules[i].token_type;
                        tokens[nr_token].str[0] = '\0';
                        nr_token++;
                        break;
                }

                break;
            }
        }

        if (i == NR_REGEX) {
            printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
            return false;
        }
    }
    for (int i = 0; i < nr_token; i++) {
        bool unary = false;

        if (i == 0) {
            unary = true;
        }
        else {
            int prev = tokens[i - 1].type;

            if (prev != TK_DEC &&
                    prev != TK_HEX &&
                    prev != TK_REG &&
                    prev != ')') {
                unary = true;
            }
        }

        if (tokens[i].type == '-' && unary) {
            tokens[i].type = TK_NEG;
        }

        if (tokens[i].type == '*' && unary) {
            tokens[i].type = TK_DEREF;
        }
    }
    return true;
}
static bool check_parentheses(int p, int q) {
    int depth = 0;
    bool outer = (tokens[p].type == '(' && tokens[q].type == ')');

    for (int i = p; i <= q; i++) {
        if (tokens[i].type == '(') {
            depth++;
        }
        else if (tokens[i].type == ')') {
            depth--;
        }

        Assert(depth >= 0, "bad expression");

        if (depth == 0 && i < q) {
            outer = false;
        }
    }

    Assert(depth == 0, "bad expression");

    return outer;
}
static int precedence(int type) {
    if (type == TK_AND) {
        return 1;
    }

    if (type == TK_EQ || type == TK_NEQ) {
        return 2;
    }

    if (type == '+' || type == '-') {
        return 3;
    }

    if (type == '*' || type == '/') {
        return 4;
    }

    return -1;
}
static int find_main_op(int p, int q) {
    int op = -1;
    int min_prec = 100;
    int depth = 0;

    for (int i = p; i <= q; i++) {
        if (tokens[i].type == '(') {
            depth++;
            continue;
        }

        if (tokens[i].type == ')') {
            depth--;
            continue;
        }

        if (depth != 0) {
            continue;
        }

        int prec = precedence(tokens[i].type);

        if (prec!= -1 && prec <= min_prec) {
            min_prec = prec;
            op = i;
        }
    }

    return op;
}
static word_t eval(int p, int q) {
    if (p > q) {
        Assert(0, "bad expression");
    }

   if (p == q) {
  if (tokens[p].type == TK_DEC) {
    return (word_t)strtoul(tokens[p].str, NULL, 10);
  }

  if (tokens[p].type == TK_HEX) {
    return (word_t)strtoul(tokens[p].str, NULL, 16);
  }

  if (tokens[p].type == TK_REG) {
    bool success = false;
    word_t value = isa_reg_str2val(tokens[p].str, &success);
    Assert(success, "bad register");
    return value;
  }

  Assert(0, "bad expression");
}
    if (check_parentheses(p, q)) {
        return eval(p + 1, q - 1);
    }
    int op = find_main_op(p, q);

    if (op == -1) {
        if (tokens[p].type == TK_NEG) {
            return 0 - eval(p + 1, q);
        }

        if (tokens[p].type == TK_DEREF) {
            word_t addr = eval(p + 1, q);
            return vaddr_read(addr, 4);
        }

        Assert(0, "bad expression");
    }

    if (tokens[op].type == TK_AND) {
        word_t val1 = eval(p, op - 1);

        if (val1 == 0) {
            return 0;
        }

        word_t val2 = eval(op + 1, q);
        return val2 != 0;
    }

    word_t val1 = eval(p, op - 1);
    word_t val2 = eval(op + 1, q);

    switch (tokens[op].type) {
        case '+':
            return val1 + val2;

        case '-':
            return val1 - val2;

        case '*':
            return val1 * val2;

        case '/':
            Assert(val2 != 0, "division by zero");
            return val1 / val2;

        case TK_EQ:
            return val1 == val2;

        case TK_NEQ:
            return val1 != val2;

        default:
            Assert(0, "bad operator");
    }

    return 0;
}
    word_t expr(char *e, bool *success) {
        if (!make_token(e)) {
            *success = false;
            return 0;
        }

        if (nr_token == 0) {
            *success = false;
            return 0;
        }

        *success = true;
        return eval(0, nr_token - 1);
    }
