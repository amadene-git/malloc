#include <ft_malloc.h>

void* malloc(size_t size) {
  (void)size;
  write(2, "malloc() empty was called\n", 26);
  return NULL;
}