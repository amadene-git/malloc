#include <ft_slot.h>
#include <ft_zone.h>
#include <libft.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>

static uint64_t align_up(uint64_t x, uint64_t n) {
  return x % n == 0 ? x : x + (n - (x % n));
}

static void zone_list_insert(t_zone* zone) {
  if (g_zone == NULL) {
    g_zone = zone;
  } else if (g_zone > zone) {
    zone->next_zone = g_zone;
    g_zone = zone;
  } else {
    t_zone* zone_it = g_zone;
    while (zone_it != NULL) {
      if (zone_it->next_zone > zone) {
        zone->next_zone = zone_it->next_zone;
        zone_it->next_zone = zone;
        break;
      } else if (zone_it->next_zone == NULL) {
        zone_it->next_zone = zone;
        break;
      } else {
        zone_it = zone_it->next_zone;
      }
    }
  }
}

t_zone* zone_alloc(t_slot_size slot_size) {
  const size_t page_size = sysconf(_SC_PAGESIZE);
  t_slot_size entire_slot_size = slot_size + sizeof(t_slot_size);
  uint64_t zone_size = align_up(entire_slot_size * MIN_SLOT_PER_ZONE, page_size);

  size_t slot_per_zone = (zone_size - sizeof(t_zone)) / entire_slot_size;
  while (slot_per_zone < MIN_SLOT_PER_ZONE) {
    zone_size += page_size;
    slot_per_zone = (zone_size - sizeof(t_zone)) / entire_slot_size;
  }

  size_t table_size = sizeof(t_slot_size) * slot_per_zone;

  void* zone_begin = mmap(NULL, zone_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (zone_begin == MAP_FAILED) {
    errno = ENOMEM;
    return NULL;
  }

  t_zone* zone = (t_zone*)zone_begin;
  {
    zone->zone_size = zone_size;
    zone->slot_size = slot_size;
    zone->next_zone = NULL;
    zone->table = (t_slot_size*)(zone + 1);
    zone->slot_per_zone = slot_per_zone;

    zone->slots = (void*)align_up((uintptr_t)zone->table + table_size, MALLOC_ALIGNMENT);
  }

  zone_list_insert(zone);

  return zone;
}

void zone_free(t_zone* zone) {
  t_zone* zone_it = g_zone;
  if (g_zone == zone) {
    g_zone = zone->next_zone;
  } else {
    while (zone_it != NULL) {
      if (zone_it->next_zone == zone) {
        zone_it->next_zone = zone->next_zone;
        break;
      }
      zone_it = zone_it->next_zone;
    }
  }
  if (munmap(zone, zone->zone_size) == -1) {
    ft_puterr("Error munmap() failed");
    exit(EXIT_FAILURE);
  }
}

size_t zone_empty_count(t_slot_size size_type) {
  t_zone* zone = g_zone;

  size_t empty_zones = 0;
  while (zone) {
    if (zone_is_empty(zone) && zone->slot_size == size_type) {
      ++empty_zones;
    }
    zone = zone->next_zone;
  }
  return empty_zones;
}

bool zone_is_empty(t_zone* zone) {
  return slot_allocated_count(zone) == 0;
}

t_zone* zone_find(const void* ptr) {
  t_zone* zone_it = g_zone;
  while (zone_it) {
    if ((uintptr_t)ptr >= (uintptr_t)zone_it && (uintptr_t)ptr < (uintptr_t)zone_it + zone_it->zone_size) {
      return zone_it;
    }
    zone_it = zone_it->next_zone;
  }
  return NULL;
}

size_t zone_print(t_zone* zone) {
  if (zone->slot_size == TINY_SLOT_SIZE) {
    ft_putstr("TINY : ");
  } else if (zone->slot_size == SMALL_SLOT_SIZE) {
    ft_putstr("SMALL : ");
  }
  ft_putaddr(zone);
  ft_putchar('\n');

  uint8_t* slot_ptr;
  size_t total_size = 0;
  for (size_t i = 0; i < zone->slot_per_zone; i++) {
    size_t size = slot_get_size(zone, i);
    if (size != 0) {
      slot_ptr = slot_at(zone, i);
      ft_putaddr(slot_ptr);
      ft_putstr(" - ");
      ft_putaddr(slot_ptr + size);

      ft_putstr(" :  ");
      ft_putnbr_lu(size);
      ft_putstr(" bytes\n");

      total_size += size;
    }
  }

  return total_size;
}