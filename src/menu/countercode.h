#ifndef FA18_MENU_COUNTERCODE_H
#define FA18_MENU_COUNTERCODE_H
/* The game's code-wheel protection, C25176-C25244 with its code-wheel mixer C0D4D0/C0D444: from the sampled clock it
 * makes the four-character challenge shown in the "ENTER SECURITY COUNTERCODE" message (C3EFD5), the expected answer
 * (C457CB) and its length (C457F5). Called where the original queues that message. */
void generate_countercode(void);
#endif
