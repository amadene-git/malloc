#include <ft_zone.h>
///////////////////////
#include <stdlib.h>
#include <sys/mman.h>

t_zone* init_zone(void) {
  size_t slot_size = SLOT_SIZE + sizeof(t_slot_size);
  uint64_t zone_size = (slot_size * 100) % PAGE_SIZE == 0
                           ? slot_size * 100
                           : (slot_size * 100) + (PAGE_SIZE - (slot_size * 100) % PAGE_SIZE);
  size_t slot_per_zone = (zone_size - sizeof(t_zone)) / slot_size;
  while (slot_per_zone < 100) {
    zone_size += PAGE_SIZE;
    slot_per_zone = (zone_size - sizeof(t_zone)) / slot_size;
  }
  size_t table_size = sizeof(t_slot_size) * slot_per_zone;

  void* zone_begin = mmap(NULL, zone_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (zone_begin == MAP_FAILED) {
    return NULL;
  }

  t_zone* zone = (t_zone*)zone_begin;
  {
    zone->zone_size = zone_size;
    zone->next_zone = NULL;
    zone->table = (void*)((uint8_t*)zone_begin + sizeof(t_zone));
    zone->slot_per_zone = slot_per_zone;

    uint8_t table_padding =
        ((uintptr_t)zone->table + table_size) % 16 == 0 ? 0 : 16 - (((uintptr_t)zone->table + table_size) % 16);
    zone->slots = (uint8_t*)zone->table + table_size + table_padding;
  }

  return zone;
}

t_zone* insert_next_zone(t_zone* zone) {
  if (zone == NULL) {
    return NULL;
  }
  if (g_ptr == NULL) {
    g_ptr = (void*)zone;
  } else if (g_ptr > (void*)zone) {
    zone->next_zone = g_ptr;
    g_ptr = (void*)zone;
  } else {
    t_zone* zone_it = (t_zone*)g_ptr;
    while (zone_it != NULL && zone_it < zone) {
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
  return zone;
}

void free_zone(t_zone* zone) {
  t_zone* zone_it = (t_zone*)g_ptr;
  if (g_ptr == zone) {
    g_ptr = zone->next_zone;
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

bool is_valid_zone(t_zone* zone) {
  if (zone == NULL) {
    ft_putstr("zone == NULL\n");
    return false;
  } else if (zone->table == NULL) {
    ft_putstr("zone->table == NULL\n");
    return false;
  } else if (zone->slot_per_zone == 0) {
    ft_putstr("zone->slot_per_zone == 0\n");
    return false;
  } else if (zone->slots == NULL) {
    ft_putstr("zone->slots == NULL\n");
    return false;
  }
  return true;
}

void* slot_at(t_zone* zone, size_t index) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error slot_at(): invalid zone");
    exit(EXIT_FAILURE);
  }
  if (index >= zone->slot_per_zone) {
    ft_puterr("Error slot_at(): index out of range");
    exit(EXIT_FAILURE);
  }
  return (uint8_t*)zone->slots + (index * SLOT_SIZE);
}

size_t get_slot_index(t_zone* zone, void* ptr) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error get_slot_index(): invalid zone");
    exit(EXIT_FAILURE);
  }

  bool is_out_of_zone = ((uint8_t*)ptr >= ((uint8_t*)zone + zone->zone_size)) || ptr < zone->slots;
  bool is_slot_begin = ((uint8_t*)ptr - (uint8_t*)zone->slots) % SLOT_SIZE == 0;
  if (is_out_of_zone || !is_slot_begin) {
    return -1;
  }
  return ((uint8_t*)ptr - (uint8_t*)zone->slots) / SLOT_SIZE;
}

size_t get_slot_size(t_zone* zone, size_t index) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error get_slot_size(): invalid zone");
    exit(EXIT_FAILURE);
  }

  if (index >= zone->slot_per_zone) {
    ft_puterr("Error get_slot_size(): index out of range");
    exit(EXIT_FAILURE);
  }
  return (size_t)*((t_slot_size*)zone->table + index);
}

