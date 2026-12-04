#ifndef CNET_PRIVATE_H_
#define CNET_PRIVATE_H_

#include <stdint.h>
#include <time.h>

#define CNET_FIELD_ID_(field) _Generic((field), \
    uint8_t: 1, \
    uint16_t: 2, \
    uint32_t: 3, \
    uint64_t: 4 \
)

static inline double _cnet_get_mono_fs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (double)ts.tv_sec + ((double)ts.tv_nsec * 1e-9);
}

static inline void _cnet_xorrand(uint32_t state, uint32_t *xorstate)
{
	if (state==0) {state=1;}
	*xorstate = state;
}

#if defined(__x86_64__) || defined(__i386__)
    #define CNET_ASM_INLINE_YIELD_ "pause"
#elif defined(__aarch64__) || defined(__arm__)
    #define CNET_ASM_INLINE_YIELD_ "yield"
#elif defined(__riscv)
    #define CNET_ASM_INLINE_YIELD_ ".insn i 0x0F, 0, x0, x0, 0x010"
#elif defined(__powerpc__) || defined(__ppc__)
    #define CNET_ASM_INLINE_YIELD_ "or 27,27,27"
#else
    #define CNET_ASM_INLINE_YIELD_ ""
#endif

static inline void _cnet_asm_yield(void) {
    __asm__ __volatile__(CNET_ASM_INLINE_YIELD_ ::: "memory");
}

#if defined(__x86_64__) || defined(__i386__)
    #define CNET_ASM_INLINE_MB_ ""
#elif defined(__aarch64__)
    #define CNET_ASM_INLINE_MB_ "dmb ishst"
#elif defined(__arm__)
    #define CNET_ASM_INLINE_MB_ "dmb"
#elif defined(__riscv)
    #define CNET_ASM_INLINE_MB_ "fence w,w"
#elif defined(__powerpc__) || defined(__ppc__)
    #define CNET_ASM_INLINE_MB_ "lwsync"
#else
    #define CNET_ASM_INLINE_MB_ ""
#endif

static inline void _cnet_asm_mb(void) {
    __asm__ __volatile__(CNET_ASM_INLINE_MB_ ::: "memory");
}

#endif