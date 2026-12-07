/* ************************************************************************** */
/*                                                                            */
/*   ft_malcolm.h : ARP spoofing / MITM (projet 42 reseau)                    */
/*                                                                            */
/* ************************************************************************** */

#ifndef FT_MALCOLM_H
# define FT_MALCOLM_H

# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>
# include <string.h>
# include <errno.h>
# include <stdint.h>
# include <signal.h>
# include <netdb.h>
# include <ifaddrs.h>
# include <arpa/inet.h>
# include <net/if.h>
# include <net/ethernet.h>
# include <netpacket/packet.h>
# include <netinet/in.h>

# define ARP_REQUEST 1
# define ARP_REPLY   2
# define HTYPE_ETHER 1
# define MAC_LEN     6
# define IPV4_LEN    4

/*
** Configuration remplie une fois au demarrage, passee partout par pointeur.
** Permet de n'avoir AUCUNE variable globale a part g_running (impose : 1 max).
*/
typedef struct s_config
{
	uint8_t		src_mac[MAC_LEN];
	uint8_t		src_ip[IPV4_LEN];
	uint8_t		tgt_mac[MAC_LEN];
	uint8_t		tgt_ip[IPV4_LEN];
	char		src_ip_str[INET_ADDRSTRLEN];
	char		tgt_ip_str[INET_ADDRSTRLEN];
	char		ifname[IF_NAMESIZE];
	int			ifindex;
	int			sock;
	int			verbose;
}	t_config;

/*
** Trame complete Ethernet (14 o) + ARP IPv4 (28 o) = 42 octets.
** packed : interdit au compilateur d'inserer du padding entre les champs,
** sinon la trame envoyee sur le fil serait corrompue.
*/
struct arp_packet
{
	uint8_t		eth_dst[MAC_LEN];
	uint8_t		eth_src[MAC_LEN];
	uint16_t	eth_type;
	uint16_t	htype;
	uint16_t	ptype;
	uint8_t		hlen;
	uint8_t		plen;
	uint16_t	opcode;
	uint8_t		sender_mac[MAC_LEN];
	uint8_t		sender_ip[IPV4_LEN];
	uint8_t		target_mac[MAC_LEN];
	uint8_t		target_ip[IPV4_LEN];
}	__attribute__((packed));

/* La seule variable globale autorisee : flag du handler Ctrl+C */
extern volatile sig_atomic_t	g_running;

/* parsing.c */
int		parse_arguments(int argc, char **argv, t_config *cfg);
int		parse_mac(const char *str, uint8_t out[MAC_LEN]);
int		parse_ip(const char *str, uint8_t out[IPV4_LEN], char *str_out);

/* socket.c */
int		create_socket(t_config *cfg);
int		find_interface(t_config *cfg);

/* listen.c */
int		listen_for_request(t_config *cfg);

/* reply.c */
int		send_arp_reply(t_config *cfg);

/* signal.c */
void	setup_signals(void);

/* utils.c */
void	*ft_memcpy(void *dst, const void *src, size_t n);
void	*ft_memset(void *b, int c, size_t len);
int		ft_memcmp(const void *a, const void *b, size_t n);
int		ft_strcmp(const char *a, const char *b);
void	print_mac(const uint8_t mac[MAC_LEN]);
void	print_packet_verbose(const char *label, const struct arp_packet *p);

#endif
