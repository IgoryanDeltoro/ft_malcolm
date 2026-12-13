#include "ft_malcolm.h"

static void	free_memory(char **arr, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		free(arr[i]);
		i++;
	}
	free(arr);
}

static int mac_validation(uint8_t *mac_addr, char *mac_str) {
    const size_t mac_len = 17;
    int colons = 0;
    char **hex_pairs = NULL;

    //check MAC's lenght
    if (ft_strlen(mac_str) != mac_len) return -1;

    // check colons
    for (size_t i = 0; i < mac_len; i++) {
        if (mac_str[i] == ':') colons++;     
    }
    if (colons != 5) return -1;

    // split MAC by colons
    hex_pairs = ft_split(mac_str, ':');
    if (!hex_pairs) return -1;

    // validate hex parts and convert into uint8_t
    for (int k = 0; k < 6; k++) {
        if (ft_strlen(hex_pairs[k]) != 2) {
            free_memory(hex_pairs, 6);
            return -1;
        }

        int par = ft_atoi_base(hex_pairs[k], 16);
        if (par == -1) {
            free_memory(hex_pairs, 6);
            return -1;
        }
        mac_addr[k] = (uint8_t)par;
    }
    free_memory(hex_pairs, 6);
    return 0;
}

static int parse_ip4(char *str, uint8_t out_ip[4], int allow_alternate) {
    struct in_addr  addr;
    struct addrinfo hints;
    struct addrinfo *res;
    in_addr_t       ip;

    if (!str || !out_ip) return -1;

    if (inet_pton(AF_INET, str, &addr) == 1) {
        printf("inet_pton\n");
        ft_memcpy(out_ip, &addr.s_addr, 4);
        return 0;
    }
    
    if (!allow_alternate) return -1;

    ip = inet_addr(str);
    if (ip != INADDR_NONE) {
        printf("inet_addr\n");

        ft_memcpy(out_ip, &ip, 4);
        return 0;
    }

    res = NULL;
    ft_memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_RAW;

    if (getaddrinfo(str, NULL, &hints, &res) == 0) {
        printf("getaddrinfo\n");
        struct sockaddr_in  *ipv4 = (struct sockaddr_in  *)res->ai_addr; 
        ft_memcpy(out_ip, &ipv4->sin_addr.s_addr, 4);
        freeaddrinfo(res);
        return 0;
    }

    return -1;
}

int parse_arguments(t_ctx *data, char **args) {
    if (!data) return -1;

    //parce and validate either IPv4 or alternate IPv4 
    if (parse_ip4(args[1], data->src_ip, data->isBonus) == -1) {
        error_message(errno, "unknown host or invalid IP address: ", args[1]);
        return -1;
    }
    if (parse_ip4(args[3], data->tgt_ip, data->isBonus) == -1) {
        error_message(errno, "unknown host or invalid IP address: ", args[3]);
        return -1;
    }

    //parse and validate MAC
    if (mac_validation(data->src_mac, args[2]) == -1) {
        error_message(errno, "invalid mac address: ", args[2]);
        return -1;
    }
    if (mac_validation(data->tgt_mac, args[4]) == -1){
        error_message(errno, "invalid mac address: ", args[4]);
        return -1;
    }
    return 0;
} 