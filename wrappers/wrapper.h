#ifdef __aarch64__
#define WRAPPED_ARG(ret) \
    asm volatile ( \
        "mov %0, x0\n" \
        : "r"(ret) : \
        : "memory" \
    )
/* void function; returns nothing, just jump */
#define WRAP_FUNC(func) \
    __attribute__((naked, noreturn)) void my_##func() { asm volatile( \
            "mov x0, x8\n" \
            "b " #func \
        ); \
    }
/* more than 6 arguments; load 7 and 8 from the stack*/
#define WRAP_MED_FUNC(func) \
    __attribute__((naked, noreturn)) void my_##func() { \
        asm volatile( \
            "mov x0, x8\n" \
            "ldp x6, x7, [sp]\n" \
            "b " #func "\n" \
        ); \
    }
/* more than 8 arguments; load 7 and 8 from stack, shift stack*/
#define WRAP_BIG_FUNC(func) \
    __attribute__((naked, noreturn)) void my_##func() { \
        asm volatile( \
            "mov x0, x8\n" \
            "ldp x6, x7, [sp], #16\n" \
            "b " #func "\n" \
        ); \
    }
#else
#define WRAPPED_ARG(ret) asm volatile("nop\n")
#define JUMP(func) \
    __attribute__((naked, noreturn)) \
    void my_##func() { \
        asm volatile("jmp " #func); \
    }

#define WRAP_FUNC(func)      JUMP(func)
#define WRAP_MED_FUNC(func)  JUMP(func)
#define WRAP_BIG_FUNC(func)  JUMP(func)
#endif