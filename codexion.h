/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   includes.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gbaghsar <gbaghsar@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/24 23:58:27 by gbaghsar          #+#    #+#             */
/*   Updated: 2026/10/24 23:58:27 by gbaghsar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>
# include <string.h>
# include <pthread.h>
# include <time.h>
# include <limits.h> 

typedef enum e_scheduler_type
{
	fifo,
	edf
}	t_scheduler_type;

typedef struct s_config
{
	int					number_of_coders;
	int					time_to_burnout;
	int					time_to_compile;
	int					time_to_debug;
	int					time_to_refactor;
	int					number_of_compiles_required;
	int					dongle_cooldown;
	t_scheduler_type	scheduler_type;
}	t_config;

typedef struct s_request
{
	int		coder_id;
	long	request_time;
	long	deadline;
}	t_request;

typedef struct s_scheduler
{
	t_request		*requests;
	int				request_count;
	t_request		*deferred_reqs;
	int				deferred_count;
	pthread_mutex_t	mutex;
	pthread_cond_t	grant;
	pthread_cond_t	orchestrator;
}	t_scheduler;

typedef struct s_dongle
{
	int				id;
	long			cooldown_until;
	pthread_mutex_t	mutex;
	int				available;
}	t_dongle;

typedef struct s_coder
{
	int			id;
	t_dongle	*left;
	t_dongle	*right;
	pthread_t	thread;
	int			compiles_done;
	long		last_comp;
	int			has_dongles;
}	t_coder;

typedef struct s_thread_params	t_thread_params;

typedef struct s_simulation
{
	t_config			*config;
	t_dongle			*dongles;
	t_coder				*coders;
	int					dongles_initialized;
	struct timespec		start_time;
	t_scheduler			*scheduler;
	int					finished;
	pthread_t			monitor_thread;
	pthread_t			scheduler_thread;
	pthread_mutex_t		out_mutex;
	t_thread_params		*params;
	int					log_stopped;
	int					coders_init;
	int					dongles_init;
	int					scheduler_init;
	int					program_init;
}	t_simulation;

typedef struct s_thread_params
{
	t_simulation	*sim;
	int				i;
}	t_thread_params;

t_config		*parser(char **argv);
long			get_time(struct timespec *param);
void			output(t_simulation *sim, char *type, int id, long curr);
t_simulation	*initialize_program(t_simulation *sim);
int				pop(t_simulation *sim, t_request *min);
int				insert(t_simulation *sim, t_request new);
int				initialize_threads(t_simulation *sim);
void			wait_scheduler(t_simulation *sim);
void			*coder_thread(void	*params);
int				malloc_check(void *arr);
void			*monitor_thread(void	*simulation);
int				blocked_by_earlier(
					t_simulation *sim, t_request req, int count);
void			*scheduler_thread(void *simulation);
void			lock_dongles(t_coder *coder);
void			unlock_dongles(t_coder *coder);
long			compute_deadline(t_coder *coder, t_simulation *sim);
void			wake_all(t_scheduler *sch);
int				work(t_simulation *sim, long ms);
int				completed(t_simulation *sim);
int				is_active(t_simulation *sim, t_coder *coder);
int				delays(t_simulation *sim, t_request *request);

#endif
