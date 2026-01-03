/* memory.c - Memory Manager Implementation */
#include "memory.h"
#include "serial.h"
#include "string.h"

/* Global memory manager instance */
static MemoryManager mem_manager;

/* External symbol from linker script */
extern uint32_t __kernel_end;

/* Helper function to print hex */
static void print_hex(uint32_t num)
{
    char hex_chars[] = "0123456789ABCDEF";
    char buf[11];
    buf[0] = '0';
    buf[1] = 'x';
    for (int i = 9; i >= 2; i--)
    {
        buf[i] = hex_chars[num & 0xF];
        num >>= 4;
    }
    buf[10] = '\0';
    serial_puts(buf);
}

/* Helper function to print decimal */
static void print_dec(uint32_t num)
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

/* Memory utilities */
void *memset(void *dest, int val, size_t count)
{
    uint8_t *d = (uint8_t *)dest;
    while (count--)
    {
        *d++ = (uint8_t)val;
    }
    return dest;
}

void *memcpy(void *dest, const void *src, size_t count)
{
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;
    while (count--)
    {
        *d++ = *s++;
    }
    return dest;
}

/* Initialize memory manager */
void memory_init(void)
{
    /* Clear all memory blocks */
    memset(&mem_manager, 0, sizeof(MemoryManager));

    /* Set heap start after kernel end, aligned to 4KB */
    mem_manager.heap_start = (((uint32_t)&__kernel_end) + 0xFFF) & ~0xFFF;

    /* Stack area starts after heap */
    mem_manager.stack_start = mem_manager.heap_start + HEAP_SIZE;

    /* Initialize heap blocks - mark all as free */
    for (int i = 0; i < MAX_HEAP_BLOCKS; i++)
    {
        mem_manager.heap_blocks[i].start = mem_manager.heap_start + (i * HEAP_BLOCK_SIZE);
        mem_manager.heap_blocks[i].size = HEAP_BLOCK_SIZE;
        mem_manager.heap_blocks[i].status = BLOCK_FREE;
        mem_manager.heap_blocks[i].pid = 0;
    }

    /* Initialize stack blocks */
    for (int i = 0; i < MAX_STACK_BLOCKS; i++)
    {
        mem_manager.stack_blocks[i].start = mem_manager.stack_start + (i * STACK_SIZE);
        mem_manager.stack_blocks[i].size = STACK_SIZE;
        mem_manager.stack_blocks[i].status = BLOCK_FREE;
        mem_manager.stack_blocks[i].pid = 0;
    }

    mem_manager.heap_block_count = MAX_HEAP_BLOCKS;
    mem_manager.stack_block_count = MAX_STACK_BLOCKS;

    serial_puts("[Memory] Memory manager initialized\n");
    serial_puts("[Memory] Heap start: ");
    print_hex(mem_manager.heap_start);
    serial_puts(", size: ");
    print_dec(HEAP_SIZE / 1024);
    serial_puts(" KB\n");
    serial_puts("[Memory] Stack start: ");
    print_hex(mem_manager.stack_start);
    serial_puts(", slots: ");
    print_dec(MAX_STACK_BLOCKS);
    serial_puts("\n");
}

/* Allocate stack for a process */
uint32_t stack_alloc(uint32_t pid)
{
    for (int i = 0; i < MAX_STACK_BLOCKS; i++)
    {
        if (mem_manager.stack_blocks[i].status == BLOCK_FREE)
        {
            mem_manager.stack_blocks[i].status = BLOCK_USED;
            mem_manager.stack_blocks[i].pid = pid;
            mem_manager.total_stack_allocated += STACK_SIZE;

            /* Return top of stack (stack grows downward) */
            uint32_t stack_top = mem_manager.stack_blocks[i].start + STACK_SIZE;

            serial_puts("[Memory] Stack allocated for PID ");
            print_dec(pid);
            serial_puts(" at ");
            print_hex(stack_top);
            serial_puts("\n");

            return stack_top;
        }
    }

    serial_puts("[Memory] ERROR: No free stack slots!\n");
    return 0;
}

/* Free stack for a process */
void stack_free(uint32_t pid)
{
    for (int i = 0; i < MAX_STACK_BLOCKS; i++)
    {
        if (mem_manager.stack_blocks[i].pid == pid &&
            mem_manager.stack_blocks[i].status == BLOCK_USED)
        {
            mem_manager.stack_blocks[i].status = BLOCK_FREE;
            mem_manager.stack_blocks[i].pid = 0;
            mem_manager.total_stack_allocated -= STACK_SIZE;

            serial_puts("[Memory] Stack freed for PID ");
            print_dec(pid);
            serial_puts("\n");
            return;
        }
    }
}

