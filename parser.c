/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/24 23:58:34 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/10/24 23:58:34 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	is_digit(char c)
{
	if (c >= '0' && c <= '9')
		return (1);
	return (0);
}

int	is_valid(char *arg)
{
	int		i;
	long	result;

	i = 0;
	result = 0;
	while (is_digit(arg[i]) && result <= INT_MAX)
	{
		result = result * 10 + (arg[i] - '0');
		i++;
	}
	if (i == 0 || result > INT_MAX || arg[i])
	{
		printf("Invalid Number: %s\n", arg);
		return (-1);
	}
	if (!arg)
		return (-1);
	if (arg[0] == '-')
	{
		printf("Negative values are not allowed. Caught %s\n", arg);
		return (-1);
	}
	return ((int)result);
}

t_config	*scheduler_parser(char **argv, t_config *config)
{
	if (!strcmp(argv[8], "fifo"))
		config->scheduler_type = fifo;
	else
	{
		if (!strcmp(argv[8], "edf"))
			config->scheduler_type = edf;
		else
		{
			printf("Scheduler parameter accepts 'fifo' "
				"or 'edf'. Caught %s\n", argv[8]);
			free(config);
			return (NULL);
		}
	}
	return (config);
}

int	coder_non_zero(t_config *config, int arg)
{
	if (arg < 1)
	{
		printf("Number of Coders must be greater than 0\n");
		free(config);
		return (0);
	}
	config->number_of_coders = arg;
	return (1);
}

t_config	*parser(char **argv)
{
	t_config	*config;
	int			integers[7];
	int			i;

	i = 0;
	while (i < 7)
	{
		integers[i] = is_valid(argv[i + 1]);
		if (integers[i] == -1)
			return (NULL);
		i++;
	}
	config = malloc(sizeof(t_config));
	if (!malloc_check(config))
		return (NULL);
	if (!coder_non_zero(config, integers[0]))
		return (NULL);
	config->time_to_burnout = integers[1];
	config->time_to_compile = integers[2];
	config->time_to_debug = integers[3];
	config->time_to_refactor = integers[4];
	config->number_of_compiles_required = integers[5];
	config->dongle_cooldown = integers[6];
	return (scheduler_parser(argv, config));
}
