/* ************************************************************************** */
/*                                                                            */
/*   utils.c : helpers memoire/chaine (equivalents libft) + affichage         */
/*                                                                            */
/* ************************************************************************** */

#include "ft_malcolm.h"

void	*ft_memcpy(void *dst, const void *src, size_t n)
{
	size_t				i;
	unsigned char		*d;
	const unsigned char	*s;

	d = (unsigned char *)dst;
	s = (const unsigned char *)src;
	i = 0;
	while (i < n)
	{
		d[i] = s[i];
		i++;
	}
	return (dst);
}

void	*ft_memset(void *b, int c, size_t len)
{
	size_t			i;
	unsigned char	*p;

	p = (unsigned char *)b;
	i = 0;
	while (i < len)
	{
		p[i] = (unsigned char)c;
		i++;
	}
	return (b);
}

int	ft_memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char	*pa;
	const unsigned char	*pb;
	size_t				i;

	pa = (const unsigned char *)a;
	pb = (const unsigned char *)b;
	i = 0;
	while (i < n)
	{
		if (pa[i] != pb[i])
			return ((int)pa[i] - (int)pb[i]);
		i++;
	}
	return (0);
}

int	ft_strcmp(const char *a, const char *b)
{
	while (*a && *a == *b)
	{
		a++;
		b++;
	}
	return ((unsigned char)*a - (unsigned char)*b);
}

void	print_mac(const uint8_t mac[MAC_LEN])
{
	printf("%02x:%02x:%02x:%02x:%02x:%02x",
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

/* Mode verbose (bonus) : dump lisible des champs ARP utiles */
void	print_packet_verbose(const char *label, const struct arp_packet *p)
{
	char	ip[INET_ADDRSTRLEN];

	printf("---- %s ----\n", label);
	printf("  opcode     : %u (%s)\n", ntohs(p->opcode),
		ntohs(p->opcode) == ARP_REQUEST ? "request" : "reply");
	printf("  sender mac : ");
	print_mac(p->sender_mac);
	if (inet_ntop(AF_INET, p->sender_ip, ip, sizeof(ip)))
		printf("\n  sender ip  : %s\n", ip);
	printf("  target mac : ");
	print_mac(p->target_mac);
	if (inet_ntop(AF_INET, p->target_ip, ip, sizeof(ip)))
		printf("\n  target ip  : %s\n", ip);
	printf("--------------------------------\n");
}
