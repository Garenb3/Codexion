/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:41:04 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/12/24 14:45:44 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	request_dongles(t_simulation *sim, t_request req)
{
	pthread_mutex_lock(&sim->scheduler->mutex);
	if (sim->finished)
	{
		pthread_mutex_unlock(&sim->scheduler->mutex);
		return (0);
	}
	req.request_time = get_time(NULL);
	req.sequence = sim->scheduler->next_sequence++;
	if (!insert(sim, req))
	{
		sim->finished = 1;
		pthread_cond_broadcast(&sim->scheduler->grant);
		pthread_mutex_unlock(&sim->scheduler->mutex);
		return (0);
	}
	pthread_mutex_unlock(&sim->scheduler->mutex);
	return (1);
}

int	after_compilation(t_simulation *sim, t_coder *coder)
{
	long	release_time;
	long	cooldown;
	int		running;

	cooldown = sim->config->dongle_cooldown;
	pthread_mutex_lock(&sim->scheduler->mutex);
	release_time = get_time(NULL);
	lock_dongles(coder);
	coder->left->available = 1;
	coder->right->available = 1;
	coder->right->cooldown_until = release_time + cooldown;
	coder->left->cooldown_until = release_time + cooldown;
	unlock_dongles(coder);
	coder->has_dongles = 0;
	if (!completed(sim))
	{
		coder->compiles_done++;
		if (completed(sim))
			sim->finished = 1;
	}
	pthread_cond_broadcast(&sim->scheduler->grant);
	running = !sim->finished;
	pthread_mutex_unlock(&sim->scheduler->mutex);
	return (running);
}

int	wait_for_grant(t_simulation *sim, t_coder *coder)
{
	t_scheduler	*sch;

	sch = sim->scheduler;
	pthread_mutex_lock(&sch->mutex);
	while (!coder->has_dongles && !sim->finished)
		pthread_cond_wait(&sch->grant, &sch->mutex);
	if (sim->finished)
	{
		pthread_mutex_unlock(&sch->mutex);
		return (0);
	}
	coder->last_comp = get_time(NULL);
	pthread_mutex_unlock(&sch->mutex);
	return (1);
}

int	coder_cycle(t_simulation *sim, t_coder *coder)
{
	output(sim, "compile", coder->id, coder->last_comp);
	if (!work(sim, sim->config->time_to_compile))
		return (0);
	if (!after_compilation(sim, coder))
		return (0);
	output(sim, "debug", coder->id, get_time(NULL));
	if (!work(sim, sim->config->time_to_debug))
		return (0);
	output(sim, "refactor", coder->id, get_time(NULL));
	if (!work(sim, sim->config->time_to_refactor))
		return (0);
	return (1);
}

void	*coder_thread(void	*params)
{
	t_thread_params		*p;
	t_request			req;
	t_coder				*coder;
	t_simulation		*sim;

	p = (t_thread_params *)params;
	sim = p->sim;
	coder = &sim->coders[p->i];
	if (sim->config->number_of_coders == 1)
		output(sim, "take", coder->id, get_time(NULL));
	while (is_active(sim, coder))
	{
		req = (t_request){
			coder->id, get_time(NULL), compute_deadline(coder, sim), 0};
		if (!request_dongles(sim, req))
			break ;
		if (!wait_for_grant(sim, coder))
			break ;
		if (!coder_cycle(sim, coder))
			break ;
	}
	return (NULL);
}
