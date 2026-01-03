/* kernel.c - Main kernel with process management demo */
#include "types.h"
#include "serial.h"
#include "string.h"
#include "memory.h"
#include "process.h"
#include "scheduler.h"
#include "asm_compat.h"

#define MAX_INPUT 128

/* Sample process functions */
void process_a(void)
{
    for (int i = 0; i < 5; i++)
    {
        serial_puts("[Process A] Running iteration ");
        char num = '0' + i;
        serial_putc(num);
        serial_puts("\n");

        /* Simulate some work */
        for (volatile int j = 0; j < 100000; j++)
            ;

        scheduler_yield();
    }
    serial_puts("[Process A] Completed!\n");
    process_exit();
}

void process_b(void)
{
    for (int i = 0; i < 5; i++)
    {
        serial_puts("[Process B] Running iteration ");
        char num = '0' + i;
        serial_putc(num);
        serial_puts("\n");

        /* Simulate some work */
        for (volatile int j = 0; j < 100000; j++)
            ;

        scheduler_yield();
    }
    serial_puts("[Process B] Completed!\n");
    process_exit();
}

void process_c(void)
{
    serial_puts("[Process C] Hello! I'm a short-lived process.\n");

    /* Allocate some heap memory */
    void *mem = heap_alloc(1024, process_get_current_pid());
    if (mem != NULL)
    {
        serial_puts("[Process C] Allocated 1KB of heap memory.\n");
    }

    serial_puts("[Process C] Goodbye!\n");
    process_exit();
}

/* Interactive shell process */
void shell_process(void)
{
    char input[MAX_INPUT];
    int pos;

    serial_puts("\n[Shell] Interactive shell started.\n");
    serial_puts("[Shell] Commands: ps, mem, sched, help, demo, exit\n\n");

    while (1)
    {
        serial_puts("kacchiOS> ");
        pos = 0;

        /* Read input line */
        while (1)
        {
            char c = serial_getc();

            /* Handle Enter key */
            if (c == '\r' || c == '\n')
            {
                input[pos] = '\0';
                serial_puts("\n");
                break;
            }
            /* Handle Backspace */
            else if ((c == '\b' || c == 0x7F) && pos > 0)
            {
                pos--;
                serial_puts("\b \b");
            }
            /* Handle normal characters */
            else if (c >= 32 && c < 127 && pos < MAX_INPUT - 1)
            {
                input[pos++] = c;
                serial_putc(c);
            }
        }

        /* Process commands */
        if (strcmp(input, "ps") == 0)
        {
            process_print_table();
        }
        else if (strcmp(input, "mem") == 0)
        {
            memory_print_status();
        }
        else if (strcmp(input, "sched") == 0)
        {
            scheduler_print_stats();
        }
        else if (strcmp(input, "help") == 0)
        {
            serial_puts("\nAvailable commands:\n");
            serial_puts("  ps     - Show process table\n");
            serial_puts("  mem    - Show memory status\n");
            serial_puts("  sched  - Show scheduler statistics\n");
            serial_puts("  demo   - Run demo processes\n");
            serial_puts("  exit   - Exit shell\n");
            serial_puts("  help   - Show this help\n\n");
        }
        else if (strcmp(input, "demo") == 0)
        {
            serial_puts("\nCreating demo processes...\n");
            process_create("Demo-A", process_a, 1);
            process_create("Demo-B", process_b, 1);
            process_create("Demo-C", process_c, 2);
            process_print_table();
        }
        else if (strcmp(input, "exit") == 0)
        {
            serial_puts("Shell exiting...\n");
            break;
        }
        else if (pos > 0)
        {
            serial_puts("Unknown command: ");
            serial_puts(input);
            serial_puts("\nType 'help' for available commands.\n");
        }
    }

    process_exit();
}

void kmain(void)
{
    /* Initialize hardware */
    serial_init();

    /* Print welcome message */
    serial_puts("\n");
    serial_puts("========================================\n");
    serial_puts("    kacchiOS - Minimal Baremetal OS\n");
    serial_puts("========================================\n");
    serial_puts("Hello from kacchiOS!\n\n");

    /* Initialize subsystems */
    serial_puts("Initializing subsystems...\n\n");

    memory_init();
    process_init();
    scheduler_init();

    serial_puts("\n");
    serial_puts("========================================\n");
    serial_puts("       System Initialization Complete\n");
    serial_puts("========================================\n\n");

    /* Create the shell process */
    int shell_pid = process_create("Shell", shell_process, 10);

    if (shell_pid > 0)
    {
        /* Print initial status */
        process_print_table();
        memory_print_status();

        /* Start the scheduler - this will run the shell */
        scheduler_start();
    }

    /* If scheduler returns or fails, run the null process */
    serial_puts("\n[Kernel] Running null process...\n");
    while (1)
    {
        ASM_HLT();
    }
}