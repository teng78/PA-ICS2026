#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <limits.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

typedef void (*write_char_t)(char ch, void *context);

typedef struct {
  write_char_t write_char;
  void *context;
  int count;
} Output;

typedef struct {
  char *next;
} StringOutput;

static void output_char(Output *out, char ch) {
  out->write_char(ch, out->context);
  out->count++;
}

static void write_to_string(char ch, void *context) {
  StringOutput *out = context;
  *out->next++ = ch;
}

static void write_to_console(char ch, void *context) {
  (void)context;
  putch(ch);
}

static void output_unsigned(Output *out, unsigned int value,
    unsigned int base) {
  static const char digits_table[] = "0123456789abcdef";
  char digits[sizeof(unsigned int) * CHAR_BIT];
  size_t nr_digits = 0;

  do {
    digits[nr_digits++] = digits_table[value % base];
    value /= base;
  } while (value != 0);

  while (nr_digits > 0) {
    output_char(out, digits[--nr_digits]);
  }
}

static int format(Output *out, const char *fmt, va_list ap) {
  out->count = 0;

  while (*fmt != '\0') {
    if (*fmt != '%') {
      output_char(out, *fmt++);
      continue;
    }

    fmt++;
    if (*fmt == 's') {
      const char *s = va_arg(ap, const char *);
      while (*s != '\0') {
        output_char(out, *s++);
      }
      fmt++;
    }
    else if (*fmt == 'c') {
      output_char(out, (char)va_arg(ap, int));
      fmt++;
    }
    else if (*fmt == 'd') {
      int value = va_arg(ap, int);
      unsigned int magnitude;

      if (value < 0) {
        output_char(out, '-');
        magnitude = 0u - (unsigned int)value;
      }
      else {
        magnitude = (unsigned int)value;
      }
      output_unsigned(out, magnitude, 10);
      fmt++;
    }
    else if (*fmt == 'u') {
      output_unsigned(out, va_arg(ap, unsigned int), 10);
      fmt++;
    }
    else if (*fmt == 'x') {
      output_unsigned(out, va_arg(ap, unsigned int), 16);
      fmt++;
    }
    else if (*fmt == '%') {
      output_char(out, '%');
      fmt++;
    }
    else {
      output_char(out, '%');
      if (*fmt != '\0') {
        output_char(out, *fmt++);
      }
    }
  }

  return out->count;
}

int printf(const char *fmt, ...) {
  Output out = { .write_char = write_to_console, .context = NULL };
  va_list ap;
  va_start(ap, fmt);
  int result = format(&out, fmt, ap);
  va_end(ap);
  return result;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  StringOutput string_out = { .next = out };
  Output output = {
    .write_char = write_to_string,
    .context = &string_out,
  };
  int result = format(&output, fmt, ap);
  *string_out.next = '\0';
  return result;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int result = vsprintf(out, fmt, ap);
  va_end(ap);
  return result;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  panic("Not implemented");
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  panic("Not implemented");
}

#endif
