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

static void	test_valid_args(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Valid arguments ---\n");
	ft_bzero(&data, sizeof(t_ctx));
	args[0] = "ft_malcolm";
	args[1] = "10.0.0.1";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[3] = "192.168.1.1";
	args[4] = "11:22:33:44:55:66";
	check(parse_arguments(&data, args) == 0, "valid IPv4 and valid MAC");
	check(data.src_ip[0] == 10 && data.src_ip[3] == 1,
		"src_ip parsed (10.0.0.1)");
	check(data.tgt_ip[0] == 192 && data.tgt_ip[3] == 1,
		"tgt_ip parsed (192.168.1.1)");
	check(data.src_mac[0] == 0xaa && data.src_mac[5] == 0xff,
		"src_mac first and last byte parsed");
	check(data.tgt_mac[0] == 0x11 && data.tgt_mac[5] == 0x66,
		"tgt_mac first and last byte parsed");
}

static void	test_valid_edge_mac(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Edge-case valid MACs ---\n");
	ft_bzero(&data, sizeof(t_ctx));
	args[0] = "ft_malcolm";
	args[1] = "10.0.0.1";
	args[3] = "10.0.0.2";
	args[2] = "00:00:00:00:00:00";
	args[4] = "ff:ff:ff:ff:ff:ff";
	check(parse_arguments(&data, args) == 0, "all-zeros and broadcast MACs");
	check(data.src_mac[0] == 0x00 && data.src_mac[5] == 0x00,
		"all-zero MAC parsed");
	check(data.tgt_mac[0] == 0xff && data.tgt_mac[5] == 0xff,
		"broadcast MAC parsed");
}

static void	test_invalid_ip(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Invalid IP addresses ---\n");
	args[0] = "ft_malcolm";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[3] = "10.0.0.2";
	args[4] = "11:22:33:44:55:66";
	ft_bzero(&data, sizeof(t_ctx));
	args[1] = "999.0.0.1";
	check(parse_arguments(&data, args) == -1, "out-of-range src IP");
	ft_bzero(&data, sizeof(t_ctx));
	args[1] = "not_an_ip";
	check(parse_arguments(&data, args) == -1, "non-IP string as src IP");
	args[1] = "10.0.0.1";
	ft_bzero(&data, sizeof(t_ctx));
	args[3] = "256.0.0.1";
	check(parse_arguments(&data, args) == -1, "out-of-range tgt IP");
	ft_bzero(&data, sizeof(t_ctx));
	args[3] = "10.0.0";
	check(parse_arguments(&data, args) == -1, "incomplete IP as tgt");
}

static void	test_invalid_mac_len(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Invalid MAC length ---\n");
	args[0] = "ft_malcolm";
	args[1] = "10.0.0.1";
	args[3] = "10.0.0.2";
	args[4] = "11:22:33:44:55:66";
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aa:bb:cc:dd:ee";
	check(parse_arguments(&data, args) == -1, "MAC too short (5 octets)");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aa:bb:cc:dd:ee:ff:11";
	check(parse_arguments(&data, args) == -1, "MAC too long (7 octets)");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aa:bb:cc:dd:ee:f";
	check(parse_arguments(&data, args) == -1, "last octet only 1 digit");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aa:bb:cc:dd:ee:fff";
	check(parse_arguments(&data, args) == -1, "last octet 3 digits");
}

static void	test_invalid_mac_chars(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Invalid MAC characters ---\n");
	args[0] = "ft_malcolm";
	args[1] = "10.0.0.1";
	args[3] = "10.0.0.2";
	args[4] = "11:22:33:44:55:66";
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "gg:bb:cc:dd:ee:ff";
	check(parse_arguments(&data, args) == -1, "non-hex char in MAC (gg)");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aa:bb:cc:dd:ee:zz";
	check(parse_arguments(&data, args) == -1, "non-hex char in MAC (zz)");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aa-bb-cc-dd-ee-ff";
	check(parse_arguments(&data, args) == -1, "wrong separator (-)");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aabbccddeeff";
	check(parse_arguments(&data, args) == -1, "MAC without separators");
}

