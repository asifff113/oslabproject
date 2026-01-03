/* asm_compat.h - Inline assembly compatibility for VS Code IntelliSense */
#ifndef ASM_COMPAT_H
#define ASM_COMPAT_H

/*
 * This header provides compatibility for GCC inline assembly when using
 * VS Code IntelliSense. The actual assembly will work correctly when
 * compiled with GCC.
 *
 * __VSCODE_INTELLISENSE__ is defined by us to detect VS Code parsing.
 * We use __CDT_PARSER__ which some parsers define, or check for common
 * non-GCC indicators.
 */

#if defined(__CDT_PARSER__) || (defined(__clang__) && !defined(__GNUC__)) || defined(_MSC_VER)
/* IntelliSense/non-GCC mode: stub out assembly */
#define ASM_VOLATILE(x) \
    do                  \
    {                   \
    } while (0)
#define ASM_HLT() \
    do            \
    {             \
    } while (0)
#define SAVE_CONTEXT(ctx)
#define RESTORE_CONTEXT_AND_JUMP(ctx)
#define JUMP_TO_PROCESS(esp, ebp, eip)

#else
/* GCC mode: use real inline assembly */
#define ASM_VOLATILE(x) asm volatile(x)
#define ASM_HLT() asm volatile("hlt")

#define SAVE_CONTEXT(ctx)  \
    asm volatile(          \
        "mov %%eax, %0\n"  \
        "mov %%ebx, %1\n"  \
        "mov %%ecx, %2\n"  \
        "mov %%edx, %3\n"  \
        "mov %%esi, %4\n"  \
        "mov %%edi, %5\n"  \
        "mov %%ebp, %6\n"  \
        "mov %%esp, %7\n"  \
        : "=m"((ctx).eax), \
          "=m"((ctx).ebx), \
          "=m"((ctx).ecx), \
          "=m"((ctx).edx), \
          "=m"((ctx).esi), \
          "=m"((ctx).edi), \
          "=m"((ctx).ebp), \
          "=m"((ctx).esp)  \
        :                  \
        : "memory")

#define RESTORE_CONTEXT_AND_JUMP(ctx) \
    asm volatile(                     \
        "mov %0, %%eax\n"             \
        "mov %1, %%ebx\n"             \
        "mov %2, %%ecx\n"             \
        "mov %3, %%edx\n"             \
        "mov %4, %%esi\n"             \
        "mov %5, %%edi\n"             \
        "mov %6, %%ebp\n"             \
        "mov %7, %%esp\n"             \
        "jmp *%8\n"                   \
        :                             \
        : "m"((ctx).eax),             \
          "m"((ctx).ebx),             \
          "m"((ctx).ecx),             \
          "m"((ctx).edx),             \
          "m"((ctx).esi),             \
          "m"((ctx).edi),             \
          "m"((ctx).ebp),             \
          "m"((ctx).esp),             \
          "m"((ctx).eip)              \
        : "memory")

#define JUMP_TO_PROCESS(esp_val, ebp_val, eip_val) \
    asm volatile(                                  \
        "mov %0, %%esp\n"                          \
        "mov %1, %%ebp\n"                          \
        "jmp *%2\n"                                \
        :                                          \
        : "m"(esp_val),                            \
          "m"(ebp_val),                            \
          "m"(eip_val)                             \
        : "memory")

#endif

#endif /* ASM_COMPAT_H */
