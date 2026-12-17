#include <libft.h>

void ft_puterr(const char* msg) {
  write(STDERR_FILENO, msg, ft_strlen(msg));
  write(STDERR_FILENO, "\n", 1);
}