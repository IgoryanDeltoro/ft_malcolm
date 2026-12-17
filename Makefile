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

TEST_SRCS = args.c message.c signals.c
TFLAGS = -Wall -Wextra -Werror -fsanitize=address,undefined

test: $(LIBFT)
	$(CC) $(TFLAGS) $(INCLUDES) tests/test_mandatory.c $(TEST_SRCS) \
		$(LDFLAGS) -o tests/test_mandatory
	./tests/test_mandatory

test_bonus: $(LIBFT)
	$(CC) $(TFLAGS) $(INCLUDES) tests/test_bonus.c $(TEST_SRCS) \
		$(LDFLAGS) -o tests/test_bonus
	./tests/test_bonus

clean:
	$(RM) $(OBJ_DIR) $(OBJ_B_DIR)
	$(MAKE) -C $(LIBFT_DIR) clean

fclean: clean
	$(RM) $(NAME)
	$(RM) tests/test_mandatory tests/test_bonus
	$(MAKE) -C $(LIBFT_DIR) fclean

re: fclean all

.PHONY: all bonus clean fclean re test test_bonus

