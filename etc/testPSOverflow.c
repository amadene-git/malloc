#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

// void *mmap(size_t length; void addr[length], size_t length, int prot, int flags,int fd, off_t offset);

int main() {
  const __uint64_t page_size = sysconf(_SC_PAGESIZE);
  printf("Page size: %ld\n", page_size);

  size_t length = 10;
  void* ptr = NULL;
  ptr = mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

  if (ptr == MAP_FAILED) {
    dprintf(2, "mmap failed\n");
    return 1;
  } else {
    printf("mmap() success, ptr = %p\n", ptr);
  }

  memset(ptr, ' ', page_size - 1);
  ((char*)ptr)[page_size - 1] = '\0';
  printf("ptr %p = '%s'\n\n", ptr, (char*)ptr);

  ((char*)ptr)[page_size - 1] = 'A';
  ((char*)ptr)[page_size] = '\0';
  printf("ptr %p = '%s'\n\n", ptr, (char*)ptr);


  ((char*)ptr)[page_size] = 'A';
  ((char*)ptr)[page_size + 1] = '\0';
  printf("ptr %p = '%s'\n\n", ptr, (char*)ptr);


  ((char*)ptr)[page_size + 1] = 'A';
  // ((char*)ptr)[page_size + 2] = '\0';
  printf("ptr %p = '%s'\n\n", ptr, (char*)ptr);

  munmap(ptr, length);

  printf("No crash\n");
}