/* Allocate heap memory - First Fit algorithm */
void *heap_alloc(uint32_t size, uint32_t pid)
{
    if (size == 0)
        return NULL;

    /* Round up to block size */
    uint32_t blocks_needed = (size + HEAP_BLOCK_SIZE - 1) / HEAP_BLOCK_SIZE;

    /* Find consecutive free blocks (First Fit) */
    for (int i = 0; i <= MAX_HEAP_BLOCKS - (int)blocks_needed; i++)
    {
        int found = 1;
        for (uint32_t j = 0; j < blocks_needed; j++)
        {
            if (mem_manager.heap_blocks[i + j].status != BLOCK_FREE)
            {
                found = 0;
                break;
            }
        }

        if (found)
        {
            /* Allocate the blocks */
            for (uint32_t j = 0; j < blocks_needed; j++)
            {
                mem_manager.heap_blocks[i + j].status = BLOCK_USED;
                mem_manager.heap_blocks[i + j].pid = pid;
            }
            mem_manager.total_heap_allocated += blocks_needed * HEAP_BLOCK_SIZE;

            serial_puts("[Memory] Heap allocated ");
            print_dec(blocks_needed * HEAP_BLOCK_SIZE);
            serial_puts(" bytes for PID ");
            print_dec(pid);
            serial_puts(" at ");
            print_hex(mem_manager.heap_blocks[i].start);
            serial_puts("\n");

            return (void *)mem_manager.heap_blocks[i].start;
        }
    }

    serial_puts("[Memory] ERROR: Not enough heap memory!\n");
    return NULL;
}

/* Free heap memory */
void heap_free(void *ptr)
{
    if (ptr == NULL)
        return;

    uint32_t addr = (uint32_t)ptr;
    uint32_t pid = 0;
    int freed = 0;

    for (int i = 0; i < MAX_HEAP_BLOCKS; i++)
    {
        if (mem_manager.heap_blocks[i].start == addr &&
            mem_manager.heap_blocks[i].status == BLOCK_USED)
        {
            pid = mem_manager.heap_blocks[i].pid;

            /* Free all consecutive blocks with the same PID starting from this address */
            for (int j = i; j < MAX_HEAP_BLOCKS; j++)
            {
                if (mem_manager.heap_blocks[j].status == BLOCK_USED &&
                    mem_manager.heap_blocks[j].pid == pid)
                {
                    mem_manager.heap_blocks[j].status = BLOCK_FREE;
                    mem_manager.heap_blocks[j].pid = 0;
                    mem_manager.total_heap_allocated -= HEAP_BLOCK_SIZE;
                    freed++;
                }
                else if (j > i)
                {
                    break;
                }
            }
            break;
        }
    }

    if (freed > 0)
    {
        serial_puts("[Memory] Heap freed ");
        print_dec(freed * HEAP_BLOCK_SIZE);
        serial_puts(" bytes at ");
        print_hex(addr);
        serial_puts("\n");
    }
}

/* Free all memory owned by a process */
void memory_free_process(uint32_t pid)
{
    serial_puts("[Memory] Freeing all memory for PID ");
    print_dec(pid);
    serial_puts("\n");

    /* Free stack */
    stack_free(pid);

    /* Free all heap blocks */
    for (int i = 0; i < MAX_HEAP_BLOCKS; i++)
    {
        if (mem_manager.heap_blocks[i].pid == pid &&
            mem_manager.heap_blocks[i].status == BLOCK_USED)
        {
            mem_manager.heap_blocks[i].status = BLOCK_FREE;
            mem_manager.heap_blocks[i].pid = 0;
            mem_manager.total_heap_allocated -= HEAP_BLOCK_SIZE;
        }
    }
}

/* Get free heap memory */
uint32_t memory_get_free_heap(void)
{
    uint32_t free_blocks = 0;
    for (int i = 0; i < MAX_HEAP_BLOCKS; i++)
    {
        if (mem_manager.heap_blocks[i].status == BLOCK_FREE)
        {
            free_blocks++;
        }
    }
    return free_blocks * HEAP_BLOCK_SIZE;
}

/* Get number of free stack slots */
uint32_t memory_get_free_stack_slots(void)
{
    uint32_t free_slots = 0;
    for (int i = 0; i < MAX_STACK_BLOCKS; i++)
    {
        if (mem_manager.stack_blocks[i].status == BLOCK_FREE)
        {
            free_slots++;
        }
    }
    return free_slots;
}

/* Print memory status */
void memory_print_status(void)
{
    serial_puts("\n=== Memory Status ===\n");

    serial_puts("Heap: ");
    print_dec(mem_manager.total_heap_allocated / 1024);
    serial_puts(" KB used, ");
    print_dec(memory_get_free_heap() / 1024);
    serial_puts(" KB free\n");

    serial_puts("Stack: ");
    print_dec(MAX_STACK_BLOCKS - memory_get_free_stack_slots());
    serial_puts(" slots used, ");
    print_dec(memory_get_free_stack_slots());
    serial_puts(" slots free\n");

    serial_puts("=====================\n\n");
}
