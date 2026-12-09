#include "ft_malcolm.h"
//build/parse frames

#include <arpa/inet.h>
#include <stdio.h>

static void	print_mac(const char *label, const uint8_t mac[6])
{
	printf("%s%02x:%02x:%02x:%02x:%02x:%02x\n", label,
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static void	print_ip(const char *label, const uint8_t ip[4])
{
	char	buf[INET_ADDRSTRLEN];

	if (inet_ntop(AF_INET, ip, buf, INET_ADDRSTRLEN))
		printf("%s%s\n", label, buf);
	else
		printf("%s<invalid>\n", label);
}

void	debug_print_arp_frame(const struct arp_frame *frame)
{
	printf("=== ETHERNET HEADER (14 bytes) ===\n");
	print_mac("  Dst MAC   : ", frame->eth.dst_mac);
	print_mac("  Src MAC   : ", frame->eth.src_mac);
	printf("  EtherType : 0x%04x\n", ntohs(frame->eth.ethertype));
	printf("=== ARP PAYLOAD (28 bytes) =======\n");
	printf("  HTYPE     : %u\n", ntohs(frame->arp.htype));
	printf("  PTYPE     : 0x%04x\n", ntohs(frame->arp.ptype));
	printf("  HLEN      : %u\n", frame->arp.hlen);
	printf("  PLEN      : %u\n", frame->arp.plen);
	printf("  OPER      : %u (%s)\n", ntohs(frame->arp.oper),
		ntohs(frame->arp.oper) == 1 ? "REQUEST" : "REPLY");
	print_mac("  SHA (Src) : ", frame->arp.sha);
	print_ip("  SPA (Src) : ", frame->arp.spa);
	print_mac("  THA (Dst) : ", frame->arp.tha);
	print_ip("  TPA (Dst) : ", frame->arp.tpa);
	printf("==================================\n");
}


static void	print_request_info(struct arp_packet *pkt)
{
	char	ip_str[INET_ADDRSTRLEN];

	inet_ntop(AF_INET, pkt->spa, ip_str, INET_ADDRSTRLEN);
	printf("An ARP request has been broadcast.\n");
	printf("\tmac address of request: %02x:%02x:%02x:%02x:%02x:%02x\n",
		pkt->sha[0], pkt->sha[1], pkt->sha[2],
		pkt->sha[3], pkt->sha[4], pkt->sha[5]);
	printf("\tIP address of request: %s\n", ip_str);
}

static int is_matching_request(struct arp_packet *frame, t_ctx *data) {
    if (ntohs(frame->oper) != 1)
        return 0;
    if (ft_memcmp(frame->spa, data->tgt_ip, 4) != 0)
        return 0;
    if (ft_memcmp(frame->sha, data->tgt_mac, 6) != 0)
        return 0;
    if (ft_memcmp(frame->tpa, data->src_ip, 4) != 0)
        return 0;
    return 1;
}


int wait_for_arp_request(int sock_fd, t_ctx *data) {
    uint8_t             buf[ETH_FRAME_LEN];
    ssize_t	            bytes;
    struct arp_packet   *frame;

    while (!g_stop) {
        bytes = recvfrom(sock_fd, buf, ETH_FRAME_LEN, 0, NULL, NULL);
        if (bytes == -1) {
            if (errno == EINTR) {
                break;
            }
            
		    printf("ft_malcolm: recvfrom: %s\n", strerror(errno));
		    return (-1);
	    }

        if((size_t)bytes < (sizeof(struct eth_header) + sizeof(struct arp_packet))) 
            continue;

        frame = (struct arp_packet*)(buf + sizeof(struct eth_header));

        if (is_matching_request(frame, data)) {
            print_request_info(frame);
            break;
        }
    }
    return 0;
}

static void build_arp_reply(struct arp_frame *reply, t_ctx *data) {
    ft_bzero(reply, sizeof(struct arp_frame));
    
    //filling 14-bytes Enthernet Header
    ft_memcpy(reply->eth.dst_mac, data->tgt_mac, 6);
    ft_memcpy(reply->eth.src_mac, data->src_mac, 6);
    reply->eth.ethertype = htons(0x0806);
    
    //filling 28-bytes ARP payload
    reply->arp.htype = htons(1);
    reply->arp.ptype = htons(0x0800);
    reply->arp.hlen = 6;
    reply->arp.plen = 4;
    reply->arp.oper = htons(2);
    ft_memcpy(reply->arp.sha, data->src_mac, 6);
    ft_memcpy(reply->arp.spa, data->src_ip, 4);
    ft_memcpy(reply->arp.tha, data->tgt_mac, 6);
    ft_memcpy(reply->arp.tpa, data->tgt_ip, 4);
}

int send_arp_reply(int sock_fd, t_ctx *data) {
    struct arp_frame    reply;
    struct sockaddr_ll  sll;
    (void)sock_fd;

    build_arp_reply(&reply, data);
    ft_bzero(&sll, sizeof(struct sockaddr_ll));
    sll.sll_family = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_IP);
    sll.sll_ifindex = data->ifindex;
    sll.sll_pkttype = PACKET_MULTICAST;
    sll.sll_halen = 6;
    ft_memcpy(sll.sll_addr, data->tgt_mac, 6);

    // send enthernet frame
    if (sendto(sock_fd, &reply, sizeof(struct arp_frame), 0, 
            (struct sockaddr *)&sll, sizeof(struct sockaddr_ll)) == -1)
    {
        printf("ft_malcolm: sendto: %s\n", strerror(errno));
		return (-1);
    }

    // debug_print_arp_frame(&reply);
    return 0;
}