#include <libft.h>

static void char_swap(char* a, char* b) {
  char c = *a;
  *a = *b;
  *b = c;
}

static void ft_strrev(char* str) {
  for (int i = 0, j = ft_strlen(str) - 1; i < j; ++i, --j) {
    char_swap(&str[i], &str[j]);
  }
}

static void ft_bzero(void* s, size_t n) {
  unsigned char* str;

  str = (unsigned char*)s;
  while (n--) *str++ = 0;
}

static void ui_to_hex_a(char dest[17], uint64_t nb) {
  const char* hex_table = "0123456789ABCDEF";
  const uint64_t base = 16;
  ft_bzero(dest, 17);

  int i = 0;

  while (nb / base > 0) {
    dest[i++] = hex_table[nb % base];
    nb /= base;
  }
  dest[i] = hex_table[nb % base];
  ft_strrev(dest);
}

void ft_putaddr(void* ptr) {
  ft_putstr("0x");
  char addr[17];
  ui_to_hex_a(addr, (uintptr_t)ptr);
  ft_putstr(addr);
}