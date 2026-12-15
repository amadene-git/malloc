#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

// void *mmap(size_t length; void addr[length], size_t length, int prot, int flags,int fd, off_t offset);
#define PAGE_SIZE sysconf(_SC_PAGESIZE)
#define CASE_SIZE 128
#define CASE_PER_PAGE (PAGE_SIZE / CASE_SIZE)

size_t get_number_of_pages(size_t len) {
  if (len == 0) {
    return 0;
  }
  if (len % PAGE_SIZE == 0) {
    return len / PAGE_SIZE;
  }
  return (len / PAGE_SIZE) + 1;
}

void free_memory(void* ptr, size_t size) {
  if (munmap(ptr, size) == -1) {
    printf("Error munmap() failed (errno: '%s')", strerror(errno));
    exit(EXIT_FAILURE);
  }
}

void* alloc_memory(const size_t size) {
  void* ptr = NULL;
  ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (ptr == MAP_FAILED) {
    printf("Error mmap() failed (errno: '%s')", strerror(errno));
    exit(EXIT_FAILURE);
  }

  return (ptr);
}

void test_get_number_of_pages() {
  printf("test get_number_of_pages:\n");

  size_t len = 0;
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  len = 1;
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  len = PAGE_SIZE - 1;
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  len = PAGE_SIZE;
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  len = PAGE_SIZE + 1;
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  len = (PAGE_SIZE * 2) - 1;
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  len = (PAGE_SIZE * 2);
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  len = (PAGE_SIZE * 2) + 1;
  printf("len: %ld; nbPages: %ld\n", len, get_number_of_pages(len));

  printf("\n");
}

void* get_case_by_index(void* page_begin, size_t index) {
  if ((int64_t)index >= CASE_PER_PAGE) {
    return NULL;
  }

  return (uint8_t*)page_begin + (index * CASE_SIZE);
}

int64_t get_index_by_address(void* page_begin, void* ptr) {
  bool is_out_of_page = ((uint8_t*)ptr >= (uint8_t*)page_begin + PAGE_SIZE) || ptr < page_begin;
  bool is_case_begin = ((uint8_t*)ptr - (uint8_t*)page_begin) % CASE_SIZE == 0;
  if (is_out_of_page || !is_case_begin) {
    return -1;
  }
  return ((uint8_t*)ptr - (uint8_t*)page_begin) / CASE_SIZE;
}

int main() {
  printf("PAGE_SIZE = %ld\n", PAGE_SIZE);
  test_get_number_of_pages();
  {  // fonction 3 avec la case 0
    void* page_begin = alloc_memory(PAGE_SIZE);
    size_t index = 0;
    printf("page_begin = %p; index: %ld; case: %p\n", page_begin, index, get_case_by_index(page_begin, index));
    free_memory(page_begin, PAGE_SIZE);
  }
  {  // fonction 3 avec la case 2
    void* page_begin = alloc_memory(PAGE_SIZE);
    size_t index = 2;
    printf("page_begin = %p; index: %ld; case: %p\n", page_begin, index, get_case_by_index(page_begin, index));
    free_memory(page_begin, PAGE_SIZE);
  }
  {  // fonction 4 avec début + 256
    void* page_begin = alloc_memory(PAGE_SIZE);
    void* ptr = (uint8_t*)page_begin + 256;
    printf("page_begin = %p; index: %ld; case: %p\n", page_begin, get_index_by_address(page_begin, ptr), ptr);
    free_memory(page_begin, PAGE_SIZE);
  }
  {  // fonction 4 avec début + 300
    void* page_begin = alloc_memory(PAGE_SIZE);
    void* ptr = (uint8_t*)page_begin + 300;
    printf("page_begin = %p; index: %ld; case: %p\n", page_begin, get_index_by_address(page_begin, ptr), ptr);
    free_memory(page_begin, PAGE_SIZE);
  }
  {  // fonction 4 avec début + 4096
    void* page_begin = alloc_memory(PAGE_SIZE);
    void* ptr = (uint8_t*)page_begin + PAGE_SIZE;
    printf("page_begin = %p; index: %ld; case: %p\n", page_begin, get_index_by_address(page_begin, ptr), ptr);
    free_memory(page_begin, PAGE_SIZE);
  }
  {  // fonction 4 avec début - 128
    void* page_begin = alloc_memory(PAGE_SIZE);
    void* ptr = (uint8_t*)page_begin - 128;
    printf("page_begin = %p; index: %ld; case: %p\n", page_begin, get_index_by_address(page_begin, ptr), ptr);
    free_memory(page_begin, PAGE_SIZE);
  }
  {
    void* page_begin = alloc_memory(PAGE_SIZE);
    void* ptr = (uint8_t*)page_begin;
    size_t index = 0;
    while (get_case_by_index(page_begin, index) != NULL) {
      printf("page_begin = %p; index: %ld; case: %p\n",
             page_begin,
             get_index_by_address(page_begin, get_case_by_index(page_begin, index)),
             ptr);
      ++index;
    }
    free_memory(page_begin, PAGE_SIZE);
  }
}