#include <ft_malloc.h>
#include <ft_slot.h>
#include <ft_zone.h>
#include <libft.h>
#include <stdlib.h>

t_zone* g_zone = NULL;

void* malloc(const size_t size) {
  if (size == 0 || size > SLOT_SIZE) {
    return NULL;
  }

  t_zone* zone_it = g_zone;
  void* ptr = NULL;

  while (zone_it) {
    ptr = slot_alloc(zone_it, size);
    if (ptr != NULL) {
      return ptr;
    }
    zone_it = zone_it->next_zone;
  }

  t_zone* new_zone = zone_alloc();
  if (new_zone == NULL) {
    return NULL;
  }

  return slot_alloc(new_zone, size);
}

void free(void* ptr) {
  if (ptr == NULL) {
    return;
  }

  t_zone* zone = zone_find(ptr);
  if (zone == NULL) {
    ft_puterr("Error free(): invalid pointer");
    exit(EXIT_FAILURE);
  }

  size_t index = slot_index(zone, ptr);
  if (index == NPOS || slot_get_size(zone, index) == 0) {
    ft_puterr("Error free(): invalid pointer");
    exit(EXIT_FAILURE);
  }

  slot_free(zone, index);

  if (zone_is_empty(zone) && zone_empty_count() > 1) {
    zone_free(zone);
  }
}

void show_alloc_mem(void) {
  t_zone* zone = g_zone;
  size_t total_size = 0;
  while (zone) {
    total_size += zone_print(zone);
    zone = zone->next_zone;
  }

  ft_putstr("Total : ");
  ft_putnbr_lu(total_size);
  ft_putstr(" bytes\n");
}
