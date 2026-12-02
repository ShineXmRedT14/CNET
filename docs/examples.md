# Examples

Complete, compilable-shaped examples. Error handling is trimmed to keep the
packet logic visible.

---

## 1. Linux: Ethernet + IPv4 + TCP (Layer 2)

Sends one TCP SYN as a full Ethernet frame. Requires root / `CAP_NET_RAW`.

```c
#include <cnet.h>

int main(void)
{
    struct cnet_route route;
    CNET_MEMSET(&route, sizeof(route));
    if (CNET_CONFIGURE(&route, CNET_LAYER_ETHER) != CNET_SCFL)
        return 1;

    int fd = CNET_SOCK(&route, CNET_LAYER_ETHER, 0);
    if (fd < 0)
        return 1;

    struct cnet_buffer buf;
    CNET_MEMSET(&buf, sizeof(buf));

    int offset = 0;
    uint8_t *pkt = CNET_PACKET_UPTR(&buf, 0);

    struct cnet_ether *eth = CNET_EXTRA_LAYER(struct cnet_ether, pkt, &offset);
    struct cnet_ip    *ip  = CNET_EXTRA_LAYER(struct cnet_ip,    pkt, &offset);
    struct cnet_tcp   *tcp = CNET_EXTRA_LAYER(struct cnet_tcp,   pkt, &offset);

    /* --- Ethernet --- */
    struct cnet_ether_bytes dst_mac, src_mac;
    CNET_MAC_BYTES(&dst_mac, "02:11:22:33:44:55");
    CNET_MAC_BYTES(&src_mac, "02:00:00:00:00:01");
    CNET_SET_DMAC(eth, &dst_mac);
    CNET_SET_SMAC(eth, &src_mac);
    eth->next = CNET_BIG16(CNET_ETH_IP);

    /* --- IPv4 --- */
    struct cnet_ip_bytes src_ip, dst_ip;
    CNET_IP_BYTES(&src_ip, "192.168.1.10");
    CNET_IP_BYTES(&dst_ip, "192.168.1.1");

    ip->version = CNET_IP_VERSION;
    ip->ihl     = IP_IHL_DECODE(sizeof(*ip));
    ip->type    = CNET_IP_TYPE;
    ip->len     = CNET_BIG16(sizeof(*ip) + sizeof(*tcp));
    ip->id      = CNET_BIG16(0x4242);
    ip->frag    = CNET_BIG16(0);
    ip->ttl     = CNET_IP_TTL;
    ip->proto   = CNET_IP_TCP;
    ip->src.CNET_IP_MACROS_SRC32 = src_ip.bytes.b32its;
    ip->dst.CNET_IP_MACROS_DST32 = dst_ip.bytes.b32its;
    ip->sum     = CNET_L3_CSUM(ip, sizeof(*ip));

    /* --- TCP --- */
    tcp->src   = CNET_BIG16(40000);
    tcp->dst   = CNET_BIG16(CNET_PORT_HTTP);
    tcp->seq   = CNET_BIG32(0x1000);
    tcp->aseq  = CNET_BIG32(0);
    tcp->doff  = CNET_TCP_DOFF;
    tcp->flags = CNET_TCP_SYN;
    tcp->win   = CNET_BIG16(CNET_TCP_WIN);
    tcp->uptr  = 0;
    tcp->sum   = CNET_L4_CSUM(CNET_ETH_IP, ip, tcp, sizeof(*tcp));

    CNET_SIZE_SET(&buf, 0, offset);

    struct sockaddr_ll addr;
    CNET_MEMSET(&addr, sizeof(addr));
    addr.sll_family   = AF_PACKET;
    addr.sll_ifindex  = if_nametoindex(route.active);
    addr.sll_halen    = 6;
    memcpy(addr.sll_addr, eth->dst, 6);

    sendto(fd, pkt, offset, 0, (struct sockaddr *)&addr, sizeof(addr));
    close(fd);
    return 0;
}
```

---

## 2. Linux: raw IPv4 + UDP with a payload (Layer 3)

```c
#include <cnet.h>

int main(void)
{
    struct cnet_route route;
    CNET_MEMSET(&route, sizeof(route));
    CNET_CONFIGURE(&route, CNET_LAYER_ETHER);

    int fd = CNET_SOCK(&route, CNET_LAYER_IP, CNET_IP_UDP);
    if (fd < 0) return 1;

    struct cnet_buffer buf;
    CNET_MEMSET(&buf, sizeof(buf));

    int offset = 0;
    uint8_t *pkt = CNET_PACKET_UPTR(&buf, 0);

    struct cnet_ip  *ip  = CNET_EXTRA_LAYER(struct cnet_ip,  pkt, &offset);
    struct cnet_udp *udp = CNET_EXTRA_LAYER(struct cnet_udp, pkt, &offset);

    const char *msg = "hello";
    size_t msg_len = 5;
    uint8_t *payload = CNET_EXTRA_LAYER(uint8_t, pkt, &offset);
    memcpy(payload, msg, msg_len);

    struct cnet_ip_bytes src, dst;
    CNET_IP_BYTES(&src, "192.168.1.10");
    CNET_IP_BYTES(&dst, "192.168.1.1");

    ip->version = CNET_IP_VERSION;
    ip->ihl     = IP_IHL_DECODE(sizeof(*ip));
    ip->len     = CNET_BIG16(sizeof(*ip) + sizeof(*udp) + msg_len);
    ip->ttl     = CNET_IP_TTL;
    ip->proto   = CNET_IP_UDP;
    ip->src.CNET_IP_MACROS_SRC32 = src.bytes.b32its;
    ip->dst.CNET_IP_MACROS_DST32 = dst.bytes.b32its;
    ip->sum     = CNET_L3_CSUM(ip, sizeof(*ip));

    udp->src = CNET_BIG16(5353);
    udp->dst = CNET_BIG16(CNET_PORT_DNS);
    udp->len = CNET_BIG16(sizeof(*udp) + msg_len);
    udp->sum = CNET_L4_CSUM(CNET_ETH_IP, ip, udp, sizeof(*udp) + msg_len);

    CNET_SIZE_SET(&buf, 0, offset);

    struct sockaddr_in dst_addr = CNET_SOCK_ADDR_IN(ip);
    sendto(fd, pkt, offset, 0,
           (struct sockaddr *)&dst_addr, sizeof(dst_addr));

    close(fd);
    return 0;
}
```

