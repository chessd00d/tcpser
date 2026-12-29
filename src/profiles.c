/* SPDX-License-Identifier: GPL-2.0-or-later
 * KiloBaud-Modem, 2026-12-29. Two Hayes profiles per serial line.
 */
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>

#include "controls.h"
#include "debug.h"
#include "getcmd.h"
#include "profiles.h"

/* Versioned byte record. Never serialise live descriptors, pointers, dialled
 * numbers, command strings, endpoint addresses or the live S1 ring count. */
struct settings {
  unsigned char echo, responses, verbose, report, progress;
  unsigned char dcd, dtr, flow, volume, speaker;
  unsigned char s[31], s95;
};

struct record {
  unsigned char magic[4], startup, saved;
  struct settings slot[2];
  unsigned char check;
};
_Static_assert(sizeof(struct record) == 91, "Unexpected KBP1 record layout");

struct kb_profiles {
  struct settings factory;
  struct record data;
};

static struct settings capture(const modem_config *cfg) {
  struct settings p = {
    .echo = cfg->is_echo, .responses = cfg->send_responses,
    .verbose = cfg->text_responses, .report = cfg->connect_response,
    .progress = cfg->response_code_level, .dcd = cfg->force_dcd,
    .dtr = cfg->dtr_mode, .flow = cfg->flow_mode,
    .volume = cfg->speaker_volume, .speaker = cfg->speaker_mode,
    .s95 = cfg->s[S_REG_EXTENDED_RESULTS]
  };
  for (int i = 0; i <= S_REG_INACTIVITY_TIME; i++)
    if (i != S_REG_RING_COUNT) p.s[i] = cfg->s[i];
  return p;
}

static int valid(const struct settings *p) {
  return p->echo <= 1 && p->responses <= 1 && p->verbose <= 1 &&
         p->report <= 2 && p->progress <= 4 && p->dcd <= 1 &&
         p->dtr <= 3 && p->speaker <= 3 && p->volume <= 3 &&
         (p->flow == 0 || (p->flow >= 3 && p->flow <= 6)) &&
         p->s[S_REG_RING_COUNT] == 0;
}

static int apply(modem_config *cfg, const struct settings *p) {
  if (!valid(p) || kb_set_flow(cfg, p->flow) != 0) return -1;
  cfg->is_echo = p->echo;
  cfg->send_responses = p->responses;
  cfg->text_responses = p->verbose;
  cfg->connect_response = p->report;
  cfg->response_code_level = p->progress;
  cfg->force_dcd = p->dcd;
  cfg->dtr_mode = p->dtr;
  cfg->speaker_volume = p->volume;
  cfg->speaker_mode = p->speaker;
  for (int i = 0; i <= S_REG_INACTIVITY_TIME; i++)
    if (i != S_REG_RING_COUNT) cfg->s[i] = p->s[i];
  cfg->s[S_REG_EXTENDED_RESULTS] = p->s95;
  cfg->crlf[0] = cfg->s[S_REG_CR];
  cfg->crlf[1] = cfg->s[S_REG_LF];
  return mdm_set_control_lines(cfg);
}

/* Detect accidental damage, including changed S-register values. */
static unsigned char checksum(const struct record *r) {
  const unsigned char *bytes = (const unsigned char *)r;
  unsigned char sum = 0;
  for (size_t i = 0; i < offsetof(struct record, check); i++)
    sum = sum * 31 + bytes[i];
  return sum;
}

static int load(const char *path, struct record *dest) {
  FILE *f = fopen(path, "rb");
  if (!f) return errno == ENOENT ? 0 : -1;
  struct record r;
  int complete = fread(&r, sizeof(r), 1, f) == 1 && fgetc(f) == EOF;
  int failed = ferror(f);
  if (fclose(f) != 0 || failed) return -1;
  if (!complete || memcmp(r.magic, "KBP1", 4) != 0 || r.startup > 1 ||
      r.saved > 3 || checksum(&r) != r.check ||
      !valid(&r.slot[0]) || !valid(&r.slot[1])) {
    LOG(LOG_WARN, "Invalid modem profiles in %s, using factory settings", path);
    return 0;
  }
  *dest = r;
  return 0;
}

/* Same directory for atomic replacement. mkstemp creates a private file. */
static int save(const char *path, const struct record *r) {
  size_t size = strlen(path) + sizeof(".XXXXXX");
  char *tmp = malloc(size);
  if (!tmp) return -1;
  snprintf(tmp, size, "%s.XXXXXX", path);
  int fd = mkstemp(tmp);
  if (fd < 0) {
    free(tmp);
    return -1;
  }
  int ok = write(fd, r, sizeof(*r)) == (ssize_t)sizeof(*r) && fsync(fd) == 0;
  if (close(fd) != 0 || !ok || rename(tmp, path) != 0) {
    unlink(tmp);
    free(tmp);
    return -1;
  }
  free(tmp);
  return 0;
}

static const struct settings *slot(const struct kb_profiles *p, int n) {
  return (p->data.saved & (1u << n)) ? &p->data.slot[n] : &p->factory;
}

int kb_profiles_start(modem_config *cfg) {
  struct kb_profiles *p = calloc(1, sizeof(*p));
  if (!p) return -1;
  p->factory = capture(cfg);
  memcpy(p->data.magic, "KBP1", 4);
  p->data.startup = cfg->startup_profile;
  if (cfg->profile_path && *cfg->profile_path && load(cfg->profile_path, &p->data)) {
    ELOG(LOG_ERROR, "Cannot read modem profiles from %s", cfg->profile_path);
    free(p);
    return -1;
  }
  if (p->data.startup > 1 || apply(cfg, slot(p, p->data.startup)) != 0) {
    free(p);
    return -1;
  }
  cfg->startup_profile = p->data.startup;
  cfg->profiles = p;
  return 0;
}

int kb_profile_command(modem_config *cfg, int cmd, int num) {
  struct kb_profiles *p = cfg->profiles;
  if (!p || num < 0 || num > 1) return -1;
  struct record next = p->data;
  switch (cmd) {
    case 'Z':
      if (cfg->is_off_hook || cfg->is_ringing || cfg->conn_type != MDM_CONN_NONE)
        kb_hangup_silent(cfg);
      return apply(cfg, slot(p, num));
    case AT_CMD_FLAG_EXT | 'F':
      return apply(cfg, &p->factory);
    case AT_CMD_FLAG_EXT | 'W':
      next.slot[num] = capture(cfg);
      if (!valid(&next.slot[num])) return -1;
      next.saved |= 1u << num;
      break;
    case AT_CMD_FLAG_EXT | 'Y':
      next.startup = num;
      break;
    default:
      return -1;
  }
  if (memcmp(&next, &p->data, sizeof(next)) == 0) return 0;
  next.check = checksum(&next);
  if (cfg->profile_path && *cfg->profile_path && save(cfg->profile_path, &next))
    return -1;
  p->data = next;
  cfg->startup_profile = next.startup;
  return 0;
}

int kb_reset(modem_config *cfg) {
  return kb_profile_command(cfg, 'Z', cfg->startup_profile);
}
