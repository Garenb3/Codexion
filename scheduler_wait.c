/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_wait.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:39:58 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/12/23 19:13:56 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	requests_conflict(t_simulation *sim,
		t_request first, t_request second)
{
	t_coder	*a;
	t_coder	*b;

	a = &sim->coders[first.coder_id - 1];
	b = &sim->coders[second.coder_id - 1];
	if (a->left == b->left || a->left == b->right)
		return (1);
	if (a->right == b->left || a->right == b->right)
		return (1);
	return (0);
}

int	blocked_by_earlier(t_simulation *sim, t_request req, int count)
{
	int			i;
	t_scheduler	*sch;

	sch = sim->scheduler;
	i = 0;
	while (i < count)
	{
		if ((requests_conflict(sim, sch->deferred_reqs[i], req))
			&& delays(sim, sch->deferred_reqs[i]))
			return (1);
		i++;
	}
	return (0);
}

long	cooldown_helper(t_simulation *sim, int i)
{
	t_scheduler	*sch;
	t_coder		*coder;
	long		ready;

	sch = sim->scheduler;
	if (blocked_by_earlier(sim, sch->deferred_reqs[i], i))
		return (-1);
	coder = &sim->coders[sch->deferred_reqs[i].coder_id - 1];
	lock_dongles(coder);
	ready = -1;
	if (coder->left != coder->right && coder->left->available
		&& coder->right->available)
	{
		ready = coder->left->cooldown_until;
		if (coder->right->cooldown_until > ready)
			ready = coder->right->cooldown_until;
	}
	unlock_dongles(coder);
	return (ready);
}

long	next_cooldown(t_simulation *sim)
{
	t_scheduler	*sch;
	long		next;
	long		ready;
	int			i;

	sch = sim->scheduler;
	next = -1;
	i = 0;
	while (i < sch->deferred_count)
	{
		ready = cooldown_helper(sim, i);
		if (ready != -1 && (next == -1 || ready < next))
			next = ready;
		i++;
	}
	return (next);
}

void	wait_scheduler(t_simulation *sim)
{
	struct timespec	timeout;
	long			next;
	long			delay;
	t_scheduler		*sch;

	next = next_cooldown(sim);
	sch = sim->scheduler;
	if (next == -1)
	{
		pthread_cond_wait(&sch->orchestrator, &sch->mutex);
		return ;
	}
	delay = next - get_time(NULL);
	if (delay <= 0)
		return ;
	clock_gettime(CLOCK_REALTIME, &timeout);
	timeout.tv_sec += delay / 1000;
	timeout.tv_nsec += (delay % 1000) * 1000000;
	if (timeout.tv_nsec >= 1000000000)
	{
		timeout.tv_sec++;
		timeout.tv_nsec -= 1000000000;
	}
	pthread_cond_timedwait(&sch->orchestrator, &sch->mutex, &timeout);
}
