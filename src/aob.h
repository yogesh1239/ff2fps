#pragma once
#include <stddef.h>
#include <stdint.h>
typedef struct { uint8_t b[128]; uint8_t m[128]; int n; } aob_t;
int aob_parse(const char *s, aob_t *a);
int aob_match_at(const uint8_t *p, const aob_t *a);
int aob_scan(const uint8_t *start, size_t len, const aob_t *a, uintptr_t *hits, int maxhits);
