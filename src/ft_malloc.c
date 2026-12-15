#include <ft_malloc.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

static void* memory_table = NULL;

static void encodeMemoryInfo(t_memory_infos memoryInfo) {
  if (!memory_table) {
    write(2, "memory table is empty\n", 22);
    return;
  }
  *((t_memory_infos*)memory_table) = memoryInfo;
}

static t_memory_infos decodeMemoryInfo() {
  if (!memory_table) {
    write(2, "memory table is empty\n", 22);
    t_memory_infos a;
    a.nb_of_alloc = 0;
    return a;
  }
  return *((t_memory_infos*)memory_table);
}

void create_memory_table() {
  const __uint64_t page_size = sysconf(_SC_PAGESIZE);
  // printf("Page size: %ld\n", page_size);

  memory_table = mmap(NULL, page_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  t_memory_infos memoryInfo;
  memoryInfo.nb_of_alloc = 0;
  encodeMemoryInfo(memoryInfo);
}

void* malloc(size_t size) {
  (void)size;
  if (!memory_table) {
    write(1, "creating memory table", 21);
    create_memory_table();
  }
  write(2, "malloc() empty was called\n", 26);
  return NULL;
}

void show_alloc_mem() {
}