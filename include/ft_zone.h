#ifndef FT_ZONE_H
#define FT_ZONE_H

#include <assert.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SLOT_SIZE 48
#define MIN_SLOT_PER_ZONE 100
#define NPOS SIZE_MAX
#define MALLOC_ALIGNMENT alignof(max_align_t)

typedef uint16_t t_slot_size;

static_assert(SLOT_SIZE % MALLOC_ALIGNMENT == 0, "SLOT_SIZE must be a multiple of MALLOC_ALIGNMENT");
static_assert(SLOT_SIZE <= (t_slot_size)-1, "SLOT SIZE too long");

typedef struct s_zone {
  uint64_t zone_size;
  struct s_zone* next_zone;
  t_slot_size* table;
  size_t slot_per_zone;
  uint8_t* slots;
} t_zone;

extern t_zone* g_zone;

t_zone* zone_alloc(void);
void    zone_free(t_zone* zone);

size_t  zone_empty_count(void);
bool    zone_is_empty(t_zone* zone);

t_zone* zone_find(const void* ptr);

size_t  zone_print(t_zone* zone);

#endif