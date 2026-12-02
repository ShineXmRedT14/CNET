#include <cnet.h>

// Currently unworked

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
    struct cnet_udp *udp = CNET_EXTRA_LAYER(struct cnet_udp, pkt, &offset);
    struct cnet_udp_payload *payload = CNET_EXTRA_LAYER(struct cnet_udp_payload, pkt, &offset);

    union cnet_packet_fast_config fcnf;

    CNET_MEMSET(&fcnf, sizeof(fcnf));
    // Ethernet
    fcnf.eth.next = (int)CNET_ETH_IP;
    CNET_HELPER_SET_ETH_SRC(&fcnf, MACC);
    CNET_HELPER_SET_ETH_DST(&fcnf, MACC);

    if (CNET_PACKET_ETHER_FAST_SET(&fcnf, eth) != CNET_SCFL) {
        return 1;
    }

    CNET_MEMSET(&fcnf, sizeof(fcnf));
    // IPv4
    fcnf.ip.type = (int)CNET_IP_TYPE;
    fcnf.ip.ttl = (int)CNET_IP_TTL;
    fcnf.ip.frag = 0;
    fcnf.ip.id = 1234;
    fcnf.ip.proto = (int)CNET_IP_UDP;

    CNET_HELPER_SET_IP_SRC(&fcnf, IPC);
    CNET_HELPER_SET_IP_DST(&fcnf, IPC);

    if (CNET_PACKET_IP_FAST_SET(&fcnf, ip, CNET_IP_NOPTIONS) != CNET_SCFL) {
        return 1;
    }

    CNET_MEMSET(&fcnf, sizeof(fcnf));
    // UDP
    /*
    struct cnet_expand_info
{
    uint8_t *buffer;
    size_t buffer_size;

    void *main;
    size_t main_count;

    void *options[64];
    size_t options_size[64];
    size_t count;
};*/
    size_t payload_len = CNET_UDP_FORMAT_PAYLOAD(payload, "Hello, CNET", &offset);
    struct cnet_expand_info exp;
    CNET_MEMSET(&exp, sizeof(exp));

    size_t buffer_len = sizeof(*udp) + payload_len;
    uint8_t expand_buffer[buffer_len];
    CNET_MEMSET(&expand_buffer, buffer_len);

    exp.buffer = expand_buffer;
    exp.buffer_size = buffer_len;

    exp.main = (void *)udp;
    exp.main_count = sizeof(*udp);

    exp.options[0] = (void *)payload;
    exp.options_size[0] = payload_len;
    exp.count = 1;

    CNET_EXPAND(&exp);
    udp->src = CNET_BIG16(SPORT);
    udp->dst = CNET_BIG16(DPORT);
    udp->len = CNET_BIG16(buffer_len);
    udp->sum = CNET_L4_CSUM(CNET_ETH_IP, (void *)ip, (void *)expand_buffer, buffer_len);


    CNET_SIZE_SET(&buff, 0, offset);

    for (int i = 1; i < APY; i++) {
        CNET_BUFFER_CLONE(&buff, i, 0);
    }

    struct sockaddr_ll addr = CNET_SOCK_ADDR_LL(&route, fd);
    CNET_BUFFER_INIT_ALL(&buff, APY, &addr, CNET_LAYER_ETHER);
    CNET_BURST(&buff, fd, APY);

    return 0;
}