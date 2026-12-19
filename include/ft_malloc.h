#ifndef MALLOC_H
#define MALLOC_H

#include <stddef.h>

// typedef struct  s_large_zone {

// }               t_large_zone;
// typedef struct  s_zone_list {
//   t_zone* tinys;
//   t_zone* small;
//   t_large_zone* large;
// }               t_zone_list;

void* malloc(size_t size);
void free(void* ptr);
void *realloc(void *ptr, size_t size);
void* calloc(size_t nmemb, size_t size);
void show_alloc_mem(void);

#endif