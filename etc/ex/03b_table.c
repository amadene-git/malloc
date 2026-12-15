#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define PAGE_SIZE sysconf(_SC_PAGESIZE)
#define CASE_SIZE 128
#define PRINT_TEST_FAIL(fn) fn(__FILE__, __LINE__, __func__)
static_assert(CASE_SIZE % 16 == 0, "Case size must be multiple of 16");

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

typedef struct s_page {
  void* table;
  size_t case_per_page;
  void* cases;
} t_page;

t_page get_new_page() {
  void* page_begin = mmap(NULL, PAGE_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (page_begin == MAP_FAILED) {
    print_error("Error mmap() failed", strerror(errno));
    exit(EXIT_FAILURE);
  }

  uint8_t table_data_size = 1;
  // while (table_data_size * 256 > CASE_SIZE) {
  //   table_data_size *= 2;
  // }
  size_t case_size = CASE_SIZE + table_data_size;
  size_t case_per_page = PAGE_SIZE / case_size;
  size_t table_size = table_data_size * case_per_page;
  uint8_t table_padding = table_size % 16 == 0 ? 0 : 16 - (table_size % 16);
  t_page page;
  {
    page.table = page_begin;
    page.case_per_page = case_per_page;
    page.cases = (uint8_t*)page_begin + table_size + table_padding;
  }
  return page;
}

void free_page(t_page* page) {
  munmap(page->table, PAGE_SIZE);
  page->cases = NULL;
  page->table = NULL;
}

void* case_at(t_page* page, size_t index) {
  if (index >= page->case_per_page) {
    print_error("Error case_at(): index out of range", NULL);
    exit(EXIT_FAILURE);
  }
  return (uint8_t*)page->cases + (index * CASE_SIZE);
}

size_t get_index(t_page* page, void* ptr) {
  bool is_out_of_page = ((uint8_t*)ptr >= ((uint8_t*)page->table + PAGE_SIZE)) || ptr < page->cases;
  bool is_case_begin = ((uint8_t*)ptr - (uint8_t*)page->cases) % CASE_SIZE == 0;
  if (is_out_of_page || !is_case_begin) {
    return -1;
  }
  return ((uint8_t*)ptr - (uint8_t*)page->cases) / CASE_SIZE;
}

size_t get_size(t_page* page, size_t index) {
  if (index >= page->case_per_page) {
    print_error("Error get_size(): index out of range", NULL);
    exit(EXIT_FAILURE);
  }
  return (size_t)*((uint8_t*)page->table + index);
}

void set_size(t_page* page, size_t index, size_t size) {
  if (index >= page->case_per_page) {
    print_error("Error set_size(): index out of range", NULL);
    exit(EXIT_FAILURE);
  } else if (size > CASE_SIZE) {
    print_error("Error set_size(): size too large", NULL);
    exit(EXIT_FAILURE);
  }
  *((uint8_t*)page->table + index) = (uint8_t)size;
}

size_t get_nb_of_allocated_case(t_page* page) {
  size_t nb_of_allocated_case = 0;
  for (size_t i = 0; i < page->case_per_page; ++i) {
    if (get_size(page, i) != 0) {
      ++nb_of_allocated_case;
    }
  }
  return nb_of_allocated_case;
}

void* my_alloc(t_page* page, size_t size) {
  if (page == NULL) {
    print_error("Error my_alloc(): page is null", NULL);
    exit(EXIT_FAILURE);
  } else if (size == 0 || size > CASE_SIZE) {
    print_error("Error my_alloc(): invalid size", NULL);
    exit(EXIT_FAILURE);
  }

  for (size_t index = 0; index < page->case_per_page; ++index) {
    if (get_size(page, index) == 0) {
      set_size(page, index, size);
      return case_at(page, index);
    }
  }
  return NULL;
}

void my_free(t_page* page, void* ptr) {
  if (ptr == NULL) {
    return;
  }

  size_t index = get_index(page, ptr);
  if (index == (size_t)-1) {
    print_error("Error my_free(): invalid pointer", NULL);
    exit(EXIT_FAILURE);
  }

  if (get_size(page, index) == 0) {
    print_error("Error free(): double free", NULL);
    exit(EXIT_FAILURE);
  }
  set_size(page, index, 0);
}

size_t ft_strlen(const char* str) {
  size_t i = 0;
  while (str[i]) {
    ++i;
  }
  return i;
}

void char_swap(char* a, char* b) {
  char c = *a;
  *a = *b;
  *b = c;
}

void ft_strrev(char* str) {
  for (int i = 0, j = ft_strlen(str) - 1; i < j; ++i, --j) {
    char_swap(&str[i], &str[j]);
  }
}

void ui_to_hex_a(char dest[17], uint64_t nb) {
  const char* hex_table = "0123456789abcdef";
  const uint64_t base = 16;
  bzero(dest, 17);

  int i = 0;

  while (nb / base > 0) {
    dest[i++] = hex_table[nb % base];
    nb /= base;
  }
  dest[i] = hex_table[nb % base];
  ft_strrev(dest);
}

void ft_putstr(const char* str) {
  write(1, str, ft_strlen(str));
}

void print_addr(void* ptr) {
  ft_putstr("0x");
  char addr[17];
  ui_to_hex_a(addr, (uintptr_t)ptr);
  ft_putstr(addr);
}

void ft_putchar(const char c) {
  write(1, &c, 1);
}

void ft_putnbr_uint(uint64_t n) {
  if (n > 9) {
    ft_putnbr_uint(n / 10);
  }
  ft_putchar((n % 10) + '0');
}

void page_print(t_page* page) {
  if (page->table == NULL) {
    ft_putstr("Error: invalid page\n");
    return;
  }
  {
    ft_putstr("TINY : ");
    print_addr(page->table);
    ft_putchar('\n');
  }

  void* case_ptr;
  size_t total_size = 0;
  for (size_t i = 0; i < page->case_per_page; i++) {
    size_t size = get_size(page, i);
    if (size != 0) {
      case_ptr = case_at(page, i);
      ft_putnbr_uint(i);
      ft_putstr(": ");
      print_addr(case_ptr);
      ft_putstr(" - ");
      print_addr((void*)((uint8_t*)case_ptr + size));

      ft_putstr(" :  ");
      ft_putnbr_uint(size);
      ft_putstr(" bytes\n");

      total_size += size;
    }
  }

  ft_putstr("Total : ");
  ft_putnbr_uint(total_size);
  ft_putstr(" bytes\n");
}

void print_test_result(bool isOk, const char* test_name) {
  static const char* green = "\033[32m";
  static const char* red = "\033[31m";
  static const char* reset = "\033[0m";
  if (isOk) {
    ft_putstr(green);
    ft_putstr("OK ");
  } else {
    ft_putstr(red);
    ft_putstr("KO ");
  }
  ft_putstr(test_name);
  ft_putstr("\n");
  ft_putstr(reset);
}

void print_test_fail(const char* file, const int line, const char* func) {
  ft_putstr(file);
  ft_putstr(":");
  ft_putnbr_uint((uint64_t)line);
  ft_putstr("(");
  ft_putstr(func);
  ft_putstr("())\n");
}

bool test_simple_case() {
  t_page page = get_new_page();

  void* ptr1 = my_alloc(&page, 10);
  void* ptr2 = my_alloc(&page, 11);
  void* ptr3 = my_alloc(&page, 12);

  if ((uintptr_t)ptr2 - (uintptr_t)ptr1 != CASE_SIZE) {
    PRINT_TEST_FAIL(print_test_fail);
    munmap(page.table, PAGE_SIZE);
    return (false);
  }
  if ((uintptr_t)ptr3 - (uintptr_t)ptr2 != CASE_SIZE) {
    PRINT_TEST_FAIL(print_test_fail);
    munmap(page.table, PAGE_SIZE);
    return (false);
  }

  munmap(page.table, PAGE_SIZE);
  return true;
}

bool test_addr_16_aligned() {
  t_page page = get_new_page();

  void* ptr1 = my_alloc(&page, 11);
  void* ptr2 = my_alloc(&page, 12);
  void* ptr3 = my_alloc(&page, 13);

  if ((uintptr_t)ptr1 % 16 != 0) {
    PRINT_TEST_FAIL(print_test_fail);
    munmap(page.table, PAGE_SIZE);
    return (false);
  }
  if ((uintptr_t)ptr2 % 16 != 0) {
    PRINT_TEST_FAIL(print_test_fail);
    munmap(page.table, PAGE_SIZE);
    return (false);
  }
  if ((uintptr_t)ptr3 % 16 != 0) {
    PRINT_TEST_FAIL(print_test_fail);
    munmap(page.table, PAGE_SIZE);
    return (false);
  }

  munmap(page.table, PAGE_SIZE);
  return true;
}

bool test_realloc() {
  t_page page = get_new_page();

  void* ptr1 = my_alloc(&page, 11);
  void* ptr2 = my_alloc(&page, 12);
  void* ptr3 = my_alloc(&page, 13);

  {
    my_free(&page, ptr1);
    void* newptr = my_alloc(&page, 12);
    if (ptr1 != newptr) {
      PRINT_TEST_FAIL(print_test_fail);
      munmap(page.table, PAGE_SIZE);
      return false;
    }
  }
  {
    my_free(&page, ptr2);
    void* newptr = my_alloc(&page, 12);
    if (ptr2 != newptr) {
      PRINT_TEST_FAIL(print_test_fail);
      munmap(page.table, PAGE_SIZE);
      return false;
    }
  }
  {
    my_free(&page, ptr3);
    void* newptr = my_alloc(&page, 12);
    if (ptr3 != newptr) {
      PRINT_TEST_FAIL(print_test_fail);
      munmap(page.table, PAGE_SIZE);
      return false;
    }
  }

  munmap(page.table, PAGE_SIZE);
  return true;
}

bool test_fill_full_page() {
  t_page page = get_new_page();

  size_t index = 0;
  void* ptr = NULL;
  void* ptr_tab[1000] = {NULL};
  while ((ptr = my_alloc(&page, CASE_SIZE)) != NULL) {
    ptr_tab[index] = ptr;
    ++index;
  }
  if (get_nb_of_allocated_case(&page) != page.case_per_page) {
    munmap(page.table, PAGE_SIZE);
    return false;
  }
  for (int i = 0; ptr_tab[i] != NULL; ++i) {
    my_free(&page, ptr_tab[i]);
  }
  if (get_nb_of_allocated_case(&page) != 0) {
    munmap(page.table, PAGE_SIZE);
    return false;
  }
  munmap(page.table, PAGE_SIZE);
  return true;
}

bool test_null_free() {
  t_page page = get_new_page();

  my_free(&page, NULL);

  if (get_nb_of_allocated_case(&page) != 0) {
    munmap(page.table, PAGE_SIZE);
    return false;
  }

  void* ptr1 = my_alloc(&page, 11);
  void* ptr2 = my_alloc(&page, 12);
  void* ptr3 = my_alloc(&page, 13);

  if (get_nb_of_allocated_case(&page) != 3) {
    munmap(page.table, PAGE_SIZE);
    return false;
  }

  my_free(&page, NULL);
  my_free(&page, NULL);
  my_free(&page, NULL);

  if (get_nb_of_allocated_case(&page) != 3) {
    munmap(page.table, PAGE_SIZE);
    return false;
  }

  my_free(&page, ptr1);
  my_free(&page, NULL);

  if (get_nb_of_allocated_case(&page) != 2) {
    munmap(page.table, PAGE_SIZE);
    return false;
  }

  my_free(&page, ptr2);
  my_free(&page, NULL);
  my_free(&page, ptr3);
  my_free(&page, NULL);

  if (get_nb_of_allocated_case(&page) != 0) {
    munmap(page.table, PAGE_SIZE);
    return false;
  }

  munmap(page.table, PAGE_SIZE);
  return true;
}

bool test_table_intact() {
  t_page page = get_new_page();

  // Une taille differente par case : une table decalee ou ecrasee ne peut pas
  // retomber par hasard sur les bonnes valeurs.
  for (size_t i = 0; i < page.case_per_page; ++i) {
    void* ptr = my_alloc(&page, (i % CASE_SIZE) + 1);
    if (ptr == NULL) {
      PRINT_TEST_FAIL(print_test_fail);
      munmap(page.table, PAGE_SIZE);
      return false;
    }
    // On remplit toute la case, pas seulement la taille demandee.
    memset(ptr, 0xFF, CASE_SIZE);
  }

  for (size_t i = 0; i < page.case_per_page; ++i) {
    if (get_size(&page, i) != (i % CASE_SIZE) + 1) {
      PRINT_TEST_FAIL(print_test_fail);
      munmap(page.table, PAGE_SIZE);
      return false;
    }
  }

  munmap(page.table, PAGE_SIZE);
  return true;
}

int main() {
  print_test_result(test_simple_case(), "test_simple_case");
  print_test_result(test_addr_16_aligned(), "test_is_addr_16_aligned");
  print_test_result(test_realloc(), "test_realloc");
  print_test_result(test_fill_full_page(), "test_fill_full_page");
  print_test_result(test_null_free(), "test_null_free");
  print_test_result(test_table_intact(), "test_table_intact");
}
