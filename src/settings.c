// SPDX-License-Identifier: GPL-2.0-or-later
// KiloBaud-Modem, 2026-12-29. Per-line factory settings and information.
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"

struct kb_settings {
  char identity[8][128];
  char country[3];
  char profile[256];
};

struct keys_seen {
  unsigned char identity[8];
  unsigned char country;
  unsigned char profile;
  unsigned char reg[S_REG_MAX_ARRAY_SIZE];
  unsigned char option[13];
};

/* A small decimal parser shared by register keys and byte-sized settings. */
static int number(const char *text) {
  int value = 0;
  if (!*text) return -1;
  while (*text) {
    if (*text < '0' || *text > '9') return -1;
    value = value * 10 + *text++ - '0';
    if (value > 255) return -1;
  }
  return value;
}

static char *trim(char *text) {
  text += strspn(text, " \t");
  size_t n = strlen(text);
  while (n && (text[n-1] == ' ' || text[n-1] == '\t'))
    text[--n] = 0;
  return text;
}

static int profile_name(struct kb_settings *settings, const char *path, int line) {
  if (!*path) return 0;
  if (*path != '/') return -1;
  const char *token = strstr(path, "{line}");
  int size = sizeof(settings->profile);
  int len;
  if (token) {
    if (strstr(token + 6, "{line}")) return -1;
    len = snprintf(settings->profile, size, "%.*s%d%s",
                   (int)(token - path), path, line, token + 6);
  } else if (line) {
    len = snprintf(settings->profile, size, "%s.%d", path, line);
  } else {
    len = snprintf(settings->profile, size, "%s", path);
  }
  return len > 0 && len < size && !strpbrk(settings->profile, "{}") ? 0 : -1;
}

static int parse_setting(modem_config *c, char *key, int line, struct keys_seen *seen) {
  key = trim(key);
  if (!*key || *key == '#') return 0;
  char *value = strchr(key, '=');
  if (!value) return -1;
  *value++ = 0;
  trim(key);
  value = trim(value);
  if (strchr(value, '\t')) return -1;

  if (!strncmp(key, "ati", 3)) {
    int n = number(key + 3);
    if (n < 0 || n > 7 || seen->identity[n]++ ||
        strlen(value) >= sizeof(c->settings->identity[n])) return -1;
    strcpy(c->settings->identity[n], value);
    return 0;
  }
  if (!strcmp(key, "country")) {
    if (seen->country++ || strlen(value) != 2 ||
        strspn(value, "0123456789ABCDEFabcdef") != 2) return -1;
    for (int i = 0; i < 2; ++i)
      c->settings->country[i] = (char)toupper((unsigned char)value[i]);
    c->settings->country[2] = '\0';
    return 0;
  }
  if (!strcmp(key, "profile_path")) {
    if (seen->profile++) return -1;
    return profile_name(c->settings, value, line);
  }

  int v = number(value);
  if (v < 0) return -1;
  if (key[0] == 's' && key[1] >= '0' && key[1] <= '9') {
    int n = number(key + 1);
    if (n < 0 || (n > S_REG_INACTIVITY_TIME && n != S_REG_EXTENDED_RESULTS)
        || seen->reg[n]++) return -1;
    c->s[n] = v;
    return 0;
  }
  const struct {
    const char *name;
    int *field;
    int max;
    int invert;
  } options[] = {
    {"echo",    &c->is_echo,             1, 0},
    {"quiet",   &c->send_responses,      1, 1},
    {"verbose", &c->text_responses,      1, 0},
    {"w",       &c->connect_response,    2, 0},
    {"x",       &c->response_code_level, 4, 0},
    {"carrier", &c->force_dcd,           1, 1},
    {"dtr",     &c->dtr_mode,            3, 0},
    {"flow",    &c->flow_mode,           6, 0},
    {"volume",  &c->speaker_volume,      3, 0},
    {"speaker", &c->speaker_mode,        3, 0},
    {"exclusive", &c->dce_data.exclusive, 1, 0},
    {"diagnostics", &c->dce_data.diagnostics, 1, 0},
    {"startup", &c->startup_profile,     1, 0},
  };
  _Static_assert(sizeof(seen->option) == sizeof(options)/sizeof(options[0]),
                 "Keep one duplicate check per setting");
  for (size_t i = 0; i < sizeof(options)/sizeof(options[0]); ++i) {
    if (strcmp(key, options[i].name)) continue;
    if (v > options[i].max || seen->option[i]++) return -1;
    if (options[i].field == &c->flow_mode && (v == 1 || v == 2)) return -1;
    *options[i].field = options[i].invert ? !v : v;
    return 0;
  }
  return -1;
}

