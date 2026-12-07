/* ************************************************************************** */
/*                                                                            */
/*   main.c : orchestration (parsing -> root -> socket -> ecoute -> reply)    */
/*                                                                            */
/* ************************************************************************** */

#include "ft_malcolm.h"

static int	check_root(void)
{
	if (getuid() != 0)
		return (fprintf(stderr, "ft_malcolm: raw sockets require root"
				" privileges, please run with sudo.\n"), -1);
	return (0);
}

int	main(int argc, char **argv)
{
	t_config	cfg;
	int			ret;

	ft_memset(&cfg, 0, sizeof(cfg));
	cfg.sock = -1;
	if (parse_arguments(argc, argv, &cfg) != 0)
		return (1);
	if (check_root() != 0)
		return (1);
	setup_signals();
	if (create_socket(&cfg) != 0)
		return (1);
	if (find_interface(&cfg) != 0)
		return (close(cfg.sock), 1);
	ret = listen_for_request(&cfg);
	if (ret < 0)
		return (close(cfg.sock), 1);
	if (ret == 1 && send_arp_reply(&cfg) != 0)
		return (close(cfg.sock), 1);
	close(cfg.sock);
	printf("Exiting program...\n");
	return (0);
}
