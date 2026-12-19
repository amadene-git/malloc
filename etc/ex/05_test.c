#include <ft_malloc.h>
#include <stdio.h>
#include <unistd.h>
int main() {
  void* ptr1 = malloc(10);
  void* ptr2 = malloc(500);
  void* ptr3 = malloc(1024);
  void* ptr4 = malloc(1025);
  show_alloc_mem();

  free(ptr1);
  free(ptr2);
  free(ptr3);
  free(ptr4);
  show_alloc_mem();
}