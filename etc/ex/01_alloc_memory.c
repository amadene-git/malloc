#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

// void *mmap(size_t length; void addr[length], size_t length, int prot, int flags,int fd, off_t offset);

void* alloc_memory(const size_t size) {
  void* ptr = NULL;
  ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (ptr == MAP_FAILED) {
    printf("Error mmap() failed (errno: '%s')", strerror(errno));
    exit(EXIT_FAILURE);
  }

  return (ptr);
}

void free_memory(size_t size, void* ptr) {
  if (munmap(ptr, size) == -1) {
    printf("Error munmap() failed (errno: '%s')", strerror(errno));
    exit(EXIT_FAILURE);
  }
}

int main() {
  const __uint64_t page_size = sysconf(_SC_PAGESIZE);
  printf("Page size: %ld\n", page_size);

  {
    size_t len = 10;
    char* str = alloc_memory(len);
    strcpy(str, "toto");
    printf("str: %s %p\n", str, str);
    free_memory(len, str);
  }
  {
    void* ptr = alloc_memory(page_size);
    printf("ptr: %p\n", ptr);

    *(int*)ptr = 42;
    *(int*)((u_int8_t*)ptr + (page_size - sizeof(int))) = 43;

    printf("first: %d, last: %d\n", *((int*)ptr), *(int*)((u_int8_t*)ptr + (page_size - sizeof(int))));

    free_memory(page_size, ptr);
  }
  {
    void* ptr = alloc_memory(page_size);
    printf("ptr: %p\n", ptr);
    free_memory(page_size, ptr);
    *(int*)((u_int8_t*)ptr + (page_size)) = 43;

    // printf("first: %d\n", *((int*)ptr));
  }

  return 0;
}