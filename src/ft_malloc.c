#include <errno.h>
#include <ft_malloc.h>
#include <ft_slot.h>
#include <ft_zone.h>
#include <libft.h>
#include <stdlib.h>

t_zone* g_zone = NULL;

static t_slot_size get_zone_type_slot_size(size_t size) {
  if (size == NULL_SLOT_SIZE) {
    return NULL_SLOT_SIZE;
  } else if (size <= TINY_SLOT_SIZE) {
    return TINY_SLOT_SIZE;
  } else if (size <= SMALL_SLOT_SIZE) {
    return SMALL_SLOT_SIZE;
  }
  return NULL_SLOT_SIZE;
}

void* calloc(size_t nmemb, size_t size) {
  void* ptr;

  if (nmemb == 0 || size == 0) {
    return NULL;
  }
  if (size > SIZE_MAX / nmemb) {
    errno = ENOMEM;
    return NULL;
  }
  if ((ptr = malloc(nmemb * size)) == NULL) {
    return NULL;
  }
  ft_bzero(ptr, nmemb * size);
  return ptr;
}

void* malloc(const size_t size) {
  t_zone* zone_it = g_zone;
  void* ptr = NULL;

  t_slot_size size_type = get_zone_type_slot_size(size);
  if (size_type == NULL_SLOT_SIZE) {
    return NULL;
  }
  while (zone_it) {
    if (zone_it->slot_size != size_type) {
      zone_it = zone_it->next_zone;
      continue;
    }
    ptr = slot_alloc(zone_it, size);
    if (ptr != NULL) {
      return ptr;
    }
    zone_it = zone_it->next_zone;
  }

  t_zone* new_zone = zone_alloc(size_type);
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

  if (zone_is_empty(zone) && zone_empty_count(zone->slot_size) > 1) {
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
