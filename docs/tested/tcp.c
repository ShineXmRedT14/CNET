#include <cnet.h>

#define IPC "127.0.0.1"
#define MACC "00:00:00:00:00:00"
#define SPORT 12345
#define DPORT 54321

int main() {
    struct cnet_route route;
    CNET_MEMSET(&route, sizeof(route));
    if (CNET_CONFIGURE(&route, CNET_LAYER_ETHER) != CNET_SCFL) {
        return 1;
    }

    route.active[0] = 'l';
    route.active[1] = 'o';
    route.active[2] = '\0';
    
    int fd = CNET_SOCK(&route, CNET_LAYER_ETHER, 0x00);
    if (fd < 0 ) {
        return 1;
    }

    struct cnet_buffer buff;
    CNET_MEMSET(&buff, sizeof(buff));

    int offset = 0;
    uint8_t *pkt = CNET_PACKET_UPTR(&buff, 0);

    struct cnet_ether *eth = CNET_EXTRA_LAYER(struct cnet_ether, pkt, &offset);
    struct cnet_ip *ip = CNET_EXTRA_LAYER(struct cnet_ip, pkt, &offset);
    struct cnet_tcp *tcp = CNET_EXTRA_LAYER(struct cnet_tcp, pkt, &offset);
    CNET_MEMSET(eth, sizeof(*eth));
    CNET_MEMSET(ip, sizeof(*ip));
    CNET_MEMSET(tcp, sizeof(*tcp));

    CNET_PACKET_TNETW_REGISTER(eth, next, CNET_ETH_IP);

    /*
    OR

    eth->next = CNET_ETH_IP;
    CNET_PACKET_TNETW_REGISTER(eth, next, NULL);
    */
    
    struct cnet_ether_bytes smac, dmac;
    CNET_MAC_BYTES(&smac, MACC);
    CNET_MAC_BYTES(&dmac, MACC);
    CNET_SET_SMAC(eth, &smac);
    CNET_SET_DMAC(eth, &dmac);

    ip->ihl = 5;
    ip->version = CNET_IP_VERSION;
    CNET_PACKET_TNETW_REGISTER(ip, type, CNET_IP_TYPE);
    CNET_PACKET_TNETW_REGISTER(ip, len, sizeof(struct cnet_ip)+sizeof(struct cnet_tcp));
    CNET_PACKET_TNETW_REGISTER(ip, id, 12345);
    CNET_PACKET_TNETW_REGISTER(ip, frag, 0);
    CNET_PACKET_TNETW_REGISTER(ip, ttl, CNET_IP_TTL); // 64
    CNET_PACKET_TNETW_REGISTER(ip, proto, CNET_IP_TCP);

    struct cnet_ip_bytes sip, dip;
    CNET_IP_BYTES(&sip, IPC);
    CNET_IP_BYTES(&dip, IPC);

    ip->CNET_IP_MACROS_SRC32 = sip.bytes.b32its;
	ip->CNET_IP_MACROS_DST32 = dip.bytes.b32its;
    ip->sum = CNET_L3_CSUM(ip, sizeof(*ip));

    CNET_PACKET_TNETW_REGISTER(tcp, src, SPORT);
    CNET_PACKET_TNETW_REGISTER(tcp, dst, DPORT);
    CNET_PACKET_TNETW_REGISTER(tcp, seq, 1);
    CNET_PACKET_TNETW_REGISTER(tcp, aseq, 0);
    tcp->doff = CNET_TCP_DOFF;
    tcp->res = CNET_TCP_RES;
    tcp->flags = CNET_TCP_SYN;
    CNET_PACKET_TNETW_REGISTER(tcp, win, CNET_TCP_WIN);
    CNET_PACKET_TNETW_REGISTER(tcp, uptr, 0);

	tcp->sum = CNET_L4_CSUM(CNET_ETH_IP, ip, tcp, sizeof(*tcp));

    if (CNET_PACKET_MALFORMED_VERIFY(ip->len, sizeof(struct cnet_tcp)) != CNET_SCFL) {
        fprintf(stderr, "MALFORMED/PACKET.\n");
        return 1;
    }

    CNET_SIZE_SET(&buff, 0, offset);

    for (int i = 1; i < APY; i++) {
        CNET_BUFFER_CLONE(&buff, i, 0);
    }

    struct sockaddr_ll addr = CNET_SOCK_ADDR_LL(&route, fd);
    CNET_BUFFER_INIT_ALL(&buff, APY, &addr, CNET_LAYER_ETHER);
    CNET_BURST(&buff, fd, APY);

    return 0;
}