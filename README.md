# ft_malcolm

<p align="center">
  <img src="https://img.shields.io/badge/Status-Active-brightgreen.svg"/>
  <img src="https://img.shields.io/badge/Updated-2026--12-blue.svg"/>
  <img src="https://img.shields.io/badge/Language-C-00599C.svg"/>
</p>

<p align="center">
  <i>Man In The Middle via ARP spoofing/poisoning in C (42 network security project)</i>
</p>

---

## 📑 Table of Contents

- [📌 About](#-about)
- [🏗️ Architecture](#️-architecture)
- [⚠️ Constraints & Limitations](#️-constraints--limitations)
- [📁 Project Structure](#-project-structure)
- [✅ Prerequisites](#-prerequisites)
- [🚀 Quick Start](#-quick-start)
- [📖 Usage](#-usage)
- [🧪 Testing](#-testing)
- [🔧 Troubleshooting](#-troubleshooting)

---

## 📌 About

`ft_malcolm` implements **ARP spoofing / poisoning**, the most basic Man In The
Middle attack. It poisons a target's ARP cache by convincing it that a given
source IP maps to an attacker-chosen (spoofed) MAC address, replying to the
target's ARP request at the right moment.

It builds raw Ethernet + ARP frames by hand over an `AF_PACKET` socket (layer 2),
with no helper library doing the work.

### Tech Stack

| Component | Technology |
|-----------|------------|
| Language | C (C99) |
| Network access | Raw socket `AF_PACKET` / `SOCK_RAW` |
| Build | Makefile (`cc -Wall -Wextra -Werror`) |
| Test lab | 2 hosts on the same L2 segment |

### Features

- Strict validation of IPv4 and MAC arguments
- Layer 2 raw socket, interface auto-selected by the target's subnet
- Waits for the target's ARP request, then sends a single spoofed ARP reply
- Clean `Ctrl+C` handling (one global variable only, as required)
- Bonus: hostname resolution for the source/target IP (`getaddrinfo`)
- Bonus: verbose mode (`-v`) dumping ARP packet fields

---

## 🏗️ Architecture

ARP has no authentication: any host can answer an ARP request, and the last
reply wins. `ft_malcolm` abuses this to inject a false IP to MAC mapping.

```
   ATTACKER (ft_malcolm)                        TARGET (victim)
   ---------------------                        ---------------
            |                                          |
            |         (1) "Who has SOURCE_IP?"         |
            |  <-------------- broadcast ------------- |
            |                                          |
            |   (2) "SOURCE_IP is at SPOOFED_MAC"      |
            |  --------------- unicast --------------> |
            |                                          |
            |                              (3) ARP cache poisoned:
            |                              SOURCE_IP -> SPOOFED_MAC
```

Program flow: `parse args -> check root -> open raw socket -> pick interface ->
listen for the target's ARP request -> send one spoofed reply -> exit`.

---

## ⚠️ Constraints & Limitations

| Constraint | Impact |
|------------|--------|
| Linux only | Uses `AF_PACKET` / `sockaddr_ll`, does not build on macOS |
| Root required | Raw sockets need `CAP_NET_RAW` (run with `sudo`) |
| Must run in a VM | 42 subject requirement (Linux kernel > 3.14) |
| IPv4 only | Mandatory scope is a single IPv4 address |
| Spoof your own IPs only | Spoofing IPs you do not own is illegal and sanctionable |

---

## 📁 Project Structure

```
ft_malcolm/
├── includes/
│   └── ft_malcolm.h        # Structs (config, ARP frame), prototypes, constants
├── srcs/
│   ├── main.c              # Orchestration of the steps
│   ├── parsing.c           # IP / MAC / flags validation (+ hostname bonus)
│   ├── socket.c            # Raw socket + interface selection by subnet
│   ├── listen.c            # Waits for the target's ARP request
│   ├── reply.c             # Builds and sends the spoofed ARP reply
│   ├── signal.c            # Ctrl+C handler (the single global variable)
│   └── utils.c             # ft_mem* helpers + packet printing
├── test/
│   └── arp_lab.sh          # Network-namespace lab (attacker + victim), one command
├── Makefile                # all / clean / fclean / re
└── README.md
```

---

## ✅ Prerequisites

### Required

| Requirement | Version | Notes |
|-------------|---------|-------|
| Linux | kernel > 3.14 | `AF_PACKET` support |
| cc / gcc | any recent | C compiler |
| make | any | build |
| root access | - | `sudo` for raw sockets |
| iproute2 + iputils-ping | any | only for the test lab (`ip netns`, `ping`) |

### Setup

```bash
git clone git@github.com:TuroTheReal/ft_malcolm.git
cd ft_malcolm
make
```

---

## 🚀 Quick Start

### TL;DR

```bash
make && sudo ./ft_malcolm <source_ip> <source_mac> <target_ip> <target_mac>
```

### Step by Step

```bash
# 1. Clone
git clone git@github.com:TuroTheReal/ft_malcolm.git
cd ft_malcolm

# 2. Build
make

# 3. Run (waits for the target's ARP request, then poisons its cache)
sudo ./ft_malcolm 192.168.56.99 de:ad:be:ef:00:01 192.168.56.11 <target_mac>
```

### Verify

```bash
# On the target, after it has sent its ARP request:
ip neigh | grep 192.168.56.99
# -> should map to de:ad:be:ef:00:01 (the spoofed MAC)
```

---

## 📖 Usage

### Basic Usage

```bash
sudo ./ft_malcolm [-v] <source_ip> <source_mac> <target_ip> <target_mac>
```

The four positional arguments are **always in that order**. `-v` (verbose) may be
placed before or after them.

| Argument | Description |
|----------|-------------|
| `source_ip` | IP to usurp (hostname also accepted, bonus) |
| `source_mac` | Spoofed MAC to associate with the source IP |
| `target_ip` | Victim IP |
| `target_mac` | Victim MAC |
| `-v` | Verbose: print received/sent ARP packet fields |

### Examples

```bash
# Example 1: basic spoof
sudo ./ft_malcolm 10.12.255.255 ff:bb:ff:ff:ee:ff 10.12.10.22 10:dd:b1:aa:bb:cc

# Example 2: verbose + hostname resolution (bonus)
sudo ./ft_malcolm -v gateway.local de:ad:be:ef:00:01 192.168.56.11 08:00:27:aa:bb:cc
```

---

## 🧪 Testing

End-to-end test needs two hosts on the same L2 segment (attacker + victim).
`test/arp_lab.sh` builds that lab with **Linux network namespaces** (no VM, no
Docker): two namespaces linked by a veth pair on the same segment, with the whole
attack played and verified in a single command.

```bash
make
sudo ./test/arp_lab.sh
```

It prints the victim's ARP cache before and after, and confirms whether
`192.168.100.99` ends up mapped to the spoofed MAC `de:ad:be:ef:00:01`.

To tear the lab down only:

```bash
sudo ./test/arp_lab.sh clean
```

---

## 🔧 Troubleshooting

### Common Issues

<details>
<summary><strong>"raw sockets require root privileges"</strong></summary>

**Symptom**: the program exits immediately with this message.

**Solution**: run it with elevated privileges.
```bash
sudo ./ft_malcolm ...
```
</details>

<details>
<summary><strong>Nothing happens / the reply never reaches the target</strong></summary>

**Symptom**: the attacker stays stuck on "Waiting for an ARP request...".

**Solution**: the victim must broadcast an ARP request for `source_ip`. Pick a
`source_ip` on the victim's subnet, flush its cache, then trigger the request.
```bash
# on the victim
sudo ip neigh flush all
ping -c1 <source_ip>
```
</details>

<details>
<summary><strong>Wrong interface selected</strong></summary>

**Symptom**: "Found available interface" shows the NAT interface, not the lab one.

**Solution**: the interface is chosen by the target's subnet. Make sure
`target_ip` is on the same subnet as the interface you want to use.
</details>

### Debug

```bash
# Watch ARP traffic on the segment while testing
sudo tcpdump -i <iface> -n arp
```

---

**Last Updated**: 2026-12-07
**Version**: 1.0
**License**: None (42 school project)
