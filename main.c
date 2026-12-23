/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/24 23:58:37 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/10/24 23:58:37 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	malloc_check(void *arr)
{
	if (!arr)
	{
		printf("Malloc Failure\n");
		return (0);
	}
	return (1);
}

void	scheduler_cleanup(t_simulation *sim)
{
	pthread_mutex_destroy(&sim->scheduler->mutex);
	pthread_cond_destroy(&sim->scheduler->grant);
	pthread_cond_destroy(&sim->scheduler->orchestrator);
	free(sim->scheduler->deferred_reqs);
	free(sim->scheduler->requests);
	free(sim->scheduler);
}

int	cleanup(t_simulation *sim)
{
	int	i;

	i = 0;
	free(sim->config);
	if (sim->dongles_init)
	{
		while (i < sim->dongles_initialized)
			pthread_mutex_destroy(&sim->dongles[i++].mutex);
		free(sim->dongles);
	}
	if (sim->coders_init)
		free(sim->coders);
	if (sim->scheduler_init)
		scheduler_cleanup(sim);
	if (sim->program_init)
	{
		free(sim->params);
		pthread_mutex_destroy(&sim->out_mutex);
	}
	free(sim);
	return (1);
}

int	main(int argc, char **argv)
{
	t_simulation	*simulation;

	if (argc != 9)
	{
		printf("Invalid number of arguments.\n");
		printf("Try './codexion <number_of_coders> <time_to_burnout> <time_to_"
			"compile> <time_to_debug> <time_to_refactor> <number_of_compiles_"
			"required> <dongle_cooldown> <scheduler>\n'");
		return (1);
	}
	simulation = malloc(sizeof(t_simulation));
	if (!malloc_check(simulation))
		return (1);
	simulation->coders_init = 0;
	simulation->dongles_init = 0;
	simulation->scheduler_init = 0;
	simulation->program_init = 0;
	simulation->config = parser(argv);
	if (!simulation->config || !initialize_program(simulation))
		return (cleanup(simulation));
	if (!initialize_threads(simulation))
		return (cleanup(simulation));
	cleanup(simulation);
	return (0);
}
