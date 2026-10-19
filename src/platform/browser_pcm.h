#ifndef FA18_BROWSER_PCM_H
#define FA18_BROWSER_PCM_H
#include <stdint.h>
#include <stddef.h>
/* Browser device-thread transport. Original sample sequencing remains in C. */
int native_browser_pcm_open(unsigned rate,char *error,size_t capacity);
void native_browser_pcm_start(void);
int native_browser_pcm_can_write(unsigned frames);
int native_browser_pcm_write(const int16_t *samples,unsigned frames);
void native_browser_pcm_close(void);
#endif
