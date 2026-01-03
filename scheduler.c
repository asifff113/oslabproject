/* scheduler.c - Scheduler Implementation with Round Robin Policy */
#include "scheduler.h"
#include "process.h"
#include "memory.h"
#include "serial.h"
#include "asm_compat.h"

/* Global scheduler configuration */
static SchedulerConfig sched_config;

/* Currently running process context (saved here during switch) */
static PCB *current_pcb = NULL;

/* Helper function to print decimal */
static void sched_print_dec(uint32_t num)
{
    char buf[12];
    int i = 10;
    buf[11] = '\0';
    if (num == 0)
    {
        serial_puts("0");
        return;
    }
    while (num > 0 && i >= 0)
    {
        buf[i--] = '0' + (num % 10);
        num /= 10;
    }
    serial_puts(&buf[i + 1]);
}

/* Initialize scheduler */
void scheduler_init(void)
{
    sched_config.policy = SCHED_ROUND_ROBIN;
    sched_config.time_quantum = DEFAULT_TIME_QUANTUM;
    sched_config.current_ticks = 0;
    sched_config.total_switches = 0;
    sched_config.idle_ticks = 0;

    current_pcb = NULL;

    serial_puts("[Scheduler] Initialized with Round Robin policy\n");
    serial_puts("[Scheduler] Time quantum: ");
    sched_print_dec(sched_config.time_quantum);
    serial_puts(" ticks\n");
}

/* Set scheduling policy */
void scheduler_set_policy(SchedulingPolicy policy)
{
    sched_config.policy = policy;
    serial_puts("[Scheduler] Policy changed to: ");
    if (policy == SCHED_ROUND_ROBIN)
    {
        serial_puts("Round Robin\n");
    }
    else
    {
        serial_puts("Priority\n");
    }
}

/* Set time quantum */
void scheduler_set_quantum(uint32_t quantum)
{
    if (quantum > 0)
    {
        sched_config.time_quantum = quantum;
        serial_puts("[Scheduler] Time quantum set to: ");
        sched_print_dec(quantum);
        serial_puts("\n");
    }
}

/* Get scheduling policy */
SchedulingPolicy scheduler_get_policy(void)
{
    return sched_config.policy;
}

/* Get context switch count */
uint32_t scheduler_get_switches(void)
{
    return sched_config.total_switches;
}

/* Select next process based on policy */
static PCB *select_next_process(void)
{
    if (sched_config.policy == SCHED_ROUND_ROBIN)
    {
        /* Round Robin: Just get next ready process */
        return process_get_next_ready();
    }
    else
    {
        /* Priority scheduling: Find highest priority ready process */
        PCB *best = NULL;
        uint32_t highest_priority = 0;

        for (int i = 0; i < MAX_PROCESSES; i++)
        {
            PCB *pcb = process_get_by_pid(i + 1);
            if (pcb != NULL && pcb->state == PROCESS_READY)
            {
                if (best == NULL || pcb->priority > highest_priority)
                {
                    best = pcb;
                    highest_priority = pcb->priority;
                }
            }
        }

        return best;
    }
}

/* Context switch implementation */
void context_switch(PCB *next)
{
    if (next == NULL)
    {
        return;
    }

    PCB *prev = process_get_current();

    if (prev == next)
    {
        /* Same process, no switch needed */
        return;
    }

    serial_puts("[Scheduler] Context switch: ");
    if (prev != NULL)
    {
        serial_puts(prev->name);
        serial_puts(" (PID ");
        sched_print_dec(prev->pid);
        serial_puts(")");
    }
    else
    {
        serial_puts("(none)");
    }
    serial_puts(" -> ");
    serial_puts(next->name);
    serial_puts(" (PID ");
    sched_print_dec(next->pid);
    serial_puts(")\n");

    sched_config.total_switches++;

    /* Save current process context */
    if (prev != NULL && prev->state == PROCESS_CURRENT)
    {
        prev->state = PROCESS_READY;

        /* Save register context using inline assembly */
        SAVE_CONTEXT(prev->context);
    }

    /* Update current process */
    process_set_current(next->pid);
    next->state = PROCESS_CURRENT;
    next->time_slice = sched_config.time_quantum;
    current_pcb = next;

    /* Restore next process context and jump to it */
    RESTORE_CONTEXT_AND_JUMP(next->context);
}

/* Main scheduling function */
void schedule(void)
{
    PCB *next = select_next_process();

    if (next != NULL)
    {
        context_switch(next);
    }
    else
    {
        /* No ready processes - idle */
        sched_config.idle_ticks++;
    }
}

/* Called on timer tick or when process yields */
void scheduler_tick(void)
{
    sched_config.current_ticks++;

    PCB *current = process_get_current();
    if (current != NULL)
    {
        current->total_runtime++;

        if (current->time_slice > 0)
        {
            current->time_slice--;
        }

        /* Time slice expired - reschedule */
        if (current->time_slice == 0)
        {
            schedule();
        }
    }
    else
    {
        /* No current process - try to schedule one */
        schedule();
    }
}

/* Yield CPU voluntarily */
void scheduler_yield(void)
{
    serial_puts("[Scheduler] Process yielding CPU\n");

    PCB *current = process_get_current();
    if (current != NULL)
    {
        current->time_slice = 0; /* Reset time slice */
    }

    schedule();
}

/* Start the scheduler */
void scheduler_start(void)
{
    serial_puts("[Scheduler] Starting scheduler\n");

    PCB *first = select_next_process();

    if (first != NULL)
    {
        serial_puts("[Scheduler] Starting first process: ");
        serial_puts(first->name);
        serial_puts("\n");

        process_set_current(first->pid);
        first->state = PROCESS_CURRENT;
        first->time_slice = sched_config.time_quantum;
        current_pcb = first;

        /* Jump to the first process */
        JUMP_TO_PROCESS(first->context.esp, first->context.ebp, first->context.eip);
    }
    else
    {
        serial_puts("[Scheduler] No processes to run!\n");
    }
}

/* Print scheduler statistics */
void scheduler_print_stats(void)
{
    serial_puts("\n=== Scheduler Stats ===\n");

    serial_puts("Policy: ");
    if (sched_config.policy == SCHED_ROUND_ROBIN)
    {
        serial_puts("Round Robin\n");
    }
    else
    {
        serial_puts("Priority\n");
    }

    serial_puts("Time quantum: ");
    sched_print_dec(sched_config.time_quantum);
    serial_puts(" ticks\n");

    serial_puts("Total ticks: ");
    sched_print_dec(sched_config.current_ticks);
    serial_puts("\n");

    serial_puts("Context switches: ");
    sched_print_dec(sched_config.total_switches);
    serial_puts("\n");

    serial_puts("Idle ticks: ");
    sched_print_dec(sched_config.idle_ticks);
    serial_puts("\n");

    serial_puts("=======================\n\n");
}