static void	test_null_input(void)
{
	printf("\n--- Null ctx/args pointer ---\n");
	check(parse_arguments(NULL, NULL) == -1, "NULL ctx returns -1");
	check(parse_arguments(NULL, (char **)1) == -1, "NULL ctx, non-NULL args");
}

static void	test_null_args_src(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- NULL individual arguments (src side) ---\n");
	ft_bzero(&data, sizeof(t_ctx));
	check(parse_arguments(&data, NULL) == -1,
		"NULL args pointer returns -1");
	args[0] = "ft_malcolm";
	args[1] = NULL;
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[3] = "10.0.0.2";
	args[4] = "11:22:33:44:55:66";
	ft_bzero(&data, sizeof(t_ctx));
	check(parse_arguments(&data, args) == -1,
		"NULL args[1] (src IP) returns -1");
	args[1] = "10.0.0.1";
	args[2] = NULL;
	ft_bzero(&data, sizeof(t_ctx));
	check(parse_arguments(&data, args) == -1,
		"NULL args[2] (src MAC) returns -1");
}

static void	test_null_args_tgt(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- NULL individual arguments (tgt side) ---\n");
	args[0] = "ft_malcolm";
	args[1] = "10.0.0.1";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[4] = "11:22:33:44:55:66";
	args[3] = NULL;
	ft_bzero(&data, sizeof(t_ctx));
	check(parse_arguments(&data, args) == -1,
		"NULL args[3] (tgt IP) returns -1");
	args[3] = "10.0.0.2";
	args[4] = NULL;
	ft_bzero(&data, sizeof(t_ctx));
	check(parse_arguments(&data, args) == -1,
		"NULL args[4] (tgt MAC) returns -1");
}

static void	test_long_strings(void)
{
	t_ctx	data;
	char	*args[5];
	char	long_str[256];

	printf("\n--- Oversized input strings ---\n");
	ft_memset(long_str, 'a', 255);
	long_str[255] = '\0';
	args[0] = "ft_malcolm";
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[3] = "10.0.0.2";
	args[4] = "11:22:33:44:55:66";
	ft_bzero(&data, sizeof(t_ctx));
	args[1] = long_str;
	check(parse_arguments(&data, args) == -1,
		"255-char string as IP returns -1");
	ft_bzero(&data, sizeof(t_ctx));
	args[1] = "10.0.0.1";
	args[2] = long_str;
	check(parse_arguments(&data, args) == -1,
		"255-char string as MAC returns -1");
}

static void	test_empty_strings(void)
{
	t_ctx	data;
	char	*args[5];

	printf("\n--- Empty and malformed strings ---\n");
	args[0] = "ft_malcolm";
	args[1] = "10.0.0.1";
	args[3] = "10.0.0.2";
	args[4] = "11:22:33:44:55:66";
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "";
	check(parse_arguments(&data, args) == -1,
		"empty string as src MAC returns -1");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = ":::::";
	check(parse_arguments(&data, args) == -1,
		"MAC ':::::' returns -1");
	ft_bzero(&data, sizeof(t_ctx));
	args[2] = "aa:bb:cc:dd:ee:ff";
	args[1] = "";
	check(parse_arguments(&data, args) == -1,
		"empty string as src IP returns -1");
}

int	main(void)
{
	printf("=== ft_malcolm mandatory tests ===\n");
	test_valid_args();
	test_valid_edge_mac();
	test_invalid_ip();
	test_invalid_mac_len();
	test_invalid_mac_chars();
	test_null_input();
	test_null_args_src();
	test_null_args_tgt();
	test_long_strings();
	test_empty_strings();
	printf("\n=== Results: %d/%d passed ===\n",
		g_tests - g_failed, g_tests);
	return (g_failed > 0 ? 1 : 0);
}
