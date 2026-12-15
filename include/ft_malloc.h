#include <stddef.h>
#include <unistd.h>

// void *calloc(size_t nmemb, size_t size);
void *malloc(size_t size);
// void free(void *ptr);
// void *realloc(void *ptr, size_t size);
void show_alloc_mem();

typedef struct s_memory_infos
{
  __uint64_t nb_of_alloc;
}             t_memory_infos;
