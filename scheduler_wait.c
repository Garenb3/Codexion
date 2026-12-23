/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_wait.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:39:58 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/12/24 00:37:40 by gbaghsar         ###   ########.fr       */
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

int	delays(t_simulation *sim, t_request request)
{
	t_coder	*coder;
	long	ready;

	coder = &sim->coders[request.coder_id - 1];
	ready = coder->left->cooldown_until;
	if (coder->right->cooldown_until > ready)
		ready = coder->right->cooldown_until;
	return (ready + 2 < get_time(NULL) + sim->config->time_to_compile
		+ sim->config->dongle_cooldown);
}
