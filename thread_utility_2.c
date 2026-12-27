/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   thread_utility_2.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:40:19 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/12/24 15:08:28 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

char	*get_msg(char *type)
{
	if (strcmp("take", type) == 0)
		return ("has taken a dongle");
	else if (strcmp("compile", type) == 0)
		return ("is compiling");
	else if (strcmp("debug", type) == 0)
		return ("is debugging");
	else if (strcmp("refactor", type) == 0)
		return ("is refactoring");
	return ("burned out");
}

void	output(t_simulation *sim, char *type, int id)
{
	char	*msg;
	int		flag;
	long	ms;
	long	curr;

	flag = 0;
	msg = get_msg(type);
	if (strcmp("take", type) == 0 && sim->config->number_of_coders > 1)
		flag = 1;
	pthread_mutex_lock(&sim->out_mutex);
	if (!sim->log_stopped)
	{
		curr = get_time(NULL);
		ms = curr - get_time(&sim->start_time);
		printf("%ld %d %s\n", ms, id, msg);
		if (flag)
			printf("%ld %d %s\n", ms, id, msg);
		if (strcmp("burn", type) == 0)
			sim->log_stopped = 1;
	}
	pthread_mutex_unlock(&sim->out_mutex);
}

int	completed(t_simulation *sim)
{
	int			i;
	t_coder		*coder;
	t_config	*config;

	i = 0;
	config = sim->config;
	while (i < config->number_of_coders)
	{
		coder = &sim->coders[i];
		if (coder->compiles_done < config->number_of_compiles_required)
			return (0);
		i++;
	}
	return (1);
}

long	get_time(struct timespec *param)
{
	struct timespec	current;
	long			time;

	if (!param)
		clock_gettime(CLOCK_MONOTONIC, &current);
	else
		current = *param;
	time = current.tv_sec * 1000 + current.tv_nsec / 1000000;
	return (time);
}

int	is_active(t_simulation *sim, t_coder *coder)
{
	int	active;
	int	full;

	full = sim->config->number_of_compiles_required;
	pthread_mutex_lock(&sim->scheduler->mutex);
	if (!sim->finished && coder->compiles_done < full)
		active = 1;
	else
		active = 0;
	pthread_mutex_unlock(&sim->scheduler->mutex);
	return (active);
}
