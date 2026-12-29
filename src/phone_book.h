// Modified by KiloBaud-Modem, 2026-12-29. GPL-2.0-or-later. See CHECKPOINT.md.

#define PH_BOOK_SIZE    100
#define PH_ENTRY_SIZE   128

int pb_init(void);
int pb_add(char *from, char *to);
int pb_search(char *number, char* address);

extern char pb_sim_endpoint[32];
int pb_sim_busy(const char *number);
