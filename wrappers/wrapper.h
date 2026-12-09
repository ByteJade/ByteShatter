#ifdef __aarch64__
#define WRAPPED_RET(ret) \
    asm volatile ( \
        "mov x8, %0\n" \
        : : "r"(ret) \
        : "memory" \
    )
/* void function; returns nothing, just jump */
#define WRAP_VOID_FUNC(func) \
    void my_##func() { asm volatile( "b " #func ); }
/* fewer than 6 arguments; returns something*/
#define WRAP_FUNC(func) \
    void my_##func() { \
        asm volatile( \
            "stp x30, x29, [sp, #-16]!\n" \
            "bl " #func "\n" \
            "ldp x30, x29, [sp], #16\n" \
            "mov x8, x0\n" \
        ); \
    }
/* more than 6 arguments; load 7 and 8 from the stack*/
#define WRAP_MED_FUNC(func) \
    void my_##func() { \
        asm volatile( \
            "stp x30, x29, [sp, #-16]!\n" \
            "ldp x6, x7, [sp]\n" \
            "bl " #func "\n" \
            "ldp x30, x29, [sp], #16\n" \
            "mov x8, x0\n" \
        ); \
    }
/* more than 8 arguments; load 7 and 8 from stack, shift stack*/
#define WRAP_BIG_FUNC(func) \
    void my_##func() { \
        asm volatile( \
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
#define WRAPPED_RET(ret) asm volatile("nop\n")
#define JUMP(func) \
    __attribute__((naked)) \
    void my_##func() { \
        asm volatile("jmp " #func); \
    }

#define WRAP_VOID_FUNC(func) JUMP(func)
#define WRAP_OBJ_FUNC(func)  JUMP(func)
#define WRAP_FUNC(func)      JUMP(func)
#define WRAP_PAIR_FUNC(func) JUMP(func)
#define WRAP_MED_FUNC(func)  JUMP(func)
#define WRAP_BIG_FUNC(func)  JUMP(func)
#endif