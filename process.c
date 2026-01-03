/* process.c - Process Manager Implementation */
#include "process.h"
#include "memory.h"
#include "serial.h"
#include "string.h"
#include "asm_compat.h"

/* Global process table */
static ProcessTable proc_table;

/* Helper function to print decimal */
static void proc_print_dec(uint32_t num)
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

/* Convert state to string */
const char *process_state_to_string(ProcessState state)
{
    switch (state)
    {
    case PROCESS_TERMINATED:
        return "TERMINATED";
    case PROCESS_READY:
        return "READY";
    case PROCESS_CURRENT:
        return "CURRENT";
    default:
        return "UNKNOWN";
    }
}

/* Initialize process manager */
void process_init(void)
{
    memset(&proc_table, 0, sizeof(ProcessTable));
    proc_table.next_pid = 1; /* PIDs start from 1 */
    proc_table.current_pid = 0;
    proc_table.process_count = 0;

    serial_puts("[Process] Process manager initialized\n");
    serial_puts("[Process] Max processes: ");
    proc_print_dec(MAX_PROCESSES);
    serial_puts("\n");
}

/* Create a new process */
int process_create(const char *name, void (*entry_point)(void), uint32_t priority)
{
    /* Find a free slot in the process table */
    int slot = -1;
    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        if (proc_table.processes[i].state == PROCESS_TERMINATED &&
            proc_table.processes[i].pid == 0)
        {
            slot = i;
            break;
        }
    }

    /* Check for terminated processes we can reuse */
    if (slot == -1)
    {
        for (int i = 0; i < MAX_PROCESSES; i++)
        {
            if (proc_table.processes[i].state == PROCESS_TERMINATED)
            {
                slot = i;
                break;
            }
        }
    }

    if (slot == -1)
    {
        serial_puts("[Process] ERROR: Process table full!\n");
        return -1;
    }

    /* Allocate stack for the new process */
    uint32_t pid = proc_table.next_pid++;
    uint32_t stack_top = stack_alloc(pid);

    if (stack_top == 0)
    {
        serial_puts("[Process] ERROR: Failed to allocate stack!\n");
        return -1;
    }

    /* Initialize PCB */
    PCB *pcb = &proc_table.processes[slot];
    pcb->pid = pid;
    pcb->state = PROCESS_READY;
    pcb->entry_point = entry_point;
    pcb->stack_top = stack_top;
    pcb->stack_base = stack_top - STACK_SIZE;
    pcb->priority = priority;
    pcb->time_slice = 10; /* Default time quantum */
    pcb->total_runtime = 0;

    /* Copy process name */
    int len = 0;
    while (name[len] && len < 31)
    {
        pcb->name[len] = name[len];
        len++;
    }
    pcb->name[len] = '\0';

    /* Initialize context */
    memset(&pcb->context, 0, sizeof(CPUContext));
    pcb->context.esp = stack_top;
    pcb->context.ebp = stack_top;
    pcb->context.eip = (uint32_t)entry_point;
    pcb->context.eflags = 0x202; /* IF flag enabled */

    /* Setup initial stack frame for context switch */
    uint32_t *stack = (uint32_t *)stack_top;

    /* Push a dummy return address (process_exit) - will be called when function returns */
    stack--;
    *stack = (uint32_t)process_exit;

    /* Update ESP to reflect the pushed return address */
    pcb->context.esp = (uint32_t)stack;

    proc_table.process_count++;

    serial_puts("[Process] Created process '");
    serial_puts(name);
    serial_puts("' with PID ");
    proc_print_dec(pid);
    serial_puts("\n");

    return pid;
}

/* Terminate a process */
void process_terminate(uint32_t pid)
{
    PCB *pcb = process_get_by_pid(pid);

    if (pcb == NULL)
    {
        serial_puts("[Process] ERROR: Invalid PID for termination\n");
        return;
    }

    if (pcb->state == PROCESS_TERMINATED)
    {
        serial_puts("[Process] WARNING: Process already terminated\n");
        return;
    }

    serial_puts("[Process] Terminating process '");
    serial_puts(pcb->name);
    serial_puts("' (PID ");
    proc_print_dec(pid);
    serial_puts(")\n");

    /* Change state to terminated */
    pcb->state = PROCESS_TERMINATED;

    /* Free process memory */
    memory_free_process(pid);

    /* If this was the current process, clear current_pid */
    if (proc_table.current_pid == pid)
    {
        proc_table.current_pid = 0;
    }

    proc_table.process_count--;
}

