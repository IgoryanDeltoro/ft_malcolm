#include "ft_malcolm.h"

volatile sig_atomic_t	g_stop = 0;

static void	handle_signal(int sig)
{
	(void)sig;
	g_stop = 1;
}

int	setup_signal(void)
{
	struct sigaction	sa;

	ft_bzero(&sa, sizeof(struct sigaction));
	sa.sa_handler = handle_signal;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	if (sigaction(SIGINT, &sa, NULL) == -1)
		return (1);
	return (0);
}
