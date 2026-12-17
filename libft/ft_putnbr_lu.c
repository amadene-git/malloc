#include <libft.h>

void ft_putnbr_lu(uint64_t n) {
  if (n > 9) {
    ft_putnbr_lu(n / 10);
  }
  ft_putchar((n % 10) + '0');
}