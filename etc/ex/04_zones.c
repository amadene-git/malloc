#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define ZONE_SIZE sysconf(_SC_PAGESIZE)
#define SLOT_SIZE 128
#define PRINT_TEST_FAIL(fn) fn(__FILE__, __LINE__, __func__)
static_assert(SLOT_SIZE % 16 == 0, "Case size must be multiple of 16");

void* global_ptr = NULL;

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

typedef struct s_zone {
  struct s_zone* next_zone;
  void* table;
  size_t slot_per_zone;
  void* slots;
} t_zone;

void* alloc_new_zone() {
  void* zone_begin = mmap(NULL, ZONE_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (zone_begin == MAP_FAILED) {
    print_error("Error mmap() failed", strerror(errno));
    exit(EXIT_FAILURE);
  }
  return zone_begin;
}

t_zone* init_zone(void* zone_begin) {
  uint8_t table_data_size = 1;
  // while (table_data_size * 256 > SLOT_SIZE) {
  //   table_data_size *= 2;
  // }
  size_t slot_size = SLOT_SIZE + table_data_size;
  size_t slot_per_zone = (ZONE_SIZE - sizeof(t_zone)) / slot_size;
  size_t table_size = table_data_size * slot_per_zone;
  t_zone* zone = (t_zone*)zone_begin;
  {
    zone->next_zone = NULL;
    zone->table = (void*)((uint8_t*)zone_begin + sizeof(t_zone));
    zone->slot_per_zone = slot_per_zone;

    uint8_t table_padding =
        ((uintptr_t)zone->table + table_size) % 16 == 0 ? 0 : 16 - (((uintptr_t)zone->table + table_size) % 16);
    zone->slots = (uint8_t*)zone->table + table_size + table_padding;
  }

  return zone;
}

t_zone* insert_next_zone(t_zone* zone) {
  if (zone == NULL) {
    return NULL;
  }
  if (global_ptr == NULL) {
    global_ptr = (void*)zone;
  } else if (global_ptr > (void*)zone) {
    zone->next_zone = global_ptr;
    global_ptr = (void*)zone;
  } else {
    t_zone* zone_it = (t_zone*)global_ptr;
    while (zone_it != NULL && zone_it < zone) {
      if (zone_it->next_zone > zone) {
        zone->next_zone = zone_it->next_zone;
        zone_it->next_zone = zone;
        break;
      } else if (zone_it->next_zone == NULL) {
        zone_it->next_zone = zone;
        break;
      } else {
        zone_it = zone_it->next_zone;
      }
    }
  }
  return zone;
}

void free_zone(t_zone* zone) {
  t_zone* zone_it = (t_zone*)global_ptr;
  if (global_ptr == zone) {
    global_ptr = zone->next_zone;
  } else {
    while (zone_it != NULL) {
      if (zone_it->next_zone == zone) {
        zone_it->next_zone = zone->next_zone;
        break;
      }
      zone_it = zone_it->next_zone;
    }
  }
  if (munmap(zone, ZONE_SIZE) == -1) {
    print_error("Error munmap() failed", strerror(errno));
    exit(EXIT_FAILURE);
  }
}

bool is_valid_zone(t_zone* zone) {
  if (zone == NULL) {
    ft_putstr("zone == NULL\n");
    return false;
  } else if (zone->table == NULL) {
    ft_putstr("zone->table == NULL\n");
    return false;
  } else if (zone->slot_per_zone == 0) {
    ft_putstr("zone->slot_per_zone == 0\n");
    return false;
  } else if (zone->slots == NULL) {
    ft_putstr("zone->slots == NULL\n");
    return false;
  }
  return true;
}

void* slot_at(t_zone* zone, size_t index) {
  if (!is_valid_zone(zone)) {
    print_error("Error slot_at(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }
  if (index >= zone->slot_per_zone) {
    print_error("Error slot_at(): index out of range", NULL);
    exit(EXIT_FAILURE);
  }
  return (uint8_t*)zone->slots + (index * SLOT_SIZE);
}

size_t get_slot_index(t_zone* zone, void* ptr) {
  if (!is_valid_zone(zone)) {
    print_error("Error get_slot_index(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }

  bool is_out_of_zone = ((uint8_t*)ptr >= ((uint8_t*)zone + ZONE_SIZE)) || ptr < zone->slots;
  bool is_slot_begin = ((uint8_t*)ptr - (uint8_t*)zone->slots) % SLOT_SIZE == 0;
  if (is_out_of_zone || !is_slot_begin) {
    return -1;
  }
  return ((uint8_t*)ptr - (uint8_t*)zone->slots) / SLOT_SIZE;
}

size_t get_slot_size(t_zone* zone, size_t index) {
  if (!is_valid_zone(zone)) {
    print_error("Error get_slot_size(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }

  if (index >= zone->slot_per_zone) {
    print_error("Error get_slot_size(): index out of range", NULL);
    exit(EXIT_FAILURE);
  }
  return (size_t)*((uint8_t*)zone->table + index);
}

void set_slot_size(t_zone* zone, size_t index, size_t size) {
  if (!is_valid_zone(zone)) {
    print_error("Error set_slot_size(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }
  if (index >= zone->slot_per_zone) {
    print_error("Error set_slot_size(): index out of range", NULL);
    exit(EXIT_FAILURE);
  } else if (size > SLOT_SIZE) {
    print_error("Error set_slot_size(): size too large", NULL);
    exit(EXIT_FAILURE);
  }
  *((uint8_t*)zone->table + index) = (uint8_t)size;
}

size_t get_nb_of_allocated_slots(t_zone* zone) {
  if (!is_valid_zone(zone)) {
    print_error("Error get_nb_of_allocated_slots(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }

  size_t nb_of_allocated_slot = 0;
  for (size_t i = 0; i < zone->slot_per_zone; ++i) {
    if (get_slot_size(zone, i) != 0) {
      ++nb_of_allocated_slot;
    }
  }
  return nb_of_allocated_slot;
}

bool is_zone_empty(t_zone* zone) {
  return get_nb_of_allocated_slots(zone) == 0;
}

size_t get_nb_of_available_slots(t_zone* zone) {
  size_t allocated_slots = get_nb_of_allocated_slots(zone);
  return zone->slot_per_zone - allocated_slots;
}

void* get_available_slot(t_zone* zone, size_t size) {
  if (!is_valid_zone(zone)) {
    print_error("Error get_available_slot(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }
  if (zone == NULL) {
    print_error("Error get_available_slot(): zone is null", NULL);
    exit(EXIT_FAILURE);
  } else if (size == 0 || size > SLOT_SIZE) {
    print_error("Error get_available_slot(): invalid size", NULL);
    exit(EXIT_FAILURE);
  }

  for (size_t index = 0; index < zone->slot_per_zone; ++index) {
    if (get_slot_size(zone, index) == 0) {
      set_slot_size(zone, index, size);
      return slot_at(zone, index);
    }
  }
  return NULL;
}

void free_slot(t_zone* zone, void* ptr) {
  if (!is_valid_zone(zone)) {
    print_error("Error free_slot(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }
  if (ptr == NULL) {
    return;
  }

  size_t index = get_slot_index(zone, ptr);
  if (index == (size_t)-1) {
    print_error("Error free_slot(): invalid pointer", NULL);
    exit(EXIT_FAILURE);
  }

  if (get_slot_size(zone, index) == 0) {
    print_error("Error free(): double free", NULL);
    exit(EXIT_FAILURE);
  }
  set_slot_size(zone, index, 0);
}

size_t print_zone(t_zone* zone) {
  if (!is_valid_zone(zone)) {
    print_error("Error print_zone(): invalid zone", NULL);
    exit(EXIT_FAILURE);
  }
  {
    ft_putstr("TINY : ");
    print_addr(zone);
    ft_putchar('\n');
  }

  void* slot_ptr;
  size_t total_size = 0;
  for (size_t i = 0; i < zone->slot_per_zone; i++) {
    size_t size = get_slot_size(zone, i);
    if (size != 0) {
      slot_ptr = slot_at(zone, i);
      // ft_putnbr_uint(i);
      // ft_putstr(": ");
      print_addr(slot_ptr);
      ft_putstr(" - ");
      print_addr((void*)((uint8_t*)slot_ptr + size));

      ft_putstr(" :  ");
      ft_putnbr_uint(size);
      ft_putstr(" bytes\n");

      total_size += size;
    }
  }

  // ft_putstr("Total : ");
  // ft_putnbr_uint(total_size);
  // ft_putstr(" bytes\n");
  return total_size;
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

bool test_simple_slot() {
  t_zone* zone = init_zone(alloc_new_zone());

  void* ptr1 = get_available_slot(zone, 10);
  void* ptr2 = get_available_slot(zone, 11);
  void* ptr3 = get_available_slot(zone, 12);

  if ((uintptr_t)ptr2 - (uintptr_t)ptr1 != SLOT_SIZE) {
    PRINT_TEST_FAIL(print_test_fail);
    munmap(zone->table, ZONE_SIZE);
    return (false);
  }
  if ((uintptr_t)ptr3 - (uintptr_t)ptr2 != SLOT_SIZE) {
    PRINT_TEST_FAIL(print_test_fail);
    munmap(zone->table, ZONE_SIZE);
    return (false);
  }

  free_zone(zone);
  return true;
}

bool test_addr_16_aligned() {
  t_zone* zone = init_zone(alloc_new_zone());

  void* ptr1 = get_available_slot(zone, 11);
  void* ptr2 = get_available_slot(zone, 12);
  void* ptr3 = get_available_slot(zone, 13);

  if ((uintptr_t)ptr1 % 16 != 0) {
    PRINT_TEST_FAIL(print_test_fail);
    free_zone(zone);
    return (false);
  }
  if ((uintptr_t)ptr2 % 16 != 0) {
    PRINT_TEST_FAIL(print_test_fail);
    free_zone(zone);
    return (false);
  }
  if ((uintptr_t)ptr3 % 16 != 0) {
    PRINT_TEST_FAIL(print_test_fail);
    free_zone(zone);
    return (false);
  }

  free_zone(zone);
  return true;
}

bool test_realloc() {
  t_zone* zone = init_zone(alloc_new_zone());

  void* ptr1 = get_available_slot(zone, 11);
  void* ptr2 = get_available_slot(zone, 12);
  void* ptr3 = get_available_slot(zone, 13);

  {
    free_slot(zone, ptr1);
    void* newptr = get_available_slot(zone, 12);
    if (ptr1 != newptr) {
      PRINT_TEST_FAIL(print_test_fail);
      free_zone(zone);
      return false;
    }
  }
  {
    free_slot(zone, ptr2);
    void* newptr = get_available_slot(zone, 12);
    if (ptr2 != newptr) {
      PRINT_TEST_FAIL(print_test_fail);
      free_zone(zone);
      return false;
    }
  }
  {
    free_slot(zone, ptr3);
    void* newptr = get_available_slot(zone, 12);
    if (ptr3 != newptr) {
      PRINT_TEST_FAIL(print_test_fail);
      free_zone(zone);
      return false;
    }
  }

  free_zone(zone);
  return true;
}

bool test_fill_full_zone() {
  t_zone* zone = init_zone(alloc_new_zone());

  size_t index = 0;
  void* ptr = NULL;
  void* ptr_tab[1000] = {NULL};
  while ((ptr = get_available_slot(zone, SLOT_SIZE)) != NULL) {
    ptr_tab[index] = ptr;
    ++index;
  }
  if (get_nb_of_allocated_slots(zone) != zone->slot_per_zone) {
    free_zone(zone);
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }
  for (int i = 0; ptr_tab[i] != NULL; ++i) {
    free_slot(zone, ptr_tab[i]);
  }
  if (get_nb_of_allocated_slots(zone) != 0) {
    free_zone(zone);
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }
  free_zone(zone);
  return true;
}

bool test_null_free() {
  t_zone* zone = init_zone(alloc_new_zone());

  free_slot(zone, NULL);

  if (get_nb_of_allocated_slots(zone) != 0) {
    free_zone(zone);
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  void* ptr1 = get_available_slot(zone, 11);
  void* ptr2 = get_available_slot(zone, 12);
  void* ptr3 = get_available_slot(zone, 13);

  if (get_nb_of_allocated_slots(zone) != 3) {
    free_zone(zone);
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  free_slot(zone, NULL);
  free_slot(zone, NULL);
  free_slot(zone, NULL);

  if (get_nb_of_allocated_slots(zone) != 3) {
    free_zone(zone);
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  free_slot(zone, ptr1);
  free_slot(zone, NULL);

  if (get_nb_of_allocated_slots(zone) != 2) {
    munmap(zone->table, ZONE_SIZE);
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  free_slot(zone, ptr2);
  free_slot(zone, NULL);
  free_slot(zone, ptr3);
  free_slot(zone, NULL);

  if (get_nb_of_allocated_slots(zone) != 0) {
    free_zone(zone);
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  free_zone(zone);
  return true;
}

bool test_table_intact() {
  t_zone* zone = init_zone(alloc_new_zone());

  for (size_t i = 0; i < zone->slot_per_zone; ++i) {
    void* ptr = get_available_slot(zone, (i % SLOT_SIZE) + 1);
    if (ptr == NULL) {
      PRINT_TEST_FAIL(print_test_fail);
      free_zone(zone);
      PRINT_TEST_FAIL(print_test_fail);
      return false;
    }
    // On remplit toute la slot, pas seulement la taille demandee.
    memset(ptr, 0xFF, SLOT_SIZE);
  }

  for (size_t i = 0; i < zone->slot_per_zone; ++i) {
    if (get_slot_size(zone, i) != (i % SLOT_SIZE) + 1) {
      PRINT_TEST_FAIL(print_test_fail);
      free_zone(zone);
      PRINT_TEST_FAIL(print_test_fail);
      return false;
    }
  }

  free_zone(zone);
  return true;
}

void free_all_zones() {
  while (global_ptr) {
    free_zone(global_ptr);
  }
}

bool test_zone_simple_case() {
  t_zone* zones[5] = {NULL};
  zones[0] = init_zone(alloc_new_zone());
  zones[1] = init_zone(alloc_new_zone());
  zones[2] = init_zone(alloc_new_zone());
  zones[3] = init_zone(alloc_new_zone());
  zones[4] = init_zone(alloc_new_zone());
  {
    for (int j = 4; j > 0; --j) {  // bubble sort zones
      for (int i = 0; i < j; ++i) {
        if (zones[i] > zones[i + 1]) {
          t_zone* tmp = zones[i];
          zones[i] = zones[i + 1];
          zones[i + 1] = tmp;
        }
      }
    }
    insert_next_zone(zones[1]);
    insert_next_zone(zones[0]);
    insert_next_zone(zones[3]);
    insert_next_zone(zones[2]);
    insert_next_zone(zones[4]);
    t_zone* zone_it = global_ptr;
    if (zone_it == NULL) {
      PRINT_TEST_FAIL(print_test_fail);
      return false;
    }
    int i = 0;
    while (zone_it) {
      // print_zone(zone_it);
      if (zone_it->next_zone && zone_it > zone_it->next_zone) {
        PRINT_TEST_FAIL(print_test_fail);
        return false;
      }
      zone_it = zone_it->next_zone;
      ++i;
    }
    if (i != 5) {
      PRINT_TEST_FAIL(print_test_fail);
      return false;
    }
  }

  free_all_zones();
  return true;
}

void* my_alloc(const size_t size) {
  t_zone* zone_it = global_ptr;
  void* ptr = NULL;
  while (zone_it) {
    ptr = get_available_slot(zone_it, size);
    if (ptr != NULL) {
      return ptr;
    }
    zone_it = zone_it->next_zone;
  }
  t_zone* new_zone = init_zone(alloc_new_zone());
  insert_next_zone(new_zone);
  return get_available_slot(new_zone, size);
}

bool test_my_alloc_simple_case() {
  my_alloc(12);
  size_t slot_per_zone = ((t_zone*)global_ptr)->slot_per_zone;

  for (size_t i = 0; i < slot_per_zone; ++i) {
    my_alloc(12);
  }

  t_zone* zone = (t_zone*)global_ptr;
  size_t nb_zone = 0;
  while (zone) {
    // print_zone(zone);
    // ft_putchar('\n');
    zone = zone->next_zone;
    ++nb_zone;
  }
  if (nb_zone != 2) {
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  free_all_zones();
  return true;
}

t_zone* get_zone_by_slot(const void* ptr) {
  if (global_ptr == NULL || ptr == NULL) {
    return NULL;
  }
  t_zone* zone_it = global_ptr;
  while (zone_it) {
    if ((uintptr_t)ptr >= (uintptr_t)zone_it && (uint8_t*)ptr < (uint8_t*)zone_it + ZONE_SIZE) {
      return zone_it;
    }
    zone_it = zone_it->next_zone;
  }
  return NULL;
}

size_t get_nb_of_empty_zone() {
  t_zone* zone = global_ptr;

  size_t empty_zones = 0;
  while (zone) {
    if (is_zone_empty(zone)) {
      ++empty_zones;
    }
    zone = zone->next_zone;
  }
  return empty_zones;
}

void my_free(void* ptr) {
  if (ptr == NULL) {
    return;
  }
  t_zone* zone = get_zone_by_slot(ptr);
  if (zone == NULL) {
    print_error("Error my_free(): invalid pointer", NULL);
    exit(EXIT_FAILURE);
  }
  size_t index = get_slot_index(zone, ptr);
  if (index == (size_t)-1 || get_slot_size(zone, index) == 0) {
    print_error("Error my_free(): invalid pointer", NULL);
    exit(EXIT_FAILURE);
  }
  free_slot(zone, ptr);
  if (is_zone_empty(zone) && get_nb_of_empty_zone() > 1) {
    free_zone(zone);
  }
}

size_t get_nb_zones() {
  size_t nb_zone = 0;
  t_zone* zone = (t_zone*)global_ptr;
  while (zone) {
    ++nb_zone;
    zone = zone->next_zone;
  }
  return nb_zone;
}

bool test_my_free_simple_case() {
  t_zone* zone1 = insert_next_zone(init_zone(alloc_new_zone()));
  t_zone* zone2 = insert_next_zone(init_zone(alloc_new_zone()));

  char* ptr = NULL;
  int i = 0;
  while (get_nb_of_available_slots(zone1) != 0 || get_nb_of_available_slots(zone2) != 0) {
    ptr = my_alloc(SLOT_SIZE);
    memset(ptr, '0' + i, SLOT_SIZE - 1);
  }

  if (get_nb_zones() != 2) {
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  ptr = slot_at(zone2, 10);
  my_free(ptr);

  void* ptr2 = my_alloc(12);
  if (ptr != ptr2) {
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }
  free_all_zones();
  return true;
}

bool test_my_free_keep_one_zone_free() {
  t_zone* zone1 = insert_next_zone(init_zone(alloc_new_zone()));
  t_zone* zone2 = insert_next_zone(init_zone(alloc_new_zone()));

  char* ptr = NULL;
  int i = 0;
  while (get_nb_of_available_slots(zone1) != 0 || get_nb_of_available_slots(zone2) != 0) {
    ptr = my_alloc(SLOT_SIZE);
    memset(ptr, '0' + i, SLOT_SIZE - 1);
  }
  if (get_nb_zones() != 2) {
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }

  size_t slot_per_zone = zone1->slot_per_zone;
  for (size_t index = 0; index < slot_per_zone; ++index) {
    my_free(slot_at(zone1, index));
  }
  slot_per_zone = zone2->slot_per_zone;
  for (size_t index = 0; index < slot_per_zone; ++index) {
    my_free(slot_at(zone2, index));
  }
  if (get_nb_zones() != 1) {
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }
  free_all_zones();
  return true;
}

bool test_null_my_free() {
  t_zone* zone1 = insert_next_zone(init_zone(alloc_new_zone()));

  char* ptr = NULL;
  int i = 0;
  while (get_nb_of_available_slots(zone1) != 0) {
    ptr = my_alloc(SLOT_SIZE);
    memset(ptr, '0' + i, SLOT_SIZE - 1);
  }

  my_free(NULL);
  my_free(NULL);
  my_free(NULL);

  if (get_nb_of_available_slots(zone1) != 0) {
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }
  if (get_nb_zones() != 1) {
    PRINT_TEST_FAIL(print_test_fail);
    return false;
  }
  free_all_zones();
  return true;
}

bool test_several_alloc_free() {
  for (int i = 0; i < 10000; ++i) {
    my_free(my_alloc(1));
    if (get_nb_zones() != 1) {
      PRINT_TEST_FAIL(print_test_fail);
      return false;
    }
  }
  return true;
}

void print_all_zone() {
  t_zone* zone = global_ptr;
  size_t total_size = 0;
  while (zone) {
    total_size += print_zone(zone);
    zone = zone->next_zone;
  }

  ft_putstr("Total : ");
  ft_putnbr_uint(total_size);
  ft_putstr(" bytes\n");
}

// ---------------------------------------------------------------------------
// Tests des pointeurs refuses par my_free().
// my_free() appelle exit() sur un pointeur invalide : on lance donc chaque
// appel dans un processus enfant, et le parent regarde comment il s'est termine.
// ---------------------------------------------------------------------------
#include <sys/wait.h>

// Renvoie true si my_free(ptr) a ete refuse, c'est-a-dire si l'enfant s'est
// termine en erreur (code de sortie non nul, ou tue par un signal).
bool my_free_is_refused(void* ptr) {
  // Vider les tampons de stdio avant fork(), sinon l'enfant herite du texte
  // en attente et l'affiche une seconde fois en appelant exit().
  fflush(stdout);
  fflush(stderr);

  pid_t pid = fork();
  if (pid == -1) {
    print_error("Error fork() failed", strerror(errno));
    exit(EXIT_FAILURE);
  }
  if (pid == 0) {
    // Enfant : on fait taire le message d'erreur attendu de my_free().
    close(STDERR_FILENO);
    my_free(ptr);
    _exit(0);  // my_free() est revenu normalement : le pointeur a ete accepte
  }

  int status = 0;
  if (waitpid(pid, &status, 0) == -1) {
    print_error("Error waitpid() failed", strerror(errno));
    exit(EXIT_FAILURE);
  }
  return !(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

// Pointeurs a l'interieur d'une zone, mais qui ne sont pas le debut d'un slot alloue.
bool test_my_free_invalid_pointers() {
  void* ptr = my_alloc(12);
  t_zone* zone = get_zone_by_slot(ptr);
  size_t index = get_slot_index(zone, ptr);

  if (!my_free_is_refused((uint8_t*)ptr + 1)) {  // milieu d'un slot
    PRINT_TEST_FAIL(print_test_fail);
    free_all_zones();
    return false;
  }
  if (!my_free_is_refused(zone)) {  // en-tete de la zone
    PRINT_TEST_FAIL(print_test_fail);
    free_all_zones();
    return false;
  }
  if (!my_free_is_refused(zone->table)) {  // table de la zone
    PRINT_TEST_FAIL(print_test_fail);
    free_all_zones();
    return false;
  }
  if (!my_free_is_refused(slot_at(zone, index + 1))) {  // slot jamais alloue
    PRINT_TEST_FAIL(print_test_fail);
    free_all_zones();
    return false;
  }

  // Le parent n'a pas ete touche par les enfants : ptr est toujours alloue.
  if (get_slot_size(zone, index) != 12) {
    PRINT_TEST_FAIL(print_test_fail);
    free_all_zones();
    return false;
  }

  free_all_zones();
  return true;
}

// Pointeur qui n'appartient a aucune zone (ici, une variable de la pile).
bool test_my_free_outside_zones() {
  void* ptr = my_alloc(12);
  int on_stack = 0;

  if (!my_free_is_refused(&on_stack)) {
    PRINT_TEST_FAIL(print_test_fail);
    free_all_zones();
    return false;
  }

  my_free(ptr);
  free_all_zones();
  return true;
}

// Liberer deux fois le meme pointeur.
bool test_my_free_double_free() {
  void* ptr1 = my_alloc(12);
  void* ptr2 = my_alloc(12);  // garde la zone non vide apres le premier free

  my_free(ptr1);
  if (!my_free_is_refused(ptr1)) {
    PRINT_TEST_FAIL(print_test_fail);
    free_all_zones();
    return false;
  }

  my_free(ptr2);
  free_all_zones();
  return true;
}

int main() {
  print_test_result(test_simple_slot(), "test_simple_slot");
  print_test_result(test_addr_16_aligned(), "test_is_addr_16_aligned");
  print_test_result(test_realloc(), "test_realloc");
  print_test_result(test_fill_full_zone(), "test_fill_full_zone");
  print_test_result(test_null_free(), "test_null_free");
  print_test_result(test_table_intact(), "test_table_intact");
  print_test_result(test_zone_simple_case(), "test_zone_simple_case");
  print_test_result(test_my_alloc_simple_case(), "test_my_alloc_simple_case");
  print_test_result(test_my_free_simple_case(), "test_my_free_simple_case");
  print_test_result(test_my_free_keep_one_zone_free(), "test_my_free_keep_one_zone_free");
  print_test_result(test_null_my_free(), "test_null_my_free");
  print_test_result(test_several_alloc_free(), "test_several_alloc_free");
  print_test_result(test_my_free_invalid_pointers(), "test_my_free_invalid_pointers");
  print_test_result(test_my_free_outside_zones(), "test_my_free_outside_zones");
  print_test_result(test_my_free_double_free(), "test_my_free_double_free");
}
