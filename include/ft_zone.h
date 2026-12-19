#ifndef FT_ZONE_H
#define FT_ZONE_H

#include <assert.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


#define NULL_SLOT_SIZE 0
#define TINY_SLOT_SIZE 64
#define SMALL_SLOT_SIZE 4096
#define MIN_SLOT_PER_ZONE 100
#define NPOS SIZE_MAX
#define MALLOC_ALIGNMENT alignof(max_align_t)

typedef uint16_t t_slot_size;

static_assert(TINY_SLOT_SIZE % MALLOC_ALIGNMENT == 0, "TINY_SLOT_SIZE must be a multiple of MALLOC_ALIGNMENT");
static_assert(TINY_SLOT_SIZE <= (t_slot_size)-1, "TINY_SLOT_SIZE too long");

static_assert(SMALL_SLOT_SIZE % MALLOC_ALIGNMENT == 0, "SMALL_SLOT_SIZE must be a multiple of MALLOC_ALIGNMENT");
static_assert(SMALL_SLOT_SIZE <= (t_slot_size)-1, "SMALL_SLOT_SIZE too long");

typedef struct s_zone {
  uint64_t zone_size;
  struct s_zone* next_zone;
  t_slot_size slot_size;
  t_slot_size* table;
  size_t slot_per_zone;
  uint8_t* slots;
} t_zone;

extern t_zone* g_zone;

t_zone* zone_alloc(t_slot_size slot_size);
void    zone_free(t_zone* zone);

size_t  zone_empty_count(t_slot_size size_type);
bool    zone_is_empty(t_zone* zone);

t_zone* zone_find(const void* ptr);

size_t  zone_print(t_zone* zone);

#endif