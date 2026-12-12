#include "ft_malcolm.h"

static void	print_mac(const char *label, const uint8_t mac[6]) {
	printf("%s%02x:%02x:%02x:%02x:%02x:%02x\n", label,
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static void	print_ip(const char *label, const uint8_t ip[4]) {
	char	buf[INET_ADDRSTRLEN];

	if (inet_ntop(AF_INET, ip, buf, INET_ADDRSTRLEN))
		printf("%s%s\n", label, buf);
	else
		printf("%s<invalid>\n", label);
}

void debug_print_arp_frame(const struct arp_frame *frame, int isVarbose) {
	if (isVarbose) {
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
}

void print_request_info(struct arp_packet *pkt) {
	printf("An ARP request has been broadcast.\n");
    print_mac("\tmac address of request: ", pkt->sha);
	print_ip("\tIP address of request: ", pkt->spa);
}

void error_message(int err, char *errMsg, char *errReason) {
    printf("ft_malcolm: ");
    if (errMsg || errReason) {
        if (errMsg)  printf("%s", errMsg);
        errReason ? printf("(%s)\n", errReason) : printf("\n");
    }
    else
        if (err > 0 ) printf("%s\n", strerror(errno));
}
