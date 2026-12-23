/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:23:36 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/12/23 20:39:42 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	delays(t_simulation *sim, t_request *request)
{
	t_coder	*coder;
	long	ready;

	coder = &sim->coders[request->coder_id - 1];
	ready = coder->left->cooldown_until;
	if (coder->right->cooldown_until > ready)
		ready = coder->right->cooldown_until;
	return (ready < get_time(NULL) + sim->config->time_to_compile
		+ sim->config->dongle_cooldown);
}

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
			wake_all(sim->scheduler);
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
