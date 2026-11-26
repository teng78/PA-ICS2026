#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <limits.h>
#include <stdint.h>

#define DATA_N 32
#define MOVE_N 16
#define OUTPUT_N 96

static size_t nr_cases;
static const char *current_function;
static const char *current_case;
static size_t current_a;
static size_t current_b;

/* Volatile function pointers make every check call the selected library
 * symbol even if a compiler is configured to recognize libc built-ins. */
static void *(*volatile call_memset)(void *, int, size_t) = memset;
static void *(*volatile call_memcpy)(void *, const void *, size_t) = memcpy;
static void *(*volatile call_memmove)(void *, const void *, size_t) = memmove;
static int (*volatile call_memcmp)(const void *, const void *, size_t) = memcmp;
static size_t (*volatile call_strlen)(const char *) = strlen;
static char *(*volatile call_strcpy)(char *, const char *) = strcpy;
static char *(*volatile call_strncpy)(char *, const char *, size_t) = strncpy;
static char *(*volatile call_strcat)(char *, const char *) = strcat;
static int (*volatile call_strcmp)(const char *, const char *) = strcmp;
static int (*volatile call_strncmp)(const char *, const char *, size_t) = strncmp;
static int (*volatile call_sprintf)(char *, const char *, ...) = sprintf;

static void print_size(size_t value) {
  char digits[3 * sizeof(size_t) + 1];
  size_t n = 0;
  do {
    digits[n++] = '0' + value % 10;
    value /= 10;
  } while (value != 0);
  while (n > 0) {
    putch(digits[--n]);
  }
}

static void begin_case(const char *function, const char *name,
    size_t a, size_t b) {
  current_function = function;
  current_case = name;
  current_a = a;
  current_b = b;
  nr_cases++;
}

static void fail_at(int line, const char *condition) {
  putstr("[klib-tests] FAIL function=");
  putstr(current_function);
  putstr(" case=");
  putstr(current_case);
  putstr(" case_no=");
  print_size(nr_cases);
  putstr(" a=");
  print_size(current_a);
  putstr(" b=");
  print_size(current_b);
  putstr(" line=");
  print_size((size_t)line);
  putstr(" check=");
  putstr(condition);
  putch('\n');
  halt(1);
}