/* Current process exits */
void process_exit(void)
{
    if (proc_table.current_pid != 0)
    {
        process_terminate(proc_table.current_pid);
    }

    /* Loop forever - scheduler will switch to another process */
    while (1)
    {
        ASM_HLT();
    }
}

/* Set process state */
void process_set_state(uint32_t pid, ProcessState state)
{
    PCB *pcb = process_get_by_pid(pid);
    if (pcb != NULL && pcb->state != PROCESS_TERMINATED)
    {
        ProcessState old_state = pcb->state;
        pcb->state = state;

        serial_puts("[Process] PID ");
        proc_print_dec(pid);
        serial_puts(" state: ");
        serial_puts(process_state_to_string(old_state));
        serial_puts(" -> ");
        serial_puts(process_state_to_string(state));
        serial_puts("\n");
    }
}

/* Get process state */
ProcessState process_get_state(uint32_t pid)
{
    PCB *pcb = process_get_by_pid(pid);
    if (pcb != NULL)
    {
        return pcb->state;
    }
    return PROCESS_TERMINATED;
}

/* Get current process */
PCB *process_get_current(void)
{
    return process_get_by_pid(proc_table.current_pid);
}

/* Get process by PID */
PCB *process_get_by_pid(uint32_t pid)
{
    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        if (proc_table.processes[i].pid == pid)
        {
            return &proc_table.processes[i];
        }
    }
    return NULL;
}

/* Get current PID */
uint32_t process_get_current_pid(void)
{
    return proc_table.current_pid;
}

/* Get next ready process (Round Robin) */
PCB *process_get_next_ready(void)
{
    int start = 0;

    /* Find current process index */
    if (proc_table.current_pid != 0)
    {
        for (int i = 0; i < MAX_PROCESSES; i++)
        {
            if (proc_table.processes[i].pid == proc_table.current_pid)
            {
                start = (i + 1) % MAX_PROCESSES;
                break;
            }
        }
    }

    /* Look for next ready process starting from after current */
    for (int count = 0; count < MAX_PROCESSES; count++)
    {
        int idx = (start + count) % MAX_PROCESSES;
        if (proc_table.processes[idx].state == PROCESS_READY)
        {
            return &proc_table.processes[idx];
        }
    }

    return NULL;
}

/* Set current process */
void process_set_current(uint32_t pid)
{
    /* Set old current to ready */
    if (proc_table.current_pid != 0)
    {
        PCB *old = process_get_by_pid(proc_table.current_pid);
        if (old != NULL && old->state == PROCESS_CURRENT)
        {
            old->state = PROCESS_READY;
        }
    }

    /* Set new current */
    proc_table.current_pid = pid;
    PCB *pcb = process_get_by_pid(pid);
    if (pcb != NULL)
    {
        pcb->state = PROCESS_CURRENT;
    }
}

/* Count ready processes */
uint32_t process_count_ready(void)
{
    uint32_t count = 0;
    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        if (proc_table.processes[i].state == PROCESS_READY)
        {
            count++;
        }
    }
    return count;
}

/* Count total active processes */
uint32_t process_count_total(void)
{
    return proc_table.process_count;
}

/* Print process table */
void process_print_table(void)
{
    serial_puts("\n=== Process Table ===\n");
    serial_puts("PID  State       Name\n");
    serial_puts("---  ----------  ----------------\n");

    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        PCB *pcb = &proc_table.processes[i];
        if (pcb->pid != 0)
        {
            /* Print PID */
            if (pcb->pid < 10)
                serial_puts(" ");
            proc_print_dec(pcb->pid);
            serial_puts("   ");

            /* Print state */
            serial_puts(process_state_to_string(pcb->state));

            /* Padding for alignment */
            int state_len = strlen(process_state_to_string(pcb->state));
            for (int j = state_len; j < 12; j++)
                serial_puts(" ");

            /* Print name */
            serial_puts(pcb->name);

            /* Mark current process */
            if (pcb->pid == proc_table.current_pid)
            {
                serial_puts(" <--");
            }

            serial_puts("\n");
        }
    }

    serial_puts("=====================\n");
    serial_puts("Total processes: ");
    proc_print_dec(proc_table.process_count);
    serial_puts(", Ready: ");
    proc_print_dec(process_count_ready());
    serial_puts("\n\n");
}
