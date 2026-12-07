/* ************************************************************************** */
/*                                                                            */
/*   socket.c : raw socket couche 2 + choix de l'interface reseau             */
/*                                                                            */
/* ************************************************************************** */

#include "ft_malcolm.h"

/*
** AF_PACKET + SOCK_RAW : acces direct aux trames Ethernet (couche 2).
** htons(ETH_P_ARP) : le kernel ne nous livre QUE les trames ARP.
** Necessite root (verifie dans main).
*/
int	create_socket(t_config *cfg)
{
	cfg->sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ARP));
	if (cfg->sock < 0)
		return (fprintf(stderr, "ft_malcolm: socket: %s\n",
				strerror(errno)), -1);
	return (0);
}

static void	copy_ifname(char *dst, const char *src)
{
	int	k;

	k = 0;
	while (src[k] && k < IF_NAMESIZE - 1)
	{
		dst[k] = src[k];
		k++;
	}
	dst[k] = '\0';
}

/* Interface exploitable : IPv4, non-loopback, UP et RUNNING */
static int	usable_iface(struct ifaddrs *ifa)
{
	return (ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_INET
		&& !(ifa->ifa_flags & IFF_LOOPBACK)
		&& (ifa->ifa_flags & IFF_UP) && (ifa->ifa_flags & IFF_RUNNING));
}

/*
** Vrai si la target IP est sur le meme sous-reseau que cette interface.
** Essentiel en multi-interfaces (ex. VM Vagrant : eth0 NAT + eth1 prive) :
** on doit sortir par l'interface qui joint reellement la victime.
*/
static int	same_subnet(struct ifaddrs *ifa, const uint8_t tgt[IPV4_LEN])
{
	uint32_t	addr;
	uint32_t	mask;
	uint32_t	target;

	if (ifa->ifa_netmask == NULL)
		return (0);
	addr = ((struct sockaddr_in *)ifa->ifa_addr)->sin_addr.s_addr;
	mask = ((struct sockaddr_in *)ifa->ifa_netmask)->sin_addr.s_addr;
	ft_memcpy(&target, tgt, IPV4_LEN);
	return ((addr & mask) == (target & mask));
}

static int	select_iface(t_config *cfg, struct ifaddrs *ifa)
{
	copy_ifname(cfg->ifname, ifa->ifa_name);
	cfg->ifindex = if_nametoindex(ifa->ifa_name);
	if (cfg->ifindex == 0)
		return (fprintf(stderr, "ft_malcolm: if_nametoindex: %s\n",
				strerror(errno)), -1);
	printf("Found available interface: %s\n", cfg->ifname);
	return (0);
}

/*
** Priorite a l'interface du sous-reseau de la target ; a defaut, la
** premiere interface exploitable. select_iface est toujours appele AVANT
** freeifaddrs pour ne pas lire une liste liberee.
*/
int	find_interface(t_config *cfg)
{
	struct ifaddrs	*ifaddr;
	struct ifaddrs	*ifa;
	struct ifaddrs	*fallback;
	int				ret;

	if (getifaddrs(&ifaddr) != 0)
		return (fprintf(stderr, "ft_malcolm: getifaddrs: %s\n",
				strerror(errno)), -1);
	fallback = NULL;
	ifa = ifaddr;
	while (ifa != NULL)
	{
		if (usable_iface(ifa))
		{
			if (same_subnet(ifa, cfg->tgt_ip))
			{
				ret = select_iface(cfg, ifa);
				return (freeifaddrs(ifaddr), ret);
			}
			if (fallback == NULL)
				fallback = ifa;
		}
		ifa = ifa->ifa_next;
	}
	if (fallback != NULL)
	{
		ret = select_iface(cfg, fallback);
		return (freeifaddrs(ifaddr), ret);
	}
	freeifaddrs(ifaddr);
	return (fprintf(stderr, "ft_malcolm: no available interface found\n"), -1);
}
