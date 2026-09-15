ifeq ($(HOSTTYPE),)
HOSTTYPE := $(shell uname -m)_$(shell uname -s)
endif

NAME		= libft_malloc_$(HOSTTYPE).so

CC			= gcc
CFLAGS	= -Wall -Wextra -Werror -fPIC # -fPIC --> position independent code flag 

INCLUDE = -I include
SRC_DIR = src
OBJ_DIR	= objs


SRC			= $(SRC_DIR)/ft_malloc.c

OBJS		= $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

all							:	$(NAME)
$(NAME)					: $(OBJ_DIR) $(OBJS)
										$(CC) $(CFLAGS) -shared $(OBJS) -o $@
										ln -s $@ libft_malloc.so
$(OBJ_DIR)			:
										mkdir -p $(OBJ_DIR)
$(OBJ_DIR)/%.o	: $(SRC_DIR)/%.c
										$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
clean:
					rm -rf $(OBJ_DIR)

fclean:	clean
					rm -rf $(NAME)

re: fclean all


.PHONY: make clean fclean re $(NAME)

# LD_PRELOAD=./libft_malloc.so ./some_program