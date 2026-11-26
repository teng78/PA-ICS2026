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

#include "sdb.h"

#define NR_WP 32
typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  char expr[256];
  word_t old_value;
} WP;
static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}
WP* new_wp() {
  Assert(free_ != NULL, "No free watchpoint");

  WP *wp = free_;
  free_ = free_->next;

  wp->next = head;
  head = wp;

  return wp;
}

void free_wp(WP *wp) {
  Assert(wp != NULL, "wp is NULL");

  if (head == wp) {
    head = head->next;
  }
  else {
    WP *p = head;

    while (p != NULL && p->next != wp) {
      p = p->next;
    }

    Assert(p != NULL, "watchpoint not found");

    p->next = wp->next;
  }

  wp->next = free_;
  free_ = wp;
}
/* TODO: Implement the functionality of watchpoint */
bool add_watchpoint(char *e) {
  if (e == NULL) {
    return false;
  }

  bool success = false;
  word_t value = expr(e, &success);

  if (!success) {
    return false;
  }

  WP *wp = new_wp();

  if (strlen(e) >= sizeof(wp->expr)) {
    free_wp(wp);
    return false;
  }

  strcpy(wp->expr, e);
  wp->old_value = value;

  printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
  printf("Initial value: %u\n", (unsigned)wp->old_value);

  return true;
}

bool delete_watchpoint(int no) {
  WP *p = head;

  while (p != NULL) {
    if (p->NO == no) {
      free_wp(p);
      return true;
    }

    p = p->next;
  }

  return false;
}

void print_watchpoints(void) {
  if (head == NULL) {
    printf("No watchpoints.\n");
    return;
  }

  printf("Num\tValue\tExpression\n");

  WP *p = head;

  while (p != NULL) {
    printf("%d\t%u\t%s\n",
        p->NO,
        (unsigned)p->old_value,
        p->expr);

    p = p->next;
  }
}

bool check_watchpoints(void) {
  bool triggered = false;
  WP *p = head;

  while (p != NULL) {
    bool success = false;
    word_t new_value = expr(p->expr, &success);

    if (success && new_value != p->old_value) {
      printf("Watchpoint %d triggered: %s\n", p->NO, p->expr);
      printf("Old value = %u\n", (unsigned)p->old_value);
      printf("New value = %u\n", (unsigned)new_value);

      p->old_value = new_value;
      triggered = true;
    }

    p = p->next;
  }

  return triggered;
}
