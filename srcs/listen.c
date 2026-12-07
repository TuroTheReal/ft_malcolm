/* ************************************************************************** */
/*                                                                            */
/*   listen.c : attente d'une ARP request de la cible reclamant la source IP  */
/*                                                                            */
/* ************************************************************************** */

#include "ft_malcolm.h"

/*
** Filtre la trame recue : ce doit etre une ARP request ou :
**  - sender_ip == target reel (c'est bien la victime qui demande)
**  - le champ target_ip demande == source IP qu'on usurpe
*/
static int	is_target_request(t_config *cfg, const uint8_t *buf, ssize_t len)
{
	const struct arp_packet	*p;

	if (len < (ssize_t)sizeof(struct arp_packet))
		return (0);
	p = (const struct arp_packet *)buf;
	if (p->eth_type != htons(ETH_P_ARP))
		return (0);
	if (p->htype != htons(HTYPE_ETHER) || p->ptype != htons(ETH_P_IP))
		return (0);
	if (p->opcode != htons(ARP_REQUEST))
		return (0);
	if (ft_memcmp(p->sender_ip, cfg->tgt_ip, IPV4_LEN) != 0)
		return (0);
	if (ft_memcmp(p->target_ip, cfg->src_ip, IPV4_LEN) != 0)
		return (0);
	return (1);
}

int	listen_for_request(t_config *cfg)
{
	uint8_t				buf[1600];
	ssize_t				len;
	struct arp_packet	*p;

	printf("Waiting for an ARP request from the target (%s)...\n",
		cfg->tgt_ip_str);
	while (g_running)
	{
		len = recvfrom(cfg->sock, buf, sizeof(buf), 0, NULL, NULL);
		if (len < 0)
		{
			if (errno == EINTR)
				continue ;
			return (fprintf(stderr, "ft_malcolm: recvfrom: %s\n",
					strerror(errno)), -1);
		}
		if (is_target_request(cfg, buf, len))
		{
			p = (struct arp_packet *)buf;
			printf("An ARP request has been broadcast.\n");
			printf("    mac address of request: ");
			print_mac(p->sender_mac);
			printf("\n    IP address of request: %s\n", cfg->src_ip_str);
			if (cfg->verbose)
				print_packet_verbose("received ARP request", p);
			return (1);
		}
	}
	return (0);
}
