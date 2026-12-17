#include "../ft_malcolm.h"

static int	g_tests = 0;
static int	g_failed = 0;

static void	check(int cond, const char *desc)
{
	g_tests++;
	if (cond)
		printf("[OK]  %s\n", desc);
	else
	{
		printf("[KO]  %s\n", desc);
		g_failed++;
	}
}

static void	test_non_std_disallowed(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Non-standard IP rejected in mandatory mode ---\n");
	args[0] = "ft_malcolm";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[3] = "10.0.0.2";
	args[4] = "11:22:33:44:55:66";
	ft_bzero(&data, sizeof(t_ctx));
	args[1] = "167772161";
	check(parse_arguments(&data, args) == -1,
		"decimal IP rejected when isBonus=0");
	ft_bzero(&data, sizeof(t_ctx));
	args[1] = "0x0a000001";
	check(parse_arguments(&data, args) == -1,
		"hex IP rejected when isBonus=0");
	ft_bzero(&data, sizeof(t_ctx));
	args[1] = "localhost";
	check(parse_arguments(&data, args) == -1,
		"hostname rejected when isBonus=0");
}

static void	test_decimal_ip(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Decimal IP notation (bonus mode) ---\n");
	ft_bzero(&data, sizeof(t_ctx));
	data.isBonus = 1;
	args[0] = "ft_malcolm";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[4] = "11:22:33:44:55:66";
	args[1] = "167772161";
	args[3] = "10.0.0.2";
	check(parse_arguments(&data, args) == 0,
		"decimal 167772161 accepted as 10.0.0.1");
	check(data.src_ip[0] == 10 && data.src_ip[1] == 0
		&& data.src_ip[2] == 0 && data.src_ip[3] == 1,
		"decimal IP parsed to 10.0.0.1");
}

static void	test_hex_ip(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Hex IP notation (bonus mode) ---\n");
	ft_bzero(&data, sizeof(t_ctx));
	data.isBonus = 1;
	args[0] = "ft_malcolm";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[4] = "11:22:33:44:55:66";
	args[1] = "0xc0a80101";
	args[3] = "10.0.0.2";
	check(parse_arguments(&data, args) == 0,
		"hex 0xc0a80101 accepted as 192.168.1.1");
	check(data.src_ip[0] == 192 && data.src_ip[1] == 168
		&& data.src_ip[2] == 1 && data.src_ip[3] == 1,
		"hex IP parsed to 192.168.1.1");
}

static void	test_localhost(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Hostname resolution (bonus mode) ---\n");
	ft_bzero(&data, sizeof(t_ctx));
	data.isBonus = 1;
	args[0] = "ft_malcolm";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[4] = "11:22:33:44:55:66";
	args[1] = "localhost";
	args[3] = "10.0.0.2";
	check(parse_arguments(&data, args) == 0,
		"hostname 'localhost' resolved");
	check(data.src_ip[0] == 127 && data.src_ip[3] == 1,
		"localhost resolved to 127.x.x.1");
}

static void	test_std_still_works(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Standard IPv4 still works in bonus mode ---\n");
	ft_bzero(&data, sizeof(t_ctx));
	data.isBonus = 1;
	args[0] = "ft_malcolm";
	args[1] = "10.0.0.1";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[3] = "192.168.0.1";
	args[4] = "11:22:33:44:55:66";
	check(parse_arguments(&data, args) == 0,
		"dotted IPv4 works with isBonus=1");
	check(data.src_ip[0] == 10 && data.src_ip[3] == 1,
		"standard src_ip parsed in bonus mode");
	check(data.tgt_ip[0] == 192 && data.tgt_ip[3] == 1,
		"standard tgt_ip parsed in bonus mode");
}

int	main(void)
{
	printf("=== ft_malcolm bonus tests ===\n");
	test_non_std_disallowed();
	test_decimal_ip();
	test_hex_ip();
	test_localhost();
	test_std_still_works();
	printf("\n=== Results: %d/%d passed ===\n",
		g_tests - g_failed, g_tests);
	return (g_failed > 0 ? 1 : 0);
}
