/* ************************************************************************** */
/*                                                                            */
/*   parsing.c : validation stricte des arguments (IP, MAC, flags)            */
/*                                                                            */
/* ************************************************************************** */

#include "ft_malcolm.h"

static int	hexval(char c)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	return (-1);
}

/*
** Attend exactement 6 groupes hexa de 1 a 2 chiffres, separes par ':'.
** Rejette "aaa:bb:.." (3 chiffres), un groupe manquant, du texte en trop.
*/
int	parse_mac(const char *str, uint8_t out[MAC_LEN])
{
	int	i;
	int	d1;
	int	d2;

	i = 0;
	while (i < MAC_LEN)
	{
		d1 = hexval(*str++);
		if (d1 < 0)
			return (-1);
		d2 = hexval(*str);
		if (d2 >= 0)
		{
			out[i] = (uint8_t)(d1 * 16 + d2);
			str++;
		}
		else
			out[i] = (uint8_t)d1;
		if (++i < MAC_LEN && *str++ != ':')
			return (-1);
	}
	return (-(*str != '\0'));
}

/*
** inet_pton d'abord (notation pointee). Si echec, getaddrinfo (bonus :
** resolution de hostname IPv4). out recoit les 4 octets en ordre reseau,
** str_out la forme canonique pour l'affichage.
*/
int	parse_ip(const char *str, uint8_t out[IPV4_LEN], char *str_out)
{
	struct in_addr		addr;
	struct addrinfo		hints;
	struct addrinfo		*res;
	struct sockaddr_in	*sin;

	if (inet_pton(AF_INET, str, &addr) == 1)
	{
		ft_memcpy(out, &addr, IPV4_LEN);
		inet_ntop(AF_INET, &addr, str_out, INET_ADDRSTRLEN);
		return (0);
	}
	ft_memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_DGRAM;
	if (getaddrinfo(str, NULL, &hints, &res) != 0 || res == NULL)
		return (-1);
	sin = (struct sockaddr_in *)res->ai_addr;
	ft_memcpy(out, &sin->sin_addr, IPV4_LEN);
	inet_ntop(AF_INET, &sin->sin_addr, str_out, INET_ADDRSTRLEN);
	freeaddrinfo(res);
	return (0);
}

static int	is_verbose_flag(const char *s)
{
	return (ft_strcmp(s, "-v") == 0 || ft_strcmp(s, "--verbose") == 0);
}

int	parse_arguments(int argc, char **argv, t_config *cfg)
{
	char	*pos[4];
	int		n;
	int		i;

	n = 0;
	i = 0;
	while (++i < argc)
	{
		if (is_verbose_flag(argv[i]))
			cfg->verbose = 1;
		else if (n < 4)
			pos[n++] = argv[i];
		else
			n++;
	}
	if (n != 4)
		return (fprintf(stderr, "usage: ft_malcolm [-v] <src_ip> <src_mac>"
				" <tgt_ip> <tgt_mac>\n"), -1);
	if (parse_ip(pos[0], cfg->src_ip, cfg->src_ip_str) != 0)
		return (fprintf(stderr, "ft_malcolm: unknown host or invalid IP"
				" address: (%s).\n", pos[0]), -1);
	if (parse_mac(pos[1], cfg->src_mac) != 0)
		return (fprintf(stderr, "ft_malcolm: invalid mac address: (%s)\n",
				pos[1]), -1);
	if (parse_ip(pos[2], cfg->tgt_ip, cfg->tgt_ip_str) != 0)
		return (fprintf(stderr, "ft_malcolm: unknown host or invalid IP"
				" address: (%s).\n", pos[2]), -1);
	if (parse_mac(pos[3], cfg->tgt_mac) != 0)
		return (fprintf(stderr, "ft_malcolm: invalid mac address: (%s)\n",
				pos[3]), -1);
	return (0);
}