int kb_load_settings(modem_config *cfg, const char *path, int line) {
  if (!path) return 0;
  FILE *file = fopen(path, "rb");
  if (!file) {
    perror(path);
    return -1;
  }
  modem_config staged = *cfg;
  staged.settings = calloc(1, sizeof(*staged.settings));
  if (!staged.settings) {
    fclose(file);
    return -1;
  }
  struct keys_seen seen = {0};
  char buf[512];
  size_t used = 0;
  unsigned row = 1;
  for (;;) {
    int ch = fgetc(file);
    if (ch == '\n' || ch == EOF) {
      if (ferror(file)) goto fail;
      if (used && buf[used - 1] == '\r') --used;
      buf[used] = 0;
      if (strchr(buf, '\r') || parse_setting(&staged, buf, line, &seen)) goto fail;
      if (ch == EOF) break;
      ++row;
      used = 0;
    } else {
      if (used == sizeof(buf) - 1 ||
          ((ch < 32 || ch > 126) && ch != '\t' && ch != '\r')) goto fail;
      buf[used++] = ch;
    }
  }
  fclose(file);
  if (!strcmp(staged.settings->profile, path)) {
    fprintf(stderr, "%s: profile storage must differ from factory settings\n", path);
    free(staged.settings);
    return -1;
  }
  staged.profile_path = staged.settings->profile[0] ? staged.settings->profile : NULL;
  staged.crlf[0] = staged.s[S_REG_CR];
  staged.crlf[1] = staged.s[S_REG_LF];
  *cfg = staged;
  return 0;

fail:
  fprintf(stderr, "%s:%u: invalid modem setting or read error\n", path, row);
  fclose(file);
  free(staged.settings);
  return -1;
}

const char *kb_country(modem_config *cfg) {
  return cfg->settings && cfg->settings->country[0] ? cfg->settings->country : "B4";
}

/* Emit printable information separately from the final OK result. */
static void show(modem_config *cfg, const char *text) {
  mdm_write(cfg, (unsigned char *)cfg->crlf, 2);
  mdm_write(cfg, (unsigned char *)text, strlen(text));
}

int kb_info(modem_config *cfg, int num) {
  if (num < 0 || num > 7) return -1;
  if (cfg->settings && cfg->settings->identity[num][0])
    show(cfg, cfg->settings->identity[num]);
  return 0;
}

void kb_view(modem_config *cfg) {
  char buf[128];
  show(cfg, "ACTIVE PROFILE");
  snprintf(buf, sizeof(buf), "E%d L%d M%d Q%d V%d W%d X%d", cfg->is_echo,
           cfg->speaker_volume, cfg->speaker_mode, !cfg->send_responses,
           cfg->text_responses, cfg->connect_response, cfg->response_code_level);
  show(cfg, buf);
  snprintf(buf, sizeof(buf), "&C%d &D%d &K%d &Y%d", !cfg->force_dcd,
           cfg->dtr_mode, cfg->flow_mode, cfg->startup_profile);
  show(cfg, buf);
  for (int i = 0; i <= S_REG_INACTIVITY_TIME; i += 4) {
    int j = i + 3 > S_REG_INACTIVITY_TIME ? S_REG_EXTENDED_RESULTS : i + 3;
    snprintf(buf, sizeof(buf), "S%02d:%03d S%02d:%03d S%02d:%03d S%02d:%03d",
             i, cfg->s[i], i+1, cfg->s[i+1], i+2, cfg->s[i+2], j, cfg->s[j]);
    show(cfg, buf);
  }
}
