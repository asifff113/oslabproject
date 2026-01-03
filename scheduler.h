/* scheduler.h - Scheduler Interface */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "types.h"
#include "process.h"

/* Scheduling policies */
typedef enum
{
    SCHED_ROUND_ROBIN = 0,
    SCHED_PRIORITY = 1
} SchedulingPolicy;

/* Time quantum (in scheduler ticks) */
#define DEFAULT_TIME_QUANTUM 10

/* Scheduler configuration */
typedef struct
{
    SchedulingPolicy policy;
    uint32_t time_quantum;
    uint32_t current_ticks;
    uint32_t total_switches;
    uint32_t idle_ticks;
} SchedulerConfig;

/* Initialize scheduler */
void scheduler_init(void);

/* Set scheduling policy */
void scheduler_set_policy(SchedulingPolicy policy);

/* Set time quantum */
void scheduler_set_quantum(uint32_t quantum);

/* Main scheduling function - selects next process */
void schedule(void);

/* Context switch to a specific process */
void context_switch(PCB *next);

/* Called by timer interrupt or yield */
void scheduler_tick(void);

/* Yield CPU voluntarily */
void scheduler_yield(void);

/* Start the scheduler (runs first process) */
void scheduler_start(void);

/* Print scheduler statistics */
void scheduler_print_stats(void);

/* Get scheduler info */
uint32_t scheduler_get_switches(void);
SchedulingPolicy scheduler_get_policy(void);

#endif
