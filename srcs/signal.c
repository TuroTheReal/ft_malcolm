/* ************************************************************************** */
/*                                                                            */
/*   signal.c : gestion de Ctrl+C (SIGINT) via l'unique variable globale      */
/*                                                                            */
/* ************************************************************************** */

#include "ft_malcolm.h"

/* Seule variable globale du projet (autorise : 1 maximum) */
volatile sig_atomic_t	g_running = 1;

static void	handle_sigint(int sig)
{
	(void)sig;
	g_running = 0;
}

/*
** sigaction sans SA_RESTART : SIGINT interrompt recvfrom (errno == EINTR),
** la boucle teste g_running et sort proprement.
*/
void	setup_signals(void)
{
	struct sigaction	sa;

	ft_memset(&sa, 0, sizeof(sa));
	sa.sa_handler = handle_sigint;
	sigaction(SIGINT, &sa, NULL);
}