#define CHECK(condition) \
  do { if (!(condition)) fail_at(__LINE__, #condition); } while (0)

static void pass_function(const char *function) {
  putstr("[klib-tests] ");
  putstr(function);
  putstr(" PASS\n");
}

static size_t raw_strlen(const char *s) {
  size_t n = 0;
  while (s[n] != '\0') n++;
  return n;
}

static int sign_of(int value) {
  return (value > 0) - (value < 0);
}

static void fill_bytes(uint8_t *data, size_t n, uint8_t value) {
  for (size_t i = 0; i < n; i++) data[i] = value;
}

static void reset_seq(uint8_t *data, size_t n) {
  for (size_t i = 0; i < n; i++) data[i] = (uint8_t)(i + 1);
}

static void check_seq(const uint8_t *data, size_t begin,
    size_t end, uint8_t first) {
  for (size_t i = begin; i < end; i++) {
    CHECK(data[i] == (uint8_t)(first + i - begin));
  }
}

static void check_eq(const uint8_t *data, size_t begin,
    size_t end, uint8_t expected) {
  for (size_t i = begin; i < end; i++) {
    CHECK(data[i] == expected);
  }
}

static void test_memset(void) {
  uint8_t data[DATA_N];

  for (size_t start = 0; start <= DATA_N; start++) {
    for (size_t len = 0; len <= DATA_N - start; len++) {
      begin_case("memset", "all legal intervals", start, len);
      reset_seq(data, DATA_N);
      void *ret = call_memset(data + start, 0xa5, len);
      CHECK(ret == data + start);
      check_seq(data, 0, start, 1);
      check_eq(data, start, start + len, 0xa5);
      check_seq(data, start + len, DATA_N, (uint8_t)(start + len + 1));
    }
  }

  begin_case("memset", "int value is converted to unsigned char", 0, DATA_N);
  call_memset(data, 0x1a5, DATA_N);
  check_eq(data, 0, DATA_N, 0xa5);
  pass_function("memset");
}

static void check_text_and_guard(const uint8_t *storage,
    const char *expected, size_t expected_len) {
  CHECK(storage[0] == 0xa5);
  for (size_t i = 0; i < expected_len; i++) {
    CHECK(storage[i + 1] == (uint8_t)expected[i]);
  }
  CHECK(storage[expected_len + 1] == '\0');
  for (size_t i = expected_len + 2; i < OUTPUT_N; i++) {
    CHECK(storage[i] == 0xa5);
  }
}

static void strcpy_case(const char *name, const char *src) {
  uint8_t storage[OUTPUT_N];
  size_t len = raw_strlen(src);
  begin_case("strcpy", name, len, 0);
  fill_bytes(storage, OUTPUT_N, 0xa5);
  char *dst = (char *)storage + 1;
  CHECK(call_strcpy(dst, src) == dst);
  check_text_and_guard(storage, src, len);
}

static void test_strcpy(void) {
  strcpy_case("empty string", "");
  strcpy_case("one character", "x");
  strcpy_case("ordinary string", "NJU ICS");
  strcpy_case("long string", "012345678901234567890123456789");
  pass_function("strcpy");
}

static void test_strncpy(void) {
  uint8_t dst[16];

  begin_case("strncpy", "zero length", 0, 0);
  fill_bytes(dst, sizeof(dst), 0xa5);
  CHECK(call_strncpy((char *)dst + 4, "abc", 0) == (char *)dst + 4);
  for (size_t i = 0; i < sizeof(dst); i++) CHECK(dst[i] == 0xa5);

  begin_case("strncpy", "short source is zero padded", 2, 5);
  fill_bytes(dst, sizeof(dst), 0xa5);
  CHECK(call_strncpy((char *)dst + 2, "ab", 5) == (char *)dst + 2);
  CHECK(dst[2] == 'a' && dst[3] == 'b');
  CHECK(dst[4] == 0 && dst[5] == 0 && dst[6] == 0);
  CHECK(dst[1] == 0xa5 && dst[7] == 0xa5);

  begin_case("strncpy", "source is truncated", 6, 3);
  fill_bytes(dst, sizeof(dst), 0xa5);
  CHECK(call_strncpy((char *)dst + 6, "abcdef", 3) == (char *)dst + 6);
  CHECK(dst[6] == 'a' && dst[7] == 'b' && dst[8] == 'c');
  CHECK(dst[5] == 0xa5 && dst[9] == 0xa5);

  begin_case("strncpy", "exact source length has no terminator", 1, 3);
  fill_bytes(dst, sizeof(dst), 0xa5);
  call_strncpy((char *)dst + 1, "abc", 3);
  CHECK(dst[1] == 'a' && dst[2] == 'b' && dst[3] == 'c');
  CHECK(dst[4] == 0xa5);

  begin_case("strncpy", "empty source pads whole range", 3, 6);
  fill_bytes(dst, sizeof(dst), 0xa5);
  call_strncpy((char *)dst + 3, "", 6);
  for (size_t i = 3; i < 9; i++) CHECK(dst[i] == 0);
  CHECK(dst[2] == 0xa5 && dst[9] == 0xa5);
  pass_function("strncpy");
}

static void strcat_case(const char *name, const char *initial,
    const char *suffix, const char *expected) {
  uint8_t storage[OUTPUT_N];
  size_t initial_len = raw_strlen(initial);
  size_t expected_len = raw_strlen(expected);
  begin_case("strcat", name, initial_len, raw_strlen(suffix));
  fill_bytes(storage, OUTPUT_N, 0xa5);
  char *dst = (char *)storage + 1;
  for (size_t i = 0; i <= initial_len; i++) dst[i] = initial[i];
  CHECK(call_strcat(dst, suffix) == dst);
  check_text_and_guard(storage, expected, expected_len);
}

static void test_strcat(void) {
  strcat_case("two empty strings", "", "", "");
  strcat_case("empty destination", "", "abc", "abc");
  strcat_case("empty source", "abc", "", "abc");
  strcat_case("ordinary concatenation", "NJU ", "ICS", "NJU ICS");
  pass_function("strcat");
}

static void test_memcpy(void) {
  uint8_t src[DATA_N];
  uint8_t dst[DATA_N];
  for (size_t i = 0; i < DATA_N; i++) src[i] = (uint8_t)(0x80 + i);

  for (size_t start = 0; start <= DATA_N; start++) {
    for (size_t len = 0; len <= DATA_N - start; len++) {
      begin_case("memcpy", "non-overlapping legal intervals", start, len);
      reset_seq(dst, DATA_N);
      CHECK(call_memcpy(dst + start, src, len) == dst + start);
      check_seq(dst, 0, start, 1);
      check_seq(dst, start, start + len, 0x80);
      check_seq(dst, start + len, DATA_N, (uint8_t)(start + len + 1));
      check_seq(src, 0, DATA_N, 0x80);
    }
  }
  pass_function("memcpy");
}

static void test_memmove(void) {
  uint8_t data[MOVE_N];
  uint8_t before[MOVE_N];

  for (size_t src = 0; src <= MOVE_N; src++) {
    for (size_t dst = 0; dst <= MOVE_N; dst++) {
      size_t src_room = MOVE_N - src;
      size_t dst_room = MOVE_N - dst;
      size_t max_len = src_room < dst_room ? src_room : dst_room;
      for (size_t len = 0; len <= max_len; len++) {
        begin_case("memmove", "all overlap directions", src, dst);
        reset_seq(data, MOVE_N);
        for (size_t i = 0; i < MOVE_N; i++) before[i] = data[i];
        CHECK(call_memmove(data + dst, data + src, len) == data + dst);
        for (size_t i = 0; i < MOVE_N; i++) {
          uint8_t expected = (i >= dst && i < dst + len) ?
              before[src + i - dst] : before[i];
          CHECK(data[i] == expected);
        }
      }
    }
  }
  pass_function("memmove");
}

static void strlen_case(const char *name, const char *input,
    size_t expected_len) {
  char data[40];
  char before[40];
  size_t input_len = raw_strlen(input);
  CHECK(input_len + 1 <= sizeof(data));
  for (size_t i = 0; i <= input_len; i++) data[i] = before[i] = input[i];
  begin_case("strlen", name, expected_len, 0);
  CHECK(call_strlen(data) == expected_len);
  for (size_t i = 0; i <= input_len; i++) CHECK(data[i] == before[i]);
}

static void test_strlen(void) {
  strlen_case("empty string", "", 0);
  strlen_case("one character", "x", 1);
  strlen_case("ordinary string", "hello", 5);
  strlen_case("boundary length", "01234567890123456789012345678901", 32);
  pass_function("strlen");
}

static void strcmp_case(const char *name, const char *lhs,
    const char *rhs, int expected_sign) {
  char a[40], b[40], before_a[40], before_b[40];
  size_t na = raw_strlen(lhs);
  size_t nb = raw_strlen(rhs);
  CHECK(na + 1 <= sizeof(a) && nb + 1 <= sizeof(b));
  for (size_t i = 0; i <= na; i++) a[i] = before_a[i] = lhs[i];
  for (size_t i = 0; i <= nb; i++) b[i] = before_b[i] = rhs[i];
  begin_case("strcmp", name, na, nb);
  CHECK(sign_of(call_strcmp(a, b)) == expected_sign);
  for (size_t i = 0; i <= na; i++) CHECK(a[i] == before_a[i]);
  for (size_t i = 0; i <= nb; i++) CHECK(b[i] == before_b[i]);
}

static void test_strcmp(void) {
  const char high[] = {(char)0x80, '\0'};
  const char low[] = {(char)0x7f, '\0'};
  strcmp_case("equal empty", "", "", 0);
  strcmp_case("equal ordinary", "abc", "abc", 0);
  strcmp_case("first byte smaller", "abc", "xbc", -1);
  strcmp_case("first byte greater", "xbc", "abc", 1);
  strcmp_case("last byte differs", "abc", "abd", -1);
  strcmp_case("shorter prefix", "ab", "abc", -1);
  strcmp_case("longer prefix", "abc", "ab", 1);
  strcmp_case("unsigned high byte", high, low, 1);
  pass_function("strcmp");
}

static void strncmp_case(const char *name, const char *lhs,
    const char *rhs, size_t n, int expected_sign) {
  char a[40], b[40], before_a[40], before_b[40];
  size_t na = raw_strlen(lhs);
  size_t nb = raw_strlen(rhs);
  CHECK(na + 1 <= sizeof(a) && nb + 1 <= sizeof(b));
  for (size_t i = 0; i <= na; i++) a[i] = before_a[i] = lhs[i];
  for (size_t i = 0; i <= nb; i++) b[i] = before_b[i] = rhs[i];
  begin_case("strncmp", name, n, 0);
  CHECK(sign_of(call_strncmp(a, b, n)) == expected_sign);
  for (size_t i = 0; i <= na; i++) CHECK(a[i] == before_a[i]);
  for (size_t i = 0; i <= nb; i++) CHECK(b[i] == before_b[i]);
}

static void test_strncmp(void) {
  const char high[] = {(char)0x80, '\0'};
  const char low[] = {(char)0x7f, '\0'};
  strncmp_case("zero length differing", "abc", "xyz", 0, 0);
  strncmp_case("equal prefix", "abc", "abc", 3, 0);
  strncmp_case("difference included", "abc", "abd", 3, -1);
  strncmp_case("difference excluded", "abc", "abd", 2, 0);
  strncmp_case("shorter prefix", "ab", "abc", 3, -1);
  strncmp_case("longer prefix", "abc", "ab", 3, 1);
  strncmp_case("unsigned high byte", high, low, 1, 1);
  strncmp_case("unsigned high byte reverse", low, high, 1, -1);
  strncmp_case("n extends past equal terminator", "abc", "abc", 20, 0);
  pass_function("strncmp");
}

static void memcmp_case(const char *name, const uint8_t *lhs,
    const uint8_t *rhs, size_t total_len, size_t n, int expected_sign) {
  uint8_t a[16], b[16], before_a[16], before_b[16];
  CHECK(total_len <= sizeof(a) && n <= total_len);
  for (size_t i = 0; i < total_len; i++) {
    a[i] = before_a[i] = lhs[i];
    b[i] = before_b[i] = rhs[i];
  }
  begin_case("memcmp", name, total_len, n);
  CHECK(sign_of(call_memcmp(a, b, n)) == expected_sign);
  for (size_t i = 0; i < total_len; i++) {
    CHECK(a[i] == before_a[i]);
    CHECK(b[i] == before_b[i]);
  }
}

static void test_memcmp(void) {
  const uint8_t same_a[] = {1, 2, 3, 4};
  const uint8_t same_b[] = {1, 2, 3, 4};
  const uint8_t first_small[] = {1, 9, 9, 9};
  const uint8_t first_large[] = {2, 0, 0, 0};
  const uint8_t last_small[] = {1, 2, 3, 4};
  const uint8_t last_large[] = {1, 2, 3, 5};
  const uint8_t high[] = {0x80};
  const uint8_t low[] = {0x7f};
  memcmp_case("zero length", first_small, first_large, 4, 0, 0);
  memcmp_case("equal bytes", same_a, same_b, 4, 4, 0);
  memcmp_case("first byte smaller", first_small, first_large, 4, 4, -1);
  memcmp_case("first byte greater", first_large, first_small, 4, 4, 1);
  memcmp_case("last byte differs", last_small, last_large, 4, 4, -1);
  memcmp_case("difference outside length", last_small, last_large, 4, 3, 0);
  memcmp_case("unsigned high byte", high, low, 1, 1, 1);
  memcmp_case("unsigned high byte reverse", low, high, 1, 1, -1);
  pass_function("memcmp");
}

static void verify_sprintf(uint8_t *storage, int ret,
    const char *expected) {
  size_t len = raw_strlen(expected);
  CHECK(ret == (int)len);
  check_text_and_guard(storage, expected, len);
}

#define SPRINTF_CASE(name, expected, ...) \
  do { \
    uint8_t storage[OUTPUT_N]; \
    fill_bytes(storage, OUTPUT_N, 0xa5); \
    begin_case("sprintf", name, 0, 0); \
    int ret = call_sprintf((char *)storage + 1, __VA_ARGS__); \
    verify_sprintf(storage, ret, expected); \
  } while (0)

static void test_sprintf(void) {
  SPRINTF_CASE("string", "hello", "%s", "hello");
  SPRINTF_CASE("empty string", "", "%s", "");
  SPRINTF_CASE("positive integer", "123", "%d", 123);
  SPRINTF_CASE("negative integer", "-123", "%d", -123);
  SPRINTF_CASE("zero", "0", "%d", 0);
  SPRINTF_CASE("INT_MAX", "2147483647", "%d", INT_MAX);
  SPRINTF_CASE("INT_MIN", "-2147483648", "%d", INT_MIN);
  SPRINTF_CASE("mixed formats", "NJU 2026", "%s %d", "NJU", 2026);
  SPRINTF_CASE("literal percent", "%", "%%");
  SPRINTF_CASE("multiple formats", "7:PA:-8", "%d:%s:%d", 7, "PA", -8);
  pass_function("sprintf");
}

int main(void) {
  test_memset();
  test_strcpy();
  test_strncpy();
  test_strcat();
  test_memcpy();
  test_memmove();
  test_strlen();
  test_strcmp();
  test_strncmp();
  test_memcmp();
  test_sprintf();

  putstr("[klib-tests] ALL PASS, cases=");
  print_size(nr_cases);
  putch('\n');
  return 0;
}
