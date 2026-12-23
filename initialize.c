/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   initialize.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/25 02:05:14 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/10/25 02:05:14 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

t_dongle	*initialize_dongles(t_simulation *sim)
{
	int			i;
	t_dongle	*dongles;

	dongles = malloc(sizeof(t_dongle) * sim->config->number_of_coders);
	if (!malloc_check(dongles))
		return (NULL);
	i = 0;
	sim->dongles_initialized = 0;
	while (i < sim->config->number_of_coders)
	{
		dongles[i].id = i + 1;
		dongles[i].cooldown_until = 0;
		dongles[i].available = 1;
		if (pthread_mutex_init(&dongles[i].mutex, NULL) != 0)
		{
			while (--i >= 0)
				pthread_mutex_destroy(&dongles[i].mutex);
			free(dongles);
			sim->dongles_initialized = 0;
			return (NULL);
		}
		sim->dongles_initialized++;
		i++;
	}
	return (dongles);
}

t_coder	*initialize_coders(t_simulation *sim)
{
	int		i;
	t_coder	*coders;

	coders = malloc(sizeof(t_coder) * sim->config->number_of_coders);
	if (!malloc_check(coders))
		return (NULL);
	i = 0;
	while (i < sim->config->number_of_coders)
	{
		coders[i].id = i + 1;
		coders[i].compiles_done = 0;
		coders[i].has_dongles = 0;
		coders[i].right = &sim->dongles[i];
		coders[i].left = &sim->dongles[(i - 1 + sim->config->number_of_coders)
			% sim->config->number_of_coders];
		i++;
	}
	sim->coders_init = 1;
	return (coders);
}

int	scheduler_inits(t_scheduler *sch)
{
	if (pthread_mutex_init(&sch->mutex, NULL) != 0)
		return (0);
	if (pthread_cond_init(&sch->orchestrator, NULL) != 0)
	{
		pthread_mutex_destroy(&sch->mutex);
		return (0);
	}
	if (pthread_cond_init(&sch->grant, NULL) != 0)
	{
		pthread_cond_destroy(&sch->orchestrator);
		pthread_mutex_destroy(&sch->mutex);
		return (0);
	}
	return (1);
}

t_scheduler	*initialize_scheduler(t_simulation *sim)
{
	t_scheduler	*sch;
	int			n;

	n = sim->config->number_of_coders;
	sch = malloc(sizeof(t_scheduler));
	if (!malloc_check(sch))
		return (NULL);
	sch->requests = malloc(sizeof(t_request) * n);
	sch->deferred_reqs = malloc(sizeof(t_request) * n);
	if (!sch->requests || !sch->deferred_reqs || !scheduler_inits(sch))
	{
		free(sch->requests);
		free(sch->deferred_reqs);
		free(sch);
		return (NULL);
	}
	sch->request_count = 0;
	sch->deferred_count = 0;
	sim->scheduler_init = 1;
	return (sch);
}

t_simulation	*initialize_program(t_simulation *sim)
{
	sim->dongles = initialize_dongles(sim);
	if (!sim->dongles)
		return (NULL);
	sim->dongles_init = 1;
	sim->coders = initialize_coders(sim);
	if (!sim->coders)
		return (NULL);
	sim->scheduler = initialize_scheduler(sim);
	if (!sim->scheduler)
		return (NULL);
	sim->params = malloc(sizeof(t_thread_params) * (
				sim->config->number_of_coders));
	if (!malloc_check(sim->params))
		return (NULL);
	if (pthread_mutex_init(&sim->out_mutex, NULL) != 0)
	{
		free(sim->params);
		return (NULL);
	}
	sim->finished = (sim->config->number_of_compiles_required == 0);
	sim->log_stopped = 0;
	sim->program_init = 1;
	return (sim);
}
