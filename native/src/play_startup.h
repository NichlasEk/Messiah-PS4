#ifndef MESSIAH_PLAY_STARTUP_H
#define MESSIAH_PLAY_STARTUP_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
  int32_t actor_id;
  float angles[3];
  size_t operation_offset, prefix_operations;
} PlayStartup;
/* Execute City1's fresh-start prefix with explicit query104/query105=0.
 * Stop BEFORE the first special InitActor; return its resolved request.
 * No constructor, angle post-write, preload, mission or restore is simulated.
 * Output is unchanged on malformed/unsupported input or exhausted budget. */
int play_startup_request(const uint8_t *cmp, size_t size, PlayStartup *out);
#endif
