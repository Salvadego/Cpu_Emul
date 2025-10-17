#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#ifdef DEBUG
#include <stdio.h>
#define DEBUG_LOG(...)                        \
        do {                                  \
                fprintf(stderr, __VA_ARGS__); \
        } while (0)
#else
#define DEBUG_LOG(...) ((void)0)
#endif

#define STATEMENT(x) \
        do {         \
                x    \
        } while (0)

#define PRINT_CPU(cpu)                                               \
        STATEMENT(printf("PC: %03d | ", cpu->ProgramCounter);        \
                  for (int i = 0; i < 4; i++)                        \
                      printf("%c=%3d ", 'A' + i, cpu->Registers[i]); \
                  printf(                                            \
                      "| Flags: %s%s%s\n",                           \
                      cpu->flags.NEGATIVE ? "N " : "",               \
                      cpu->flags.ZERO ? "Z " : "",                   \
                      cpu->flags.CARRY ? "C " : "");)

#define ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

typedef u_int8_t u8;
typedef u_int16_t u16;
typedef u_int32_t u32;
typedef u_int64_t u64;

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef struct {
        u8 NEGATIVE : 1;
        u8 ZERO : 1;
        u8 CARRY : 1;
} Flags;

typedef struct {
        u8 Registers[4];
        u16 ProgramCounter;
        Flags flags;
} Cpu;

u8 MEMORY[256];
static u8 prev_memory[256];
static bool memory_initialized = false;

static inline void dump_memory(u16 start, u16 end) {
        printf("\nMEMORY DUMP [%d..%d]:\n", start, end);
        for (u16 i = start; i <= end; i++) {
                printf("%02X ", MEMORY[i]);
                if ((i - start + 1) % 16 == 0) printf("\n");
        }
        printf("\n");
}

void dump_memory_diff(u16 start, u16 end) {
        if (!memory_initialized) {
                memcpy(prev_memory, MEMORY, sizeof(MEMORY));
                memory_initialized = true;
        }

        printf("\nMEMORY DUMP [%d..%d]:\n", start, end);
        for (u16 i = start; i <= end; i++) {
                u8 curr = MEMORY[i];
                u8 prev = prev_memory[i];

                if (curr != prev)
                        printf("\x1b[31m%02X\x1b[0m ", curr);
                else
                        printf("%02X ", curr);

                if ((i - start + 1) % 16 == 0) printf("\n");
        }
        printf("\n");

        memcpy(prev_memory, MEMORY, sizeof(MEMORY));
}

static inline void flags_set(Flags* f, u8 value) {
        f->NEGATIVE = (value & 0x80) != 0;
        f->ZERO = (value == 0);
}

static inline void MOV(Cpu* cpu, int dst, int src) {
        cpu->Registers[dst] = cpu->Registers[src];
        flags_set(&cpu->flags, cpu->Registers[dst]);
}

static inline void LOAD(Cpu* cpu, int rg, u8 value) {
        cpu->Registers[rg] = value;
        flags_set(&cpu->flags, value);
}

static inline void COMPARE(Cpu* cpu, int reg, u8 value) {
        u8 result = cpu->Registers[reg] - value;
        cpu->flags.CARRY = (cpu->Registers[reg] >= value);
        flags_set(&cpu->flags, result);
}

static inline void ADD(Cpu* cpu, int dst, int src) {
        u16 result = cpu->Registers[dst] + cpu->Registers[src];
        cpu->flags.CARRY = (result > 0xFF);
        cpu->Registers[dst] = (u8)result;
        flags_set(&cpu->flags, cpu->Registers[dst]);
}

static inline void INC(Cpu* cpu, int reg) {
        u16 result = cpu->Registers[reg] + 1;
        cpu->flags.CARRY = (result > 0xFF);
        cpu->Registers[reg] = (u8)result;
        flags_set(&cpu->flags, cpu->Registers[reg]);
}

static inline void SUB(Cpu* cpu, int dst, int src) {
        u16 result = cpu->Registers[dst] - cpu->Registers[src];
        cpu->flags.CARRY = (cpu->Registers[dst] >= cpu->Registers[src]);
        cpu->Registers[dst] = (u8)result;
        flags_set(&cpu->flags, cpu->Registers[dst]);
}

static inline void JUMP(Cpu* cpu, i8 offset) {
        cpu->ProgramCounter += offset;
}

static inline void BRANCH_IF_EQ(Cpu* cpu, i8 offset) {
        if (cpu->flags.ZERO) cpu->ProgramCounter += offset;
}

static inline void BRANCH_IF_NEQ(Cpu* cpu, i8 offset) {
        if (!cpu->flags.ZERO) cpu->ProgramCounter += offset;
}

static inline void BRANCH_IF_GT(Cpu* cpu, i8 offset) {
        if (!cpu->flags.NEGATIVE && !cpu->flags.ZERO)
                cpu->ProgramCounter += offset;
}

