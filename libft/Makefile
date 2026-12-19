# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: admadene <marvin@42.fr>                    +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2019/07/16 13:56:44 by admadene          #+#    #+#              #
#    Updated: 2021/01/12 16:28:11 by amadene          ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME		= libft.a

SRCS		=	ft_bzero.c\
					ft_putaddr.c\
				  ft_putchar.c\
				  ft_puterr.c\
				  ft_putnbr_lu.c\
				  ft_putstr.c\
				  ft_strlen.c


CC			= gcc
CFLAGS		= -Wall -Wextra -Werror -fPIC

OBJS 		= $(SRCS:%.c=$(OBJS_DIR)/%.o)
OBJS_DIR	= ./objs
DEP 		= $(OBJS:%.o=%.d)

INCLUDE 	= -I .


all		:	${NAME}

$(NAME)	: 	$(OBJS_DIR) ${OBJS}
				ar rc ${NAME} ${OBJS}

$(OBJS_DIR):
			mkdir -p $(OBJS_DIR)

-include $(DEP)
$(OBJS_DIR)/%.o	:	%.c
						${CC} ${CFLAGS} $(INCLUDE) -MMD -c $< -o $@


clean	:
			rm -rf $(OBJS_DIR)

fclean	:	clean
			rm -rf ${NAME}

re	:	fclean all


.PHONY	:	all clean fclean re