---
## 4. Windows: send a frame through Npcap

```c
#include <cnet.h>

int main(void)
{
    struct cnet_route route;
    CNET_MEMSET(&route, sizeof(route));

    if (CNET_CONFIGURE(&route, CNET_LAYER_ETHER) != CNET_SCFL) {
        return 1;
    }

    struct cnet_buffer buf;
    CNET_BUFFER_INIT(&buf);

    int offset = 0;
    uint8_t *pkt = CNET_PACKET_UPTR(&buf, 0);

    struct cnet_ether *eth = CNET_EXTRA_LAYER(struct cnet_ether, pkt, &offset);
    eth->next = CNET_BIG16(CNET_ETH_ARP);
    /* ... fill the ARP request ... */

    CNET_SIZE_SET(&buf, 0, offset);
    CNET_BUFFER_PACKETS(&buf, 1);
    CNET_BURST(&buf, adapter);

    pcap_close(adapter);
    return 0;
}
```

`CNET_BUFFER_INIT()` allocates the `pcap_send_queue`;
`CNET_BUFFER_PACKETS(&buf, n)` queues slots `0 .. n-1`;
`CNET_BURST()` transmits the queue.

---

## 5. ESP32: broadcast a beacon frame

```cpp
#include <Arduino.h>
extern "C" {
  #include <cnet_init.h>
  #include <cnet_frame/beacon.h>
  #include <cnet_frame/definition.h>
}
#include <cnet.hpp>

void setup() {
    CNET_ESP32_MAX_POWER(6);

    struct cnet_buffer buff;
    CNET_MEMSET(&buff, sizeof(buff));

    int offset = 0;
    uint8_t *pkt = CNET_PACKET_UPTR(&buff);

    struct cnet_frame_beacon *bcn =
        CNET_EXTRA_LAYER(struct cnet_frame_beacon, pkt, &offset);

    static const uint8_t bssid[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};

    bcn->cnet_hdr.cnet_type.version = CNET_FRAME_VERSION;
    bcn->cnet_hdr.cnet_type.type    = CNET_FRAME_TYPE_MGT;
    bcn->cnet_hdr.cnet_type.stype   = CNET_FRAME_STYPE_BEACON;
    bcn->cnet_hdr.cnet_type.flags   = 0;
    bcn->cnet_hdr.id = 0;
    memcpy(bcn->cnet_hdr.addr1, (const void *)"\xFF\xFF\xFF\xFF\xFF\xFF", 6);
    memcpy(bcn->cnet_hdr.addr2, bssid, 6);
    memcpy(bcn->cnet_hdr.addr3, bssid, 6);
    bcn->cnet_hdr.seq = 0;

    bcn->tstamp = 0;
    bcn->bint   = CNET_BIG16(100);
    bcn->cinfo  = CNET_BIG16(0x0431);

    CNET_SIZE_SET(&buff, offset);
    CNET_BURST(&buff, 0 /* WIFI_IF_STA */, false);
}

void loop() { delay(1000); setup(); }
```

---

## 6. TCP statistics

```c
/* Linux */
struct cnet_tcp_info info;
if (CNET_GET_TCP_INFO(tcp_fd, &info) == CNET_SCFL) {
    printf("state=%u cwnd=%u rtt=%uus unack=%u lost=%u\n",
           info.state, info.cwnd, info.rtt, info.unack, info.lost);
}
```

```cpp
/* ESP32 */
struct cnet_tcp_info info;
if (CNET_GET_TCP_INFO(sock, &info) == CNET_SCFL) {
    printf("cwnd=%u rtt=%uus unack=%u ca=%u\n",
           info.cwnd, info.rtt, info.unack, info.cnet_state_ca);
}
```

---

## 7. Random addresses

```c
struct cnet_ether_bytes mac;
struct cnet_ip_bytes ip;

CNET_RAND_MAC(&mac);           /* locally administered, unicast */
CNET_RAND_IP(&ip);

struct cnet_ether eth = {0};
CNET_SET_SMAC(&eth, &mac);
```

`CNET_RAND(min, max)` is inclusive and thread-local.
