/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 23:12:30 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/11/13 23:12:30 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	comparison(t_simulation *sim, t_request *r1, t_request *r2)
{
	long	r1_measurement;
	long	r2_measurement;

	if (sim->config->scheduler_type == fifo)
	{
		r1_measurement = r1->request_time;
		r2_measurement = r2->request_time;
	}
	else
	{
		r1_measurement = r1->deadline;
		r2_measurement = r2->deadline;
	}
	if (r1_measurement != r2_measurement)
		return (r1_measurement < r2_measurement);
	return (r1->coder_id < r2->coder_id);
}

void	swap(t_request *r1, t_request *r2)
{
	t_request	temp;

	temp = *r1;
	*r1 = *r2;
	*r2 = temp;
}

int	insert(t_simulation *sim, t_request new)
{
	int			i;
	int			parent;
	t_request	*requests;
	t_scheduler	*sch;

	sch = sim->scheduler;
	if (sch->request_count >= sim->config->number_of_coders)
		return (0);
	requests = sch->requests;
	i = sch->request_count;
	requests[i] = new;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (comparison(sim, &requests[i], &requests[parent]) == 0)
			break ;
		swap(&requests[i], &requests[parent]);
		i = parent;
	}
	sch->request_count++;
	return (1);
}

void	pop_helper(t_simulation *sim, int i)
{
	int			child;
	int			left;
	int			right;
	t_request	*requests;

	requests = sim->scheduler->requests;
	while (1)
	{
		left = 2 * i + 1;
		right = 2 * i + 2;
		if (left >= sim->scheduler->request_count)
			break ;
		child = left;
		if (right < sim->scheduler->request_count
			&& comparison(sim, &requests[right], &requests[left]))
			child = right;
		if (!comparison(sim, &requests[child], &requests[i]))
			break ;
		swap(&requests[i], &requests[child]);
		i = child;
	}
}

int	pop(t_simulation *sim, t_request *min)
{
	t_request	*requests;

	if (sim->scheduler->request_count == 0)
		return (0);
	requests = sim->scheduler->requests;
	*min = requests[0];
	requests[0] = requests[sim->scheduler->request_count - 1];
	sim->scheduler->request_count--;
	if (sim->scheduler->request_count > 0)
		pop_helper(sim, 0);
	return (1);
}
