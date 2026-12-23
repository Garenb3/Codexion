/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:23:36 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/12/24 00:25:06 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	monitor_cont(t_simulation *sim)
{
	int				i;
	t_coder			*coder;
	long			curr;

	i = 0;
	curr = get_time(NULL);
	while (i < sim->config->number_of_coders)
	{
		coder = &sim->coders[i];
		if (coder->compiles_done < sim->config->number_of_compiles_required
			&& curr >= compute_deadline(coder, sim))
		{
			sim->finished = 1;
			output(sim, "burn", coder->id, curr);
			pthread_cond_broadcast(&sim->scheduler->grant);
			return (0);
		}
		i++;
	}
	return (1);
}

void	*monitor_thread(void	*simulation)
{
	t_simulation	*sim;
	t_scheduler		*sch;

	sim = (t_simulation *) simulation;
	sch = sim->scheduler;
	while (1)
	{
		pthread_mutex_lock(&sch->mutex);
		if (sim->finished)
		{
			pthread_mutex_unlock(&sch->mutex);
			return (NULL);
		}
		if (!monitor_cont(sim))
		{
			pthread_mutex_unlock(&sch->mutex);
			return (NULL);
		}
		pthread_mutex_unlock(&sch->mutex);
		usleep(1000);
	}
}
