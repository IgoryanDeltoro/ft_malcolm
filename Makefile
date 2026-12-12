NAME = ft_malcolm
CFLAGS = -Wall -Wextra -Werror
CC = cc -g
RM = rm -rf

OBJ_DIR = obj
OBJ_B_DIR = obj_bonus
LIBFT_DIR = libft
LIBFT = $(LIBFT_DIR)/libft.a
INCLUDES = -I$(LIBFT_DIR)
LDFLAGS = -L$(LIBFT_DIR) -lft

SRC =  	main.c \
		args.c \
		arp.c \
		net.c \
		message.c \
		signals.c \

OBJS = $(SRC:%.c=$(OBJ_DIR)/%.o)
OBJS_B = $(SRC:%.c=$(OBJ_B_DIR)/%.o)

all: $(NAME)

$(LIBFT):
	$(MAKE) -C $(LIBFT_DIR)

$(NAME): $(LIBFT) $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) $(LDFLAGS) -o $(NAME) 

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $<  -o $@

bonus: $(LIBFT) $(OBJS_B)
	$(CC) $(CFLAGS) $(OBJS_B) $(LDFLAGS) -o $(NAME)

$(OBJ_B_DIR)/%.o: %.c
	@mkdir -p $(OBJ_B_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -DBONUS -c $<  -o $@

clean:
	$(RM) $(OBJ_DIR) $(OBJ_B_DIR)
	$(MAKE) -C $(LIBFT_DIR) clean

fclean: clean
	$(RM) $(NAME)
	$(MAKE) -C $(LIBFT_DIR) fclean

re: fclean all

.PHONY: all bonus clean fclean re

