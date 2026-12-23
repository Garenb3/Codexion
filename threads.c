/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   threads.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/25 01:55:13 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/10/25 01:55:13 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	join_threads(t_simulation *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
	pthread_join(sim->monitor_thread, NULL);
}

int	stop_threads(t_simulation *sim, int count, int has_scheduler)
{
	pthread_mutex_lock(&sim->scheduler->mutex);
	sim->finished = 1;
	pthread_cond_broadcast(&sim->scheduler->grant);
	pthread_mutex_unlock(&sim->scheduler->mutex);
	if (has_scheduler)
		pthread_join(sim->scheduler_thread, NULL);
	join_threads(sim, count);
	return (0);
}

int	start_coder(t_simulation *sim)
{
	int	i;

	i = 0;
	while (i < sim->config->number_of_coders)
	{
		sim->params[i].i = i;
		sim->params[i].sim = sim;
		if (pthread_create(&sim->coders[i].thread,
				NULL, coder_thread, &sim->params[i]) != 0)
			return (stop_threads(sim, i, 1));
		i++;
	}
	return (1);
}

int	initialize_threads(t_simulation *sim)
{
	int				i;
	long			start;

	i = 0;
	clock_gettime(CLOCK_MONOTONIC, &sim->start_time);
	start = get_time(&sim->start_time);
	while (i < sim->config->number_of_coders)
		sim->coders[i++].last_comp = start;
	if (pthread_create(&sim->monitor_thread, NULL, monitor_thread, sim) != 0)
		return (0);
	if (pthread_create(&sim->scheduler_thread,
			NULL, scheduler_thread, sim) != 0)
		return (stop_threads(sim, 0, 0));
	if (!start_coder(sim))
		return (0);
	pthread_join(sim->scheduler_thread, NULL);
	join_threads(sim, sim->config->number_of_coders);
	return (1);
}
