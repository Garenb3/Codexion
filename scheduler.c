/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:24:18 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/12/23 20:40:46 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	take_dongles(t_simulation *sim, t_coder *coder, long current)
{
	long	ready;

	ready = current + sim->config->time_to_compile
		+ sim->config->dongle_cooldown;
	output(sim, "take", coder->id, current);
	coder->right->available = 0;
	coder->left->available = 0;
	coder->left->cooldown_until = ready;
	coder->right->cooldown_until = ready;
	coder->has_dongles = 1;
	coder->last_comp = current;
	pthread_cond_broadcast(&sim->scheduler->grant);
}

int	can_grant(t_simulation *sim, t_request req)
{
	int		grant;
	t_coder	*coder;
	long	current;

	coder = &sim->coders[req.coder_id - 1];
	grant = 0;
	current = get_time(NULL);
	lock_dongles(coder);
	if (coder->left != coder->right && coder->right->available
		&& coder->left->available
		&& current >= coder->right->cooldown_until
		&& current >= coder->left->cooldown_until)
	{
		take_dongles(sim, coder, current);
		grant = 1;
	}
	unlock_dongles(coder);
	return (grant);
}

void	process_requests(t_simulation *sim)
{
	t_scheduler	*sch;
	t_request	req;

	sch = sim->scheduler;
	sch->deferred_count = 0;
	while (sch->request_count > 0)
	{
		if (!pop(sim, &req))
			break ;
		if (blocked_by_earlier(sim, req, sch->deferred_count)
			|| !can_grant(sim, req))
		{
			sch->deferred_reqs[sch->deferred_count] = req;
			sch->deferred_count++;
		}
	}
}

void	reinsert_requests(t_simulation *sim)
{
	int			i;
	t_scheduler	*sch;

	i = 0 ;
	sch = sim->scheduler;
	while (i < sch->deferred_count)
	{
		if (!insert(sim, sch->deferred_reqs[i]))
		{
			sim->finished = 1;
			wake_all(sch);
			break ;
		}
		i++;
	}
}

void	*scheduler_thread(void *simulation)
{
	t_simulation	*sim;
	t_scheduler		*sch;

	sim = (t_simulation *)simulation;
	sch = sim->scheduler;
	while (1)
	{
		pthread_mutex_lock(&sch->mutex);
		while (sch->request_count == 0 && !sim->finished)
			pthread_cond_wait(&sch->orchestrator, &sch->mutex);
		if (sim->finished)
		{
			pthread_mutex_unlock(&sch->mutex);
			return (NULL);
		}
		process_requests(sim);
		reinsert_requests(sim);
		if (sch->request_count > 0 && !sim->finished)
			wait_scheduler(sim);
		pthread_mutex_unlock(&sch->mutex);
	}
}
