#include "play_startup.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
  PlayStartup result, sentinel;
  memset(&sentinel, 0xa5, sizeof sentinel);
  result = sentinel;
  const uint8_t invalid[44] = {0};
  assert(play_startup_request(NULL, 0, &result));
  assert(play_startup_request(invalid, sizeof invalid, &result));
  assert(!memcmp(&result, &sentinel, sizeof result));
  if (argc == 1) return 0;
  assert(argc == 2);
  FILE *f = fopen(argv[1], "rb"); assert(f);
  assert(!fseek(f, 0, SEEK_END)); long length = ftell(f); assert(length > 0);
  rewind(f);
  size_t size = (size_t)length;
  uint8_t *data = malloc(size), *original = malloc(size); assert(data && original);
  assert(fread(data, 1, size, f) == size); fclose(f);
  memcpy(original, data, size);
  assert(!play_startup_request(data, size, &result));
  assert(result.actor_id == 1439 && result.angles[0] == 0 &&
         result.angles[1] == 10103 && result.angles[2] == 0);
  assert(result.prefix_operations == 1);
  assert(!memcmp(data, original, size));
  size_t start = result.operation_offset;
  assert(start >= 56 && start < size && data[start] == 2);
  size_t vector = start - 56;
  assert(data[vector] == 18 && data[vector + 10] == 8);
  float angle = 512;
  memcpy(data + vector + 36, &angle, 4);
  assert(!play_startup_request(data, size, &result));
  assert(result.angles[1] == angle); /* Proves script data drives the result. */
  data[vector + 10] = 255; /* Unsupported prefix cannot be skipped. */
  result = sentinel;
  assert(play_startup_request(data, size, &result));
  assert(!memcmp(&result, &sentinel, sizeof result));
  memcpy(data, original, size);
  result = sentinel;
  assert(play_startup_request(data, size - 1, &result));
  assert(!memcmp(&result, &sentinel, sizeof result));
  free(data); free(original);
  puts("PASS City1 prefix: real request, changed script angle, unsupported operation, truncation, immutable input and atomic output");
  return 0;
}
