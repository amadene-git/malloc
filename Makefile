ifeq ($(HOSTTYPE),)
HOSTTYPE := $(shell uname -m)_$(shell uname -s)
endif

NAME			= libft_malloc_$(HOSTTYPE).so
SYM_NAME	= libft_malloc.so

CC			= gcc
CFLAGS	= -Wall -Wextra -Werror -fPIC -Wpointer-arith # -fPIC --> position independent code flag

INCLUDE = -I include -I libft
SRC_DIR = src
OBJ_DIR	= objs

FT_DIR	= libft
LIBFT		= $(FT_DIR)/libft.a
MAPFILE		= libft_malloc.map
LINKERMAP = -Wl,--version-script=$(MAPFILE)

SRC			= $(SRC_DIR)/ft_malloc.c\
					$(SRC_DIR)/ft_zone.c\
					$(SRC_DIR)/ft_slot.c

OBJS		= $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEP 		= $(OBJS:%.o=%.d)


all							:	$(NAME)
$(NAME)					: $(OBJ_DIR) $(OBJS) $(LIBFT) $(MAPFILE)
										$(CC) $(CFLAGS) -shared $(OBJS) $(LIBFT) $(LINKERMAP) -o $@
										ln -sf $@ $(SYM_NAME)
$(OBJ_DIR)			:
										mkdir -p $(OBJ_DIR)

-include $(DEP)
$(OBJ_DIR)/%.o	: $(SRC_DIR)/%.c
										$(CC) $(CFLAGS) $(INCLUDE) -MMD -c $< -o $@

$(LIBFT)				:	FORCE
										$(MAKE) -C $(FT_DIR)

FORCE:

clean:
					rm -rf $(OBJ_DIR)
					$(MAKE) -C $(FT_DIR) clean

fclean:	clean
					rm -rf $(NAME) $(SYM_NAME)
					$(MAKE) -C $(FT_DIR) fclean

re: fclean all


.PHONY: all clean fclean re

# LD_PRELOAD=./libft_malloc.so ./some_program