void set_slot_size(t_zone* zone, size_t index, size_t size) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error set_slot_size(): invalid zone");
    exit(EXIT_FAILURE);
  }
  if (index >= zone->slot_per_zone) {
    ft_puterr("Error set_slot_size(): index out of range");
    exit(EXIT_FAILURE);
  } else if (size > SLOT_SIZE) {
    ft_puterr("Error set_slot_size(): size too large");
    exit(EXIT_FAILURE);
  }
  *((t_slot_size*)zone->table + index) = (t_slot_size)size;
}

size_t get_nb_of_allocated_slots(t_zone* zone) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error get_nb_of_allocated_slots(): invalid zone");
    exit(EXIT_FAILURE);
  }

  size_t nb_of_allocated_slot = 0;
  for (size_t i = 0; i < zone->slot_per_zone; ++i) {
    if (get_slot_size(zone, i) != 0) {
      ++nb_of_allocated_slot;
    }
  }
  return nb_of_allocated_slot;
}

bool is_zone_empty(t_zone* zone) {
  return get_nb_of_allocated_slots(zone) == 0;
}

void* get_available_slot(t_zone* zone, size_t size) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error get_available_slot(): invalid zone");
    exit(EXIT_FAILURE);
  }
  if (zone == NULL) {
    ft_puterr("Error get_available_slot(): zone is null");
    exit(EXIT_FAILURE);
  } else if (size == 0 || size > SLOT_SIZE) {
    ft_puterr("Error get_available_slot(): invalid size");
    exit(EXIT_FAILURE);
    // return NULL;
  }

  for (size_t index = 0; index < zone->slot_per_zone; ++index) {
    if (get_slot_size(zone, index) == 0) {
      set_slot_size(zone, index, size);
      return slot_at(zone, index);
    }
  }
  return NULL;
}

void free_slot(t_zone* zone, void* ptr) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error free_slot(): invalid zone");
    exit(EXIT_FAILURE);
  }
  if (ptr == NULL) {
    return;
  }

  size_t index = get_slot_index(zone, ptr);
  if (index == (size_t)-1) {
    ft_puterr("Error free_slot(): invalid pointer");
    exit(EXIT_FAILURE);
  }

  if (get_slot_size(zone, index) == 0) {
    ft_puterr("Error free(): double free");
    exit(EXIT_FAILURE);
  }
  set_slot_size(zone, index, 0);
}

size_t print_zone(t_zone* zone) {
  if (!is_valid_zone(zone)) {
    ft_puterr("Error print_zone(): invalid zone");
    exit(EXIT_FAILURE);
  }
  {
    ft_putstr("TINY : ");
    ft_putaddr(zone);
    ft_putchar('\n');
  }

  void* slot_ptr;
  size_t total_size = 0;
  for (size_t i = 0; i < zone->slot_per_zone; i++) {
    size_t size = get_slot_size(zone, i);
    if (size != 0) {
      slot_ptr = slot_at(zone, i);
      // ft_putnbr_lu(i);
      // ft_putstr(": ");
      ft_putaddr(slot_ptr);
      ft_putstr(" - ");
      ft_putaddr((void*)((uint8_t*)slot_ptr + size));

      ft_putstr(" :  ");
      ft_putnbr_lu(size);
      ft_putstr(" bytes\n");

      total_size += size;
    }
  }

  // ft_putstr("Total : ");
  // ft_putnbr_lu(total_size);
  // ft_putstr(" bytes\n");
  return total_size;
}

t_zone* get_zone_by_slot(const void* ptr) {
  if (g_ptr == NULL || ptr == NULL) {
    return NULL;
  }
  t_zone* zone_it = g_ptr;
  while (zone_it) {
    if ((uintptr_t)ptr >= (uintptr_t)zone_it && (uint8_t*)ptr < (uint8_t*)zone_it + zone_it->zone_size) {
      return zone_it;
    }
    zone_it = zone_it->next_zone;
  }
  return NULL;
}

size_t get_nb_of_empty_zone() {
  t_zone* zone = g_ptr;

  size_t empty_zones = 0;
  while (zone) {
    if (is_zone_empty(zone)) {
      ++empty_zones;
    }
    zone = zone->next_zone;
  }
  return empty_zones;
}