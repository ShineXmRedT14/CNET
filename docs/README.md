# CNET documentation

CNET is a header-first C library for building and transmitting raw network
packets. It provides wire-format `struct` definitions, byte-order and checksum
helpers, a small packet-builder layer, and per-platform send backends for
Linux, Windows (Npcap) and ESP32.

```text
CNET/
├── headers/            public headers (all protocols + platform API)
│   ├── cnet_frame/     802.11 frame definitions
│   └── cnet_private/   internal inline helpers
├── src/
│   ├── cnet.c          portable core + Linux/Windows backends
│   └── cnet.cpp        ESP32 backend (lwIP / esp_wifi)
├── installers/
│   ├── cnet_linux.sh   Linux installer
│   ├── cnet_win.bat    Windows installer
│   └── cnet_esp32.md   ESP32 packaging notes
├── extension/          Arduino library packaging
├── docs/               this documentation
├── README.md
├── INSTALL.md
├── VERSION.md
└── LICENSE
```

## Documentation map

| Page | Contents |
|---|---|
| [getting-started.md](getting-started.md) | Requirements, installation, first working program |
| [platforms.md](platforms.md) | Linux, Windows and ESP32 backends in detail |
| [api.md](api.md) | Public functions and helper macros |
| [structures.md](structures.md) | Packet structures and enums |
| [defines.md](defines.md) | Public `#define`s, grouped by header |
| [protocols.md](protocols.md) | Wire layouts and usage of each protocol header |
| [examples.md](examples.md) | Complete worked examples |

## Design in one minute

CNET does three things:

1. **Describe packets.** Each protocol header is a `__attribute__((packed))`
   struct whose fields sit exactly where the protocol expects them on the
   wire (`cnet_ip`, `cnet_tcp`, `cnet_udp`, `cnet_icmp`, `cnet_sctp`, …).
2. **Fill them correctly.** Helpers convert byte order, compute checksums,
   parse address strings, build stacked layers in one buffer, and set whole
   headers through typed helpers.
3. **Send them.** A thin backend per platform opens the socket or handle and
   transmits one packet or a batch (`CNET_SOCK`, `CNET_BURST`,
   `CNET_BUFFER_*`).

The same protocol structs are available on every platform. Only the socket and
transmit section of the API differs.

## Conventions used in this documentation

- **Layer 2** means a full link-layer frame (`AF_PACKET` on Linux, Npcap on
  Windows, raw 802.11 on ESP32).
- **Layer 3** means an IP packet without an Ethernet header
  (`AF_INET` + `IP_HDRINCL` on Linux).
- All multi-byte fields are stored in **network byte order** on the wire.
  Use `CNET_BIG16()` / `CNET_BIG32()` / `CNET_BIG64()` when assigning them
  manually.
- Bitfields whose order depends on endianness are handled in the headers.
  Access them through the `CNET_*_MACROS_*` aliases where provided.
- Code samples assume `headers/` is on the include path and that
  `src/cnet.c` (plus `src/cnet.cpp` on ESP32) is compiled into the program.
- CNET uses GNU C extensions (statement expressions, `_Generic`), so build
  with GCC or Clang in GNU mode (`-std=gnu*`), which is the default for the
  supported toolchains.

## License

MIT, see [LICENSE](../LICENSE).
