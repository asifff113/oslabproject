/* process.h - Process Manager Interface */
#ifndef PROCESS_H
#define PROCESS_H

#include "types.h"

/* Maximum number of processes */
#define MAX_PROCESSES 16

/* Process states */
typedef enum
{
    PROCESS_TERMINATED = 0,
    PROCESS_READY = 1,
    PROCESS_CURRENT = 2
} ProcessState;

/* CPU context saved during context switch */
typedef struct
{
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t esi;
    uint32_t edi;
    uint32_t ebp;
    uint32_t esp;
    uint32_t eip;
    uint32_t eflags;
} CPUContext;

/* Process Control Block (PCB) */
typedef struct
{
    uint32_t pid;              /* Process ID */
    ProcessState state;        /* Current state */
    CPUContext context;        /* Saved CPU context */
    uint32_t stack_top;        /* Top of stack */
    uint32_t stack_base;       /* Base of stack (for bounds checking) */
    void (*entry_point)(void); /* Function to execute */
    char name[32];             /* Process name */
    uint32_t priority;         /* Process priority (for future use) */
    uint32_t time_slice;       /* Remaining time slice */
    uint32_t total_runtime;    /* Total CPU time used */
} PCB;

/* Process table structure */
typedef struct
{
    PCB processes[MAX_PROCESSES];
    uint32_t process_count;
    uint32_t current_pid;
    uint32_t next_pid;
} ProcessTable;

/* Initialize process manager */
void process_init(void);

/* Process creation and termination */
int process_create(const char *name, void (*entry_point)(void), uint32_t priority);
void process_terminate(uint32_t pid);
void process_exit(void); /* Current process exits */

/* State transitions */
void process_set_state(uint32_t pid, ProcessState state);
ProcessState process_get_state(uint32_t pid);

/* Get process information */
PCB *process_get_current(void);
PCB *process_get_by_pid(uint32_t pid);
uint32_t process_get_current_pid(void);

/* Utility functions */
void process_print_table(void);
uint32_t process_count_ready(void);
uint32_t process_count_total(void);
const char *process_state_to_string(ProcessState state);

/* Get next ready process (used by scheduler) */
PCB *process_get_next_ready(void);

/* Set current process (used by scheduler) */
void process_set_current(uint32_t pid);

#endif
