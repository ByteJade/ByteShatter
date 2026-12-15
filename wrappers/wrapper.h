#ifdef __aarch64__
#define WRAPPED_RET(ret) \
    __asm__ __volatile__ ( \
        "mov x8, %0\n" \
        : : "r"(ret) \
        : "memory" \
    )
#define WRAP_VOID_FUNC(func) \
    void my_##func() { __asm__ __volatile__( "b " #func "\n" ); }
#define WRAP_FUNC(func) \
    void my_##func() { \
        __asm__ __volatile__( \
            "stp x30, x29, [sp, #-16]!\n" \
            "bl " #func "\n" \
            "ldp x30, x29, [sp], #16\n" \
            "mov x8, x0\n" \
        ); \
    }
#define WRAP_MED_FUNC(func) \
    void my_##func() { \
        __asm__ __volatile__( \
            "stp x30, x29, [sp, #-16]!\n" \
            "ldp x6, x7, [sp]\n" \
            "bl " #func "\n" \
            "ldp x30, x29, [sp], #16\n" \
            "mov x8, x0\n" \
        ); \
    }
#define WRAP_BIG_FUNC(func) \
    void my_##func() { \
        __asm__ __volatile__( \
            "mov x24, x30\n" \
            "ldp x25, x26, [sp]\n" \
            "ldp x6, x7, [sp], #16\n" \
            "bl " #func "\n" \
            "stp x25, x26, [sp, #-16]!\n" \
            "mov x30, x24\n" \
            "mov x8, x0\n" \
        ); \
    }
#else
#define WRAPPED_RET(ret) __asm__ __volatile__("nop\n")
#define JUMP(func) \
    __attribute__((naked)) \
    void my_##func() { \
        __asm__ __volatile__("jmp " #func); \
    }

#define WRAP_VOID_FUNC(func) JUMP(func)
#define WRAP_FUNC(func)      JUMP(func)
#define WRAP_MED_FUNC(func)  JUMP(func)
#define WRAP_BIG_FUNC(func)  JUMP(func)
#endif