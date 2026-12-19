#include <ft_slot.h>

size_t slot_get_size(t_zone* zone, size_t index) {
  return zone->table[index];
}

void slot_set_size(t_zone* zone, size_t index, size_t size) {
  zone->table[index] = size;
}

uint8_t* slot_at(t_zone* zone, size_t index) {
  return zone->slots + (index * zone->slot_size);
}

size_t slot_index(t_zone* zone, void* ptr) {
  bool is_out_of_zone = ptr < (void*)zone->slots;
  bool is_slot_begin = ((uint8_t*)ptr - zone->slots) % zone->slot_size == 0;
  if (is_out_of_zone || !is_slot_begin) {
    return NPOS;
  }
  size_t index = ((uint8_t*)ptr - zone->slots) / zone->slot_size;
  return index < zone->slot_per_zone ? index : NPOS;
}

void* slot_alloc(t_zone* zone, size_t size) {
  for (size_t index = 0; index < zone->slot_per_zone; ++index) {
    if (slot_get_size(zone, index) == 0) {
      slot_set_size(zone, index, size);
      return slot_at(zone, index);
    }
  }
  return NULL;
}

void slot_free(t_zone* zone, size_t index) {
  slot_set_size(zone, index, 0);
}

size_t slot_allocated_count(t_zone* zone) {
  size_t count = 0;
  for (size_t i = 0; i < zone->slot_per_zone; ++i) {
    if (slot_get_size(zone, i) != 0) {
      ++count;
    }
  }
  return count;
}