static inline void BRANCH_IF_LT(Cpu* cpu, i8 offset) {
        if (cpu->flags.NEGATIVE) cpu->ProgramCounter += offset;
}

void exec_opcode(Cpu* cpu, u8 opcode) {
        switch (opcode) {
                // LD A/B/C/D
                case 0x10:
                case 0x11:
                case 0x12:
                case 0x13: {
                        int reg = opcode - 0x10;
                        u8 value = MEMORY[cpu->ProgramCounter + 1];
                        LOAD(cpu, reg, value);
                        cpu->ProgramCounter += 2;
                        break;
                }

                case 0x20: {  // MOV dst, src (register to register)
                        int dst = MEMORY[cpu->ProgramCounter + 1];
                        int src = MEMORY[cpu->ProgramCounter + 2];
                        MOV(cpu, dst, src);
                        cpu->ProgramCounter += 3;
                        break;
                }

                case 0x21: {
                        int dst = MEMORY[cpu->ProgramCounter + 1];
                        u8 addr = MEMORY[cpu->ProgramCounter + 2];
                        cpu->Registers[dst] = MEMORY[addr];
                        flags_set(&cpu->flags, cpu->Registers[dst]);
                        cpu->ProgramCounter += 3;
                        break;
                }

                case 0x22: {
                        u8 addr = MEMORY[cpu->ProgramCounter + 1];
                        int src = MEMORY[cpu->ProgramCounter + 2];
                        MEMORY[addr] = cpu->Registers[src];
                        cpu->ProgramCounter += 3;
                        break;
                }

                case 0x30: {  // ADD dst src
                        int dst = MEMORY[cpu->ProgramCounter + 1];
                        int src = MEMORY[cpu->ProgramCounter + 2];
                        ADD(cpu, dst, src);
                        cpu->ProgramCounter += 3;
                        break;
                }

                case 0x31: {  // SUB dst src
                        int dst = MEMORY[cpu->ProgramCounter + 1];
                        int src = MEMORY[cpu->ProgramCounter + 2];
                        SUB(cpu, dst, src);
                        cpu->ProgramCounter += 3;
                        break;
                }

                case 0x40: {
                        int reg = 0;
                        u8 val = MEMORY[cpu->ProgramCounter + 1];
                        COMPARE(cpu, reg, val);
                        cpu->ProgramCounter += 2;
                        break;
                }

                case 0x50: {
                        int reg = MEMORY[cpu->ProgramCounter + 1];
                        INC(cpu, reg);
                        cpu->ProgramCounter += 2;
                        break;
                }

                case 0x60: {
                        JUMP(cpu, (i8)MEMORY[cpu->ProgramCounter + 1]);
                        cpu->ProgramCounter += 2;
                        break;
                }

                case 0x03:
                        BRANCH_IF_EQ(cpu, (i8)MEMORY[cpu->ProgramCounter + 1]);
                        cpu->ProgramCounter += 2;
                        break;
                case 0x04:
                        BRANCH_IF_NEQ(cpu, (i8)MEMORY[cpu->ProgramCounter + 1]);
                        cpu->ProgramCounter += 2;
                        break;
                case 0x05:
                        BRANCH_IF_GT(cpu, (i8)MEMORY[cpu->ProgramCounter + 1]);
                        cpu->ProgramCounter += 2;
                        break;
                case 0x06:
                        BRANCH_IF_LT(cpu, (i8)MEMORY[cpu->ProgramCounter + 1]);
                        cpu->ProgramCounter += 2;
                        break;

                default:
                        fprintf(
                            stderr,
                            "Unknown opcode: 0x%02X at PC=%d\n",
                            opcode,
                            cpu->ProgramCounter);
                        exit(EXIT_FAILURE);
        }
}

void exec(Cpu* cpu) {
        while (cpu->ProgramCounter < sizeof(MEMORY)) {
                u8 opcode = MEMORY[cpu->ProgramCounter];
                if (opcode == 0x00) break;
                exec_opcode(cpu, opcode);
                PRINT_CPU(cpu);
        }
}

static inline void debug(Cpu* cpu) {
        while (cpu->ProgramCounter < sizeof(MEMORY)) {
                u8 opcode = MEMORY[cpu->ProgramCounter];
                if (opcode == 0x00) break;

                PRINT_CPU(cpu);

                printf(
                    "Next opcode: 0x%02X at PC=%d\n",
                    opcode,
                    cpu->ProgramCounter);
                printf("[s]tep, [c]ontinue, [m]em dump, [q]uit > ");

                int ch = getchar();
                while (ch != 's' && ch != 'c' && ch != 'm' && ch != 'q')
                        ch = getchar();

                if (ch == 'q') break;
                if (ch == 'm') {
                        dump_memory(0, 255);
                        continue;
                }
                if (ch == 's') {
                        exec_opcode(cpu, opcode);
                        dump_memory_diff(0, 255);
                }
                if (ch == 'c') {
                        exec(cpu);
                        break;
                }
        }
}
