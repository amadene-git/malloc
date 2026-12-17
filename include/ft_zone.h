#ifndef ZONE_H
#define ZONE_H

#define PAGE_SIZE sysconf(_SC_PAGESIZE)
#define SLOT_SIZE 48

#include <assert.h>
#include <libft.h>
#include <stdbool.h>

extern void* g_ptr;

typedef uint16_t t_slot_size;

static_assert(SLOT_SIZE % 16 == 0, "Slot size must be multiple of 16");
static_assert(SLOT_SIZE <= (t_slot_size)-1, "Slot size too long");

typedef struct s_zone {
  uint64_t zone_size;
  struct s_zone* next_zone;
  void* table;
  size_t slot_per_zone;
  void* slots;
} t_zone;

t_zone* init_zone(void);
t_zone* insert_next_zone(t_zone* zone);
void free_zone(t_zone* zone);

bool is_valid_zone(t_zone* zone);
size_t get_nb_of_empty_zone();
size_t print_zone(t_zone* zone);
bool is_zone_empty(t_zone* zone);

void* get_available_slot(t_zone* zone, size_t size);
t_zone* get_zone_by_slot(const void* ptr);
size_t get_slot_index(t_zone* zone, void* ptr);
size_t get_slot_size(t_zone* zone, size_t index);
void free_slot(t_zone* zone, void* ptr);

#endif