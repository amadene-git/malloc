#include <ft_zone.h>
#include <stdlib.h>

void* g_ptr = NULL;

void* malloc(const size_t size) {
  t_zone* zone_it = g_ptr;
  void* ptr = NULL;
  if (size == 0 || size > SLOT_SIZE) {
    return NULL;
  }
  while (zone_it) {
    ptr = get_available_slot(zone_it, size);
    if (ptr != NULL) {
      return ptr;
    }
    zone_it = zone_it->next_zone;
  }
  t_zone* new_zone = NULL;
  if ((new_zone = init_zone()) == NULL) {
    return NULL;
  }
  insert_next_zone(new_zone);
  return get_available_slot(new_zone, size);
}

void free(void* ptr) {
  if (ptr == NULL) {
    return;
  }
  t_zone* zone = get_zone_by_slot(ptr);
  if (zone == NULL) {
    ft_puterr("Error free(): invalid pointer");
    exit(EXIT_FAILURE);
  }
  size_t index = get_slot_index(zone, ptr);
  if (index == (size_t)-1 || get_slot_size(zone, index) == 0) {
    ft_puterr("Error free(): invalid pointer");
    exit(EXIT_FAILURE);
  }
  free_slot(zone, ptr);
  if (is_zone_empty(zone) && get_nb_of_empty_zone() > 1) {
    free_zone(zone);
  }
}

void show_alloc_mem(void) {
  t_zone* zone = g_ptr;
  size_t total_size = 0;
  while (zone) {
    total_size += print_zone(zone);
    zone = zone->next_zone;
  }

  ft_putstr("Total : ");
  ft_putnbr_lu(total_size);
  ft_putstr(" bytes\n");
}
