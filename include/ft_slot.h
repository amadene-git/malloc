#ifndef FT_SLOT_H
#define FT_SLOT_H

#include <ft_zone.h>

size_t    slot_get_size(t_zone* zone, size_t index);
void      slot_set_size(t_zone* zone, size_t index, size_t size);

uint8_t*  slot_at(t_zone* zone, size_t index);
size_t    slot_index(t_zone* zone, void* ptr);

void*     slot_alloc(t_zone* zone, size_t size);
void      slot_free(t_zone* zone, size_t index);

size_t    slot_allocated_count(t_zone* zone);

#endif