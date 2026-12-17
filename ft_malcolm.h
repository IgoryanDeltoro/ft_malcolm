#ifndef FT_MALCOLM_H
# define FT_MALCOLM_H
# define ETH_ALEN 6
# include "./libft/libft.h"
# include <linux/if_packet.h>
# include <ifaddrs.h>
# include <netinet/if_ether.h>
# include <net/if.h>
# include <arpa/inet.h>
# include <errno.h>
# include <sys/socket.h>
# include <sys/types.h>
# include <signal.h>
# include <netdb.h>

# define _POSIX_C_SOURCE 200809L

struct eth_header
{
	uint8_t		dst_mac[6];
	uint8_t		src_mac[6];
	uint16_t	ethertype;
} __attribute__((packed));

struct arp_packet
{
	uint16_t	htype;
	uint16_t	ptype;
	uint8_t		hlen;
	uint8_t		plen;
	uint16_t	oper;
	uint8_t		sha[6];
	uint8_t		spa[4];
	uint8_t		tha[6];
	uint8_t		tpa[4];
} __attribute__((packed));

struct arp_frame
{
	struct eth_header	eth;
	struct arp_packet	arp;
} __attribute__((packed));

typedef struct s_ctx
{
	int				sockfd;
	unsigned int	ifindex;
	char			ifname[IFNAMSIZ];
	uint8_t			src_mac[6];
	uint8_t			src_ip[4];
	uint8_t			tgt_mac[6];
	uint8_t			tgt_ip[4];
	int				isVarbose;
	int				isBonus;
}	t_ctx;

extern volatile sig_atomic_t	g_stop;

int		parse_arguments(t_ctx *data, char **args);
int		get_interface(t_ctx *data);
int		wait_for_arp_request(int sock_fd, t_ctx *data);
int		create_arp_socket(void);
int		send_arp_reply(int sock_fd, t_ctx *data);
int		setup_signal(void);
void	error_message(int err, char *errMsg, char *errReason);
void	print_request_info(struct arp_packet *pkt);
void	debug_print_arp_frame(const struct arp_frame *frame, int isVarbose);

#endif
