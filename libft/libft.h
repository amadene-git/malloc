#ifndef LIBFT_H
#define LIBFT_H

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

void ft_bzero(void* s, size_t n);
void ft_putaddr(void* ptr);
void ft_putchar(const char c);
void ft_puterr(const char* msg);
void ft_putnbr_lu(uint64_t n);
void ft_putstr(const char* str);
size_t ft_strlen(const char* str);

#endif