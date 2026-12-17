#include <ft_malloc.h>
#include <unistd.h>
#include <stdio.h>
int main() {
  malloc(12);
  malloc(13);
  void * ptr = malloc(14);
  malloc(15);

  show_alloc_mem();
  write(1, "\n", 1);
  free(ptr);
  show_alloc_mem();

}