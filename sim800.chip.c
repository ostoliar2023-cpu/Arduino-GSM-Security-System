// Емулятор SIM800 для Wokwi (достатній для TinyGSM: init + sendSMS)
#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  uart_dev_t uart;
  timer_t timer;
  char line[160];
  int len;
  bool sms_mode;
  bool echo;
  char phone[32];
  char out[96];
} chip_t;

static void reply(chip_t *c, const char *s) {
  strncpy(c->out, s, sizeof(c->out) - 1);
  c->out[sizeof(c->out) - 1] = 0;
  timer_start(c->timer, 20000, false);   // відповідь через 20 мс
}

static void on_timer(void *ud) {
  chip_t *c = (chip_t *)ud;
  uart_write(c->uart, (uint8_t *)c->out, strlen(c->out));
}

static void handle(chip_t *c, const char *cmd) {
  printf("[SIM800] <- %s\n", cmd);

  if (strcmp(cmd, "ATE0") == 0)              { c->echo = false; reply(c, "\r\nOK\r\n"); }
  else if (strcmp(cmd, "ATE1") == 0)         { c->echo = true;  reply(c, "\r\nOK\r\n"); }
  else if (strncmp(cmd, "AT+CPIN?", 8) == 0) reply(c, "\r\n+CPIN: READY\r\n\r\nOK\r\n");
  else if (strncmp(cmd, "AT+CREG?", 8) == 0) reply(c, "\r\n+CREG: 0,1\r\n\r\nOK\r\n");
  else if (strncmp(cmd, "AT+CSQ", 6) == 0)   reply(c, "\r\n+CSQ: 20,0\r\n\r\nOK\r\n");
  else if (strncmp(cmd, "AT+CMGS=", 8) == 0) {
    char *a = strchr(cmd, '"');
    char *b = a ? strchr(a + 1, '"') : NULL;
    c->phone[0] = 0;
    if (a && b) {
      int n = (int)(b - a - 1);
      if (n > 31) n = 31;
      memcpy(c->phone, a + 1, n);
      c->phone[n] = 0;
    }
    c->sms_mode = true;
    c->len = 0;
    reply(c, "\r\n> ");
  }
  else reply(c, "\r\nOK\r\n");   // AT, CMGF, CSCS, CMEE, CLTS тощо
}

static void on_rx(void *ud, uint8_t b) {
  chip_t *c = (chip_t *)ud;

  if (c->sms_mode) {
    if (b == 26) {                         // Ctrl+Z — кінець SMS
      c->line[c->len] = 0;
      printf("[SIM800] >>> SMS на %s: %s\n", c->phone, c->line);
      c->len = 0;
      c->sms_mode = false;
      reply(c, "\r\n+CMGS: 1\r\n\r\nOK\r\n");
    } else if (c->len < 159) {
      c->line[c->len++] = b;
    }
    return;
  }

  if (b == '\r' || b == '\n') {
    if (c->len == 0) return;
    c->line[c->len] = 0;
    c->len = 0;
    handle(c, c->line);
    return;
  }
  if (c->len < 159) c->line[c->len++] = b;
}

void chip_init(void) {
  chip_t *c = (chip_t *)calloc(1, sizeof(chip_t));
  c->timer = timer_init(&(timer_config_t){ .callback = on_timer, .user_data = c });
  c->uart = uart_init(&(uart_config_t){
    .tx = pin_init("TX", INPUT_PULLUP),
    .rx = pin_init("RX", INPUT),
    .baud_rate = 9600,
    .rx_data = on_rx,
    .user_data = c,
  });
  printf("[SIM800] емулятор запущено\n");
}