# ft_malcolm

> An introduction to Man-in-the-Middle attacks — **ARP spoofing / cache poisoning** implemented in C with raw `AF_PACKET` sockets.
>
> 42 Vienna · Network Security · *"You're not the boss of me now…"*

`ft_malcolm` waits for a specific **ARP request** on the local link, then answers it with a single **forged ARP reply** that binds an IP you choose to a MAC you choose. The result: the target machine's ARP cache is poisoned, so traffic it meant for one host is sent to another.

---

## Table of contents

1. [How ARP spoofing works (the 2-minute theory)](#1--how-arp-spoofing-works)
2. [Build](#2--build)
3. [Usage](#3--usage)
4. [Example run](#4--example-run)
5. [How the program works internally](#5--how-the-program-works-internally)
6. [Project layout](#6--project-layout)
7. [Testing in an isolated lab](#7--testing-in-an-isolated-lab)
8. [Defending against it (and detecting it)](#8--defending-against-it)
9. [Defense Q&A (peer-evaluation prep)](#9--defense-qa)
10. [Constraints & allowed functions](#10--constraints--allowed-functions)
11. [Legal & ethical notice](#11--legal--ethical-notice)

---

## 1 · How ARP spoofing works

ARP (Address Resolution Protocol, RFC 826) answers one question on a local network: *"I have this IPv4 address — which MAC address do I send the Ethernet frame to?"* It sits at **Layer 2** of the OSI model, below IP.

The protocol has no authentication. A host that receives an ARP **reply** simply writes the IP→MAC mapping into its cache, **even if it never sent a matching request**. That single design fact is the whole vulnerability:

```
Normal:   Target asks "who has 10.12.10.1?"  →  real gateway replies "me, aa:bb:cc:..."
Attack:   Target asks "who has 10.12.10.1?"  →  ft_malcolm replies "me, <spoofed mac>"
```

Once poisoned, the target sends frames destined for that IP to the attacker's MAC instead — the entry point for a Man-in-the-Middle position.

This tool performs the **targeted, request-triggered** form: it stays silent until the target itself broadcasts a request for the source IP, then sends exactly one reply and exits. That is both the subject's requirement and the stealthiest shape of the attack.

---

## 2 · Build

```bash
make            # builds ./ft_malcolm
make clean      # removes object files
make fclean     # removes objects + the binary
make re         # fclean + make
```

Compiled with `-Wall -Wextra -Werror`. Requires a Linux kernel **> 3.14** (grading was designed on Debian 7.0).

---

## 3 · Usage

```bash
sudo ./ft_malcolm <source_ip> <source_mac> <target_ip> <target_mac>
```

**Root is required** — raw `AF_PACKET` sockets need the `CAP_NET_RAW` capability. The program checks this and exits with a clear message otherwise.

| Argument       | Meaning                                                        |
|----------------|---------------------------------------------------------------|
| `source_ip`    | The IPv4 address you want to **impersonate** (e.g. the gateway) |
| `source_mac`   | The MAC the target should associate with `source_ip` (the lie) |
| `target_ip`    | The **victim's** IPv4 address                                  |
| `target_mac`   | The victim's real MAC                                          |

Arguments **must** be given in that exact order. Only a single IPv4 address is handled in the mandatory part.

Press **Ctrl+C** at any time to exit cleanly.

---

## 4 · Example run

```text
foo@debian:~$ sudo ./ft_malcolm 10.12.255.255 ff:bb:ff:ff:ee:ff 10.12.10.22 10:dd:b1:**:**:**
Found available interface: eth0
An ARP request has been broadcast.
mac address of request: 10:dd:**:**:**:**
IP address of request: 10.12.10.22
Now sending an ARP reply to the target address with spoofed source, please wait...
Sent an ARP reply packet, you may now check the arp table on the target.
Exiting program...
```

Error handling examples:

```text
$ sudo ./ft_malcolm 10.11.11.11 aa:bb:cc:dd:ee:ff 10.11.11.1111 aa:bb:cc:dd:ee:ff
ft_malcolm: unknown host or invalid IP address: (10.11.11.1111).

$ sudo ./ft_malcolm 10.11.11.11 aa:bb:cc:dd:ee:ff 10.11.11.11 aaa:bb:cc:dd:ee:ff
ft_malcolm: invalid mac address: (aaa:bb:cc:dd:ee:ff)
```

---

## 5 · How the program works internally

The flow, in order:

1. **Validate arguments** — `argc == 5`; each IP via `inet_pton(AF_INET, …)`; each MAC parsed into 6 bytes by hand (6 hex pairs, 5 colons). Bad input exits before any socket is opened.
2. **Check privileges** — `getuid()`; refuse to run if not root.
3. **Find an interface** — `getifaddrs()` picks an up, non-loopback interface; `if_nametoindex()` turns its name into the index the packet layer needs.
4. **Open the raw socket** — `socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ARP))`, so the kernel delivers only ARP frames.
5. **Listen** — loop on `recvfrom()`, parsing each frame, until one matches **all** of:
   - operation == ARP **request** (`ntohs(oper) == 1`)
   - sender IP == `target_ip` **and** sender MAC == `target_mac`
   - requested IP (TPA) == `source_ip`
6. **Forge & send the reply** — build one 42-byte frame (14-byte Ethernet + 28-byte ARP), convert every 2-byte field with `htons()`, send once with `sendto()` using a `sockaddr_ll` carrying the interface index and the target MAC.
7. **Clean up & exit** — `close()` the socket, exit 0.

### The ARP reply fields

| Field          | Set to                | Why                               |
|----------------|-----------------------|-----------------------------------|
| Eth dest MAC   | `target_mac`          | unicast straight to the victim    |
| Eth src MAC    | `source_mac` (spoof)  | the lie, at Layer 2 too           |
| EtherType      | `0x0806`              | ARP (`htons`)                     |
| oper           | `2` (reply)           | a reply is what hosts cache from  |
| SHA            | `source_mac` (spoof)  | "source_ip is at THIS mac"        |
| SPA            | `source_ip`           | the IP being impersonated         |
| THA            | `target_mac`          | who we are answering              |
| TPA            | `target_ip`           | the victim's own IP               |

### Key data structures

Wire-format structs are `__attribute__((packed))` (no padding) and use fixed-width types:

```c
struct eth_header {            /* 14 bytes */
    uint8_t  dst_mac[6];
    uint8_t  src_mac[6];
    uint16_t ethertype;       /* 0x0806, htons */
} __attribute__((packed));

struct arp_packet {           /* 28 bytes */
    uint16_t htype;           /* 1 = Ethernet   (htons) */
    uint16_t ptype;           /* 0x0800 = IPv4  (htons) */
    uint8_t  hlen;            /* 6 */
    uint8_t  plen;            /* 4 */
    uint16_t oper;            /* 1 req / 2 reply (htons) */
    uint8_t  sha[6], spa[4];  /* sender  hw / proto addr */
    uint8_t  tha[6], tpa[4];  /* target  hw / proto addr */
} __attribute__((packed));

struct arp_frame {            /* 42 bytes total, ready to send */
    struct eth_header eth;
    struct arp_packet arp;
} __attribute__((packed));
```

The single permitted global is the signal flag:

```c
volatile sig_atomic_t g_stop = 0;   /* set by the SIGINT handler only */
```

Everything else (socket fd, interface index, the four parsed addresses) is carried in a context struct passed by pointer, **not** in globals.

---

## 6 · Project layout

```
.
├── Makefile
├── includes/
│   └── ft_malcolm.h
├── libft/                 # your libft (ft_memcpy, ft_memset, …)
└── srcs/
    ├── main.c             # flow, listen loop
    ├── args.c             # parse + validate the 4 arguments
    ├── net.c              # socket, interface discovery
    ├── arp.c              # build / parse frames
    └── signals.c          # SIGINT handler
```

*(Naming is free in this project; adjust to match your actual tree.)*

---

## 7 · Testing in an isolated lab

Use **two VMs on a host-only / internal network** — one attacker, one target — with **no bridge to any real LAN or the internet**.

```bash
# On the TARGET: note the real mapping, then clear the cache
ip neigh show
ip neigh flush all

# Start the attacker, then trigger the target to ARP for the source IP:
# (on the target) ping the source IP so it broadcasts the request ft_malcolm waits for
ping -c1 <source_ip>

# On the TARGET afterwards: the source IP should now point at the spoofed MAC
ip neigh show

# Watch the exchange live (either machine)
sudo tcpdump -n -e -i <iface> arp
```

Success = the target's ARP entry for `source_ip` now shows your spoofed MAC.

Run under **valgrind** to confirm no leaks and no errors:

```bash
sudo valgrind --leak-check=full ./ft_malcolm <args…>
```

---

## 8 · Defending against it

ARP spoofing cannot be "patched" — authentication was never in the design — so defense means wrapping it at three layers:

- **Switch / infrastructure:** Dynamic ARP Inspection (DAI) with DHCP snooping validates ARP against a trusted IP↔MAC table and drops forgeries; port security limits MACs per port. This is the real fix on managed networks.
- **Host:** pin critical mappings as static/permanent entries — a forged reply can't overwrite them:
  ```bash
  sudo ip neigh replace <gateway_ip> lladdr <true_gw_mac> dev <iface> nud permanent
  ```
  Monitor with `arpwatch` (alerts on a changed binding) or `arp-scan --localnet` (two IPs sharing one MAC = poisoning signature).
- **Above Layer 2:** since ARP itself can't authenticate, push trust up — TLS/HSTS, VPNs, 802.1X. A poisoned cache then yields little beyond metadata.

---

## 9 · Defense Q&A

Short, defensible answers to the questions a 42 evaluator is likely to ask.

**Why a raw `AF_PACKET` socket and not a normal one?**
ARP lives at Layer 2, below IP. A normal (`AF_INET`) socket can't set the Ethernet header or send a non-IP protocol. `AF_PACKET`/`SOCK_RAW` lets me build the whole frame, and `ETH_P_ARP` filters so I only receive ARP.

**What does `htons` do and why is it everywhere?**
The network is big-endian; x86 is little-endian. Every 2-byte field (EtherType, htype, ptype, oper) must be byte-swapped on the way out with `htons` and on the way in with `ntohs`. Forgetting it produces a frame that prints fine but is garbage on the wire.

**Why does the program wait for a request instead of just sending a reply?**
The subject requires it, and it's the realistic targeted attack: I only poison when the target itself asks for the source IP. I match on operation, sender IP/MAC, and requested IP so I reply to exactly the right request.

**Why does the attack succeed at all?**
ARP is stateless and unauthenticated. A host caches the IP→MAC mapping from any reply it sees, with no proof the sender owns that IP. My reply is a perfectly valid ARP packet — it just carries a lie.

**What's your single global and why is it allowed to be global?**
`volatile sig_atomic_t g_stop`. A signal handler can't take my own arguments, so the stop flag must be reachable from it. `volatile` stops the compiler caching it; `sig_atomic_t` makes reads/writes atomic against the signal. Everything else is passed by pointer.

**Why `sigaction` over `signal`?**
`sigaction` has defined, portable behaviour and lets me set flags and the signal mask explicitly. The handler does the minimum — set the flag and return — because only async-signal-safe actions are legal inside it.

**How do you guarantee it never crashes?**
Every syscall return is checked; errors print via `strerror(errno)` and exit non-zero. Incoming frames are length-checked before parsing, so a short/truncated frame can't cause an out-of-bounds read. The socket is `close()`d on every exit path; valgrind shows no leaks.

**How would you detect or stop this on a real network?**
See [§8](#8--defending-against-it): DAI at the switch, static/permanent ARP entries and `arpwatch` on the host, and encryption above Layer 2.

---

## 10 · Constraints & allowed functions

- Written in **C**, built by a **Makefile** (`all clean fclean re`).
- Runs entirely in a **virtual machine**.
- **One** global variable permitted.
- Must **never** crash (no segfault, bus error, double free).
- Exits on **Ctrl+C**.
- Mandatory part: **IPv4 only**.

**Allowed (mandatory):** `sendto`, `recvfrom`, `socket`, `setsockopt`, `inet_pton`, `inet_ntop`, `if_nametoindex`, `sleep`, `getuid`, `close`, `sigaction`, `signal`, `inet_addr`, `gethostbyname`, `getaddrinfo`, `freeaddrinfo`, `getifaddrs`, `freeifaddrs`, `htons`, `ntohs`, `strerror`, `gai_strerror`, `printf` and family, plus your libft.

**Bonus ideas** (only assessed if the mandatory part is perfect): decimal/alternate IPv4 notation, hostname resolution (`getaddrinfo`/`gethostbyname`), verbose mode printing each parsed field.

---

## 11 · Legal & ethical notice

**Only spoof addresses that belong to you** — your own VMs, on an isolated network. ARP spoofing against networks, devices, or people you do not own, or without explicit written authorization, is illegal in Austria/EU and almost everywhere else, and can bring sanctions. This project exists to teach **detection and defense**, not trespass. Keep it in the lab.
