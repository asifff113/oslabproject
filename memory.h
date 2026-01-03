/* memory.h - Memory Manager Interface */
#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

/* Memory configuration */
#define HEAP_START 0x200000  /* Start at 2MB mark */
#define HEAP_SIZE 0x400000   /* 4MB heap */
#define STACK_SIZE 4096      /* 4KB stack per process */
#define HEAP_BLOCK_SIZE 4096 /* 4KB heap blocks */

#define MAX_HEAP_BLOCKS 256 /* Maximum number of heap blocks */
#define MAX_STACK_BLOCKS 32 /* Maximum number of stack blocks */

/* Memory block status */
#define BLOCK_FREE 0
#define BLOCK_USED 1

/* Memory block structure for tracking allocations */
typedef struct
{
    uint32_t start; /* Start address of the block */
    uint32_t size;  /* Size of the block */
    uint8_t status; /* BLOCK_FREE or BLOCK_USED */
    uint32_t pid;   /* Process ID that owns this block (0 if free) */
} MemoryBlock;

/* Memory manager state */
typedef struct
{
    MemoryBlock heap_blocks[MAX_HEAP_BLOCKS];
    MemoryBlock stack_blocks[MAX_STACK_BLOCKS];
    uint32_t heap_start;
    uint32_t stack_start;
    uint32_t total_heap_allocated;
    uint32_t total_stack_allocated;
    uint32_t heap_block_count;
    uint32_t stack_block_count;
} MemoryManager;

/* Initialize memory manager */
void memory_init(void);

/* Stack allocation for processes */
uint32_t stack_alloc(uint32_t pid);
void stack_free(uint32_t pid);

/* Heap allocation */
void *heap_alloc(uint32_t size, uint32_t pid);
void heap_free(void *ptr);

/* Free all memory owned by a process */
void memory_free_process(uint32_t pid);

/* Utility functions */
uint32_t memory_get_free_heap(void);
uint32_t memory_get_free_stack_slots(void);
void memory_print_status(void);

/* Memory copy and set utilities */
void *memset(void *dest, int val, size_t count);
void *memcpy(void *dest, const void *src, size_t count);

#endif
