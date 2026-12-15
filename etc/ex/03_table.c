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

size_t ft_strlen(const char* str) {
  size_t i = 0;
  while (str[i] != 0) {
    ++i;
  }
  return i;
}

void ft_putstr(const char* str) {
  write(1, str, ft_strlen(str));
}

void ft_putchar(const char c) {
  write(1, &c, 1);
}

void ft_putendl(const char* str) {
  ft_putstr(str);
  ft_putchar('\n');
}

size_t get_number_of_pages(size_t len) {
  if (len == 0) {
    return 0;
  }
  if (len % PAGE_SIZE == 0) {
    return len / PAGE_SIZE;
  }
  return (len / PAGE_SIZE) + 1;
}

void print_error(const char* msg, const char* errno_msg) {
  write(2, msg, strlen(msg));
  if (errno_msg) {
    write(2, "(errno: '", strlen("(errno: '"));
    write(2, errno_msg, strlen(errno_msg));
    write(2, "')\n", 3);
  } else {
    write(2, "\n", 1);
  }
}

void free_memory(void* ptr, size_t size) {
  if (munmap(ptr, size) == -1) {
    print_error("Error munmap() failed", strerror(errno));
    exit(EXIT_FAILURE);
  }
}

void* alloc_memory(const size_t size) {
  void* ptr = NULL;
  ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (ptr == MAP_FAILED) {
    print_error("Error mmap() failed", strerror(errno));
    exit(EXIT_FAILURE);
  }

  return (ptr);
}

void* get_case_by_index(void* page_begin, size_t index) {
  if ((int64_t)index >= CASE_PER_PAGE) {
    return NULL;
  }

  return (uint8_t*)page_begin + (index * CASE_SIZE);
}

int64_t get_index_by_address(void* page_begin, void* ptr) {
  bool is_out_of_page = ((uint8_t*)ptr >= (uint8_t*)page_begin + PAGE_SIZE) || ptr < page_begin;
  bool is_cases = ((uint8_t*)ptr - (uint8_t*)page_begin) % CASE_SIZE == 0;
  if (is_out_of_page || !is_cases) {
    return -1;
  }
  return ((uint8_t*)ptr - (uint8_t*)page_begin) / CASE_SIZE;
}

bool check_my_alloc(void* page_begin, size_t size) {
  if (page_begin == NULL) {
    print_error("my_alloc() failed, page_begin is null", NULL);
    return false;
  } else if (size == 0 || size > CASE_SIZE) {
    print_error("my_alloc() failed, size out of range", NULL);
    return false;
  }
  return true;
}

typedef struct s_page_info {
  void* table;
  uint8_t table_data_size;
  size_t case_per_page;
  void* cases;
  void* (* get_case_by_index) (size_t index);
} t_page_info;

t_page_info get_page_info(void* page) {
  uint8_t table_data_size = 1;
  // while (table_data_size * 256 > CASE_SIZE) {
  //   table_data_size *= 2;
  // }
  size_t case_size = CASE_SIZE + table_data_size;
  size_t case_per_page = PAGE_SIZE / case_size;
  t_page_info page_info;
  {
    page_info.table = page;
    page_info.table_data_size = table_data_size;
    page_info.case_per_page = case_per_page;
    page_info.cases = get_case_by_index(page, CASE_PER_PAGE - case_per_page);
  }
  return page;
}

void* my_alloc(void* page_begin, size_t size) {
  if (!check_my_alloc(page_begin, size)) {
    exit(EXIT_FAILURE);
  }
  t_page_info page_info = get_page_info(page_begin);
  size_t index = 0;
  uint8_t* table = (uint8_t*)page_info.table;
  while (index < page_info.case_per_page) {
    if (*(table + index) == 0) {
      *(table + index) = (uint8_t)size;
      return get_case_by_index(page_info.cases, index);
    }
    ++index;
  }
  return NULL;
}

void ft_putnbr(int n) {
  if (n == -2147483648) {
    ft_putchar('-');
    ft_putchar('2');
    n = 147483648;
  }
  if (n < 0) {
    ft_putchar('-');
    n = n * (-1);
  }
  if (n > 9) ft_putnbr(n / 10);
  ft_putchar((n % 10) + '0');
}

void my_free(void* page, void* ptr) {
  if (ptr == NULL) {
    return;
  }
  t_page_info page_info = get_page_info(page);
  bool is_out_of_page = ((uint8_t*)ptr >= ((uint8_t*)page_info.table + PAGE_SIZE)) || ptr < page_info.cases;
  if (is_out_of_page) {
    print_error("Error my_free(): ptr out of range", NULL);
    exit(EXIT_FAILURE);
  }
  if (((uint64_t)ptr - (uint64_t)page) % CASE_SIZE != 0) {
    print_error("Error my_free(): invalid pointer", NULL);
    exit(EXIT_FAILURE);
  }

  size_t index = get_index_by_address(page_info.cases, ptr);
  bool is_allocated_pointer = *((uint8_t*)page_info.table + index) != 0;
  if (!is_allocated_pointer) {
    print_error("Error my_free(): ptr is no allocated", NULL);
    exit(EXIT_FAILURE);
  }

  *((uint8_t*)page_info.table + get_index_by_address(page_info.cases, ptr)) = 0;
}

// - afficher(page)

int main() {
  void* page = alloc_memory(PAGE_SIZE);
  printf("page - %p\n", page);
  printf("cases - %p\n", get_page_info(page).cases);

  {
    void* ptr = my_alloc(page, 10);
    strcpy((char*)ptr, "toto");
    printf("%s - %p\n", (char*)ptr, ptr);
    my_free(page, ptr);
  }
  {
    void* ptr = my_alloc(page, 10);
    strcpy((char*)ptr, "titi");
    printf("%s - %p\n", (char*)ptr, ptr);
  }
  {
    void* ptr = my_alloc(page, 10);
    strcpy((char*)ptr, "tata");
    printf("%s - %p\n", (char*)ptr, ptr);
  }
  my_free(page, NULL);
}