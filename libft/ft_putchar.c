#include <libft.h>

void ft_putchar(const char c) {
  write(STDOUT_FILENO, &c, 1);
}