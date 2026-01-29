#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

typedef enum COLOR {
  Black,
  Red,
  Green,
  Yellow,
  Blue,
  Magenta,
  Cyan,
  White
} Color;

typedef struct OPTIONS {
  int wpm;
  Color color;
  int focus;
} Options;

int msleep(long ms) {
  struct timespec ts;
  int res;

  if (ms < 0) {
    errno = EINVAL;
    return -1;
  }

  ts.tv_sec = ms / 1000;
  ts.tv_nsec = (ms % 1000) * 1000000;

  do {
    res = nanosleep(&ts, &ts);
  } while (res && errno == EINTR);

  return res;
}

void slice(const char *str, char *result, size_t start, size_t end) {
  strncpy(result, str + start, end - start);
  result[end - start] = 0;
}

void read_options(Options *o, int argc, char **argv) {

  for (int i = 0; i < argc; i++) {

    if (i < argc - 1) {
      if (strcmp(argv[i], "--wpm") == 0) {
        o->wpm = atoi(argv[i + 1]);
        i++;
      } else if (strcmp(argv[i], "--color") == 0) {
        o->color = atoi(argv[i + 1]);
        i++;
      }
    }

    if (strcmp(argv[i], "--no-focus") == 0) {
      o->focus = 0;
    }
  }
}

int calculate_wrapped_size(int original) { return original + 10; }
void wrap_with_color(char *out, int out_size, char *str, Color color) {
  snprintf(out, out_size, "\e[9%dm%s\e[39m", color, str);
}
void wrap_char_with_color(char *out, int out_size, char c, Color color) {
  snprintf(out, out_size, "\e[9%dm%c\e[0m", color, c);
}

int main(int argc, char **argv) {

  Options o = {.wpm = 300, .color = Magenta, .focus = 1};
  read_options(&o, argc, argv);

  if (isatty(fileno(stdin))) {
    printf("Use standard input to call me!!");
    return 1;
  }

  printf("\e[?25l\e[1;1H\e[2J");
  fflush(stdout);

  char word[256] = "";
  char left[128] = "";
  char right[128] = "";
  char buffer[256] = "";

  int c = 1;
  int b_size = 256;

  char *word_buffer = malloc(sizeof(char) * b_size);

  while (c > 0) {

    int i = 0;

    while ((c = fgetc(stdin)) != EOF && !isspace(c)) {
      if (c == '\b') {
        if (i > 0)
          i--;
        continue;
      }
      word_buffer[i++] = c;
    }
    word_buffer[i] = 0;

    if (i > 0) {

      struct winsize w;
      ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

      int len = i;
      slice(word_buffer, left, 0, (len / 2));
      slice(word_buffer, right, (len / 2), len);

      int j;

      if (o.focus) {
        int wrapped_size = calculate_wrapped_size(1);
        char *wrapped = malloc(sizeof(char) * wrapped_size);
        wrap_char_with_color(wrapped, wrapped_size, right[0], o.color);

        j = snprintf(buffer, 256, "\e[2K\r\e[%d;%dH%s%s%s", w.ws_row / 2,
                     (w.ws_col - len) / 2, left, wrapped, right + 1);

      } else {
        j = snprintf(buffer, 256, "\e[2K\r\e[%d;%dH%s%c%s", w.ws_row / 2,
                     (w.ws_col - len) / 2, left, right[0], right + 1);
      }
      write(STDOUT_FILENO, buffer, j);

      msleep(60000 / o.wpm);
    }
  }

  printf("\e[?25h\n");
  return 0;
}
