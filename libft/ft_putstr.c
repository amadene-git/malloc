#include <libft.h>

void ft_putstr(const char* str) {
  write(STDOUT_FILENO, str, ft_strlen(str));
}