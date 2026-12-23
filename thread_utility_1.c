/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   thread_utility_1.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:40:12 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/11/24 02:13:42 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	lock_dongles(t_coder *coder)
{
	if (coder->left == coder->right)
		pthread_mutex_lock(&coder->right->mutex);
	else if (coder->left->id < coder->right->id)
	{
		pthread_mutex_lock(&coder->left->mutex);
		pthread_mutex_lock(&coder->right->mutex);
	}
	else
	{
		pthread_mutex_lock(&coder->right->mutex);
		pthread_mutex_lock(&coder->left->mutex);
	}
}

void	unlock_dongles(t_coder *coder)
{
	if (coder->left == coder->right)
		pthread_mutex_unlock(&coder->right->mutex);
	else if (coder->left->id < coder->right->id)
	{
		pthread_mutex_unlock(&coder->right->mutex);
		pthread_mutex_unlock(&coder->left->mutex);
	}
	else
	{
		pthread_mutex_unlock(&coder->left->mutex);
		pthread_mutex_unlock(&coder->right->mutex);
	}
}

long	compute_deadline(t_coder *coder, t_simulation *sim)
{
	return (coder->last_comp + sim->config->time_to_burnout);
}

void	wake_all(t_scheduler *sch)
{
	pthread_cond_broadcast(&sch->grant);
	pthread_cond_broadcast(&sch->orchestrator);
}

int	work(t_simulation *sim, long ms)
{
	t_scheduler	*sch;
	long		end;

	sch = sim->scheduler;
	end = get_time(NULL) + ms;
	while (get_time(NULL) < end)
	{
		pthread_mutex_lock(&sch->mutex);
		if (sim->finished)
		{
			pthread_mutex_unlock(&sch->mutex);
			return (0);
		}
		pthread_mutex_unlock(&sch->mutex);
		usleep(500);
	}
	return (1);
}
