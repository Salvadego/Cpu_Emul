#ifndef CPU_EMULATOR_H
#define CPU_EMULATOR_H

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

typedef u_int8_t u8;
typedef u_int16_t u16;
typedef u_int32_t u32;
typedef u_int64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

/* ----------------- Constants ----------------- */
#define MEMORY_SIZE 256
#define NUM_REGISTERS 4
#define DUMP_LINE_SIZE 16
#define MAX_UINT8 0xFF
#define NEGATIVE_BIT 0x80
#define OPCODE_HALT 0x00

/* ----------------- Register indices ----------------- */
typedef enum { REG_A = 0, REG_B, REG_C, REG_D } Register;

typedef enum {
        LD_A = (0x10),
        LD_B = (0x11),
        LD_C = (0x12),
        LD_D = (0x13),
        MOV = (0x20),
        LOAD_MEM = (0x21),
        STORE_MEM = (0x22),
        ADD = (0x30),
        SUB = (0x31),
        CMP = (0x40),
        INC = (0x50),
        JUMP = (0x60),
        BR_EQ = (0x03),
        BR_NEQ = (0x04),
        BR_GT = (0x05),
        BR_LT = (0x06),
} Opcode;

const char* const OpcodeStrings[] = {
    [LD_A] = "LD_A",
    [LD_B] = "LD_B",
    [LD_C] = "LD_C",
    [LD_D] = "LD_D",
    [MOV] = "MOV",
    [LOAD_MEM] = "LOAD_MEM",
    [STORE_MEM] = "STORE_MEM",
    [ADD] = "ADD",
    [SUB] = "SUB",
    [CMP] = "CMP",
    [INC] = "INC",
    [JUMP] = "JUMP",
    [BR_EQ] = "BR_EQ",
    [BR_NEQ] = "BR_NEQ",
    [BR_GT] = "BR_GT",
    [BR_LT] = "BR_LT",
};

/* ----------------- CPU and Memory ----------------- */
typedef struct {
        u8 NEGATIVE : 1;
        u8 ZERO : 1;
        u8 CARRY : 1;
} Flags;

typedef struct {
        u8 registers[NUM_REGISTERS];
        u16 program_counter;
        Flags flags;
} Cpu;

typedef struct {
        u8 memory[MEMORY_SIZE];
        u8 prev_memory[MEMORY_SIZE];
        bool initialized;
} Memory;

/* ----------------- Logging ----------------- */
#ifdef DEBUG
#define DEBUG_LOG(...) fprintf(stderr, __VA_ARGS__)
#else
#define DEBUG_LOG(...) ((void)0)
#endif

/* ----------------- Utilities ----------------- */
#define ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

static inline void SetFlags(Flags* flags, u8 value) {
        flags->NEGATIVE = (value & NEGATIVE_BIT) != 0;
        flags->ZERO = (value == 0);
}

#define PRINT_CPU(cpu)                                                   \
        do {                                                             \
                printf("PC:%03d | ", (cpu)->program_counter);            \
                for (i32 i = 0; i < NUM_REGISTERS; ++i) {                \
                        printf("%c=%3d ", 'A' + i, (cpu)->registers[i]); \
                }                                                        \
                printf(                                                  \
                    "| Flags: %s%s%s\n",                                 \
                    (cpu)->flags.NEGATIVE ? "N " : "",                   \
                    (cpu)->flags.ZERO ? "Z " : "",                       \
                    (cpu)->flags.CARRY ? "C " : "");                     \
        } while (0)

/* ----------------- Memory dump ----------------- */
static inline void DumpMemory(Memory* mem, u16 start, u16 end) {
        printf("\nMEMORY DUMP [%d..%d]:\n", start, end);
        for (u16 i = start; i <= end; ++i) {
                printf("%02X ", mem->memory[i]);
                if ((i - start + 1) % DUMP_LINE_SIZE == 0) {
                        printf("\n");
                }
        }
        printf("\n");
}

static inline void DumpMemoryDiff(Memory* mem, u16 start, u16 end) {
        if (!mem->initialized) {
                memcpy(mem->prev_memory, mem->memory, MEMORY_SIZE);
                mem->initialized = true;
        }

        printf("\nMEMORY DUMP [%d..%d]:\n", start, end);
        for (u16 i = start; i <= end; ++i) {
                u8 curr = mem->memory[i];
                u8 prev = mem->prev_memory[i];

                if (curr != prev) {
                        printf("\x1b[31m%02X\x1b[0m ", curr);
                } else {
                        printf("%02X ", curr);
                }

                if ((i - start + 1) % DUMP_LINE_SIZE == 0) {
                        printf("\n");
                }
        }
        printf("\n");

        memcpy(mem->prev_memory, mem->memory, MEMORY_SIZE);
}

/* ----------------- CPU Instructions ----------------- */
static inline void Load(Cpu* cpu, i32 reg, u8 value) {
        cpu->registers[reg] = value;
        SetFlags(&cpu->flags, value);
}

static inline void Mov(Cpu* cpu, i32 dst, i32 src) {
        cpu->registers[dst] = cpu->registers[src];
        SetFlags(&cpu->flags, cpu->registers[dst]);
}

static inline void Add(Cpu* cpu, i32 dst, i32 src) {
        u16 result = cpu->registers[dst] + cpu->registers[src];
        cpu->flags.CARRY = (result > MAX_UINT8);
        cpu->registers[dst] = (u8)result;
        SetFlags(&cpu->flags, cpu->registers[dst]);
}

static inline void Sub(Cpu* cpu, i32 dst, i32 src) {
        u16 result = cpu->registers[dst] - cpu->registers[src];
        cpu->flags.CARRY = (cpu->registers[dst] >= cpu->registers[src]);
        cpu->registers[dst] = (u8)result;
        SetFlags(&cpu->flags, cpu->registers[dst]);
}

static inline void Inc(Cpu* cpu, i32 reg) {
        u16 result = cpu->registers[reg] + 1;
        cpu->flags.CARRY = (result > MAX_UINT8);
        cpu->registers[reg] = (u8)result;
        SetFlags(&cpu->flags, cpu->registers[reg]);
}

static inline void Compare(Cpu* cpu, i32 reg, u8 value) {
        u8 result = cpu->registers[reg] - value;
        cpu->flags.CARRY = (cpu->registers[reg] >= value);
        SetFlags(&cpu->flags, result);
}

static inline void Jump(Cpu* cpu, i8 offset) {
        cpu->program_counter += offset;
}

static inline void BranchIfEq(Cpu* cpu, i8 offset) {
        if (cpu->flags.ZERO) {
                Jump(cpu, offset);
        }
}

static inline void BranchIfNeq(Cpu* cpu, i8 offset) {
        if (!cpu->flags.ZERO) {
                Jump(cpu, offset);
        }
}

static inline void BranchIfGt(Cpu* cpu, i8 offset) {
        if (!cpu->flags.NEGATIVE && !cpu->flags.ZERO) {
                Jump(cpu, offset);
        }
}

static inline void BranchIfLt(Cpu* cpu, i8 offset) {
        if (cpu->flags.NEGATIVE) {
                Jump(cpu, offset);
        }
}

/* ----------------- Opcode Execution ----------------- */
static inline void ExecOpcode(Cpu* cpu, Memory* mem, u8 opcode) {
        u8 arg1 = mem->memory[cpu->program_counter + 1];
        u8 arg2 = mem->memory[cpu->program_counter + 2];
        u8 opcode_len = 2;

        switch (opcode) {
                case MOV:
                case CMP:
                case LOAD_MEM:
                case STORE_MEM:
                case ADD:
                case SUB:
                        opcode_len = 3;
                        break;
                default:
                        break;
        }

        cpu->program_counter += opcode_len;

        printf(
            "Opcode: %s, arg1: %d, arg2: %d\n",
            OpcodeStrings[opcode],
            arg1,
            arg2);
        switch (opcode) {
                case LD_A:
                case LD_B:
                case LD_C:
                case LD_D: {
                        i32 reg = opcode - LD_A;
                        Load(cpu, reg, arg1);
                        break;
                }
                case MOV: {
                        i32 dst = arg1;
                        i32 src = arg2;
                        Mov(cpu, dst, src);
                        break;
                }
                case LOAD_MEM: {
                        int dst = arg1;
                        u8 addr = arg2;
                        Load(cpu, dst, mem->memory[addr]);
                        break;
                }
                case STORE_MEM: {
                        u8 addr = arg1;
                        i32 src = arg2;
                        mem->memory[addr] = cpu->registers[src];
                        break;
                }
                case ADD:
                case SUB: {
                        i32 dst = arg1;
                        i32 src = arg2;
                        if (opcode == ADD) {
                                Add(cpu, dst, src);
                        } else {
                                Sub(cpu, dst, src);
                        }
                        break;
                }
                case CMP: {
                        Compare(cpu, arg1, arg2);
                        break;
                }
                case INC: {
                        Inc(cpu, arg1);
                        break;
                }
                case JUMP: {
                        Jump(cpu, (i8)arg1);
                        break;
                }
                case BR_EQ:
                        BranchIfEq(cpu, (i8)arg1);
                        break;
                case BR_NEQ:
                        BranchIfNeq(cpu, (i8)arg1);
                        break;
                case BR_GT:
                        BranchIfGt(cpu, (i8)arg1);
                        break;
                case BR_LT:
                        BranchIfLt(cpu, (i8)arg1);
                        break;
                case OPCODE_HALT:
                        return;
                default:
                        fprintf(
                            stderr,
                            "Unknown opcode 0x%02X at PC=%d\n",
                            opcode,
                            cpu->program_counter);
                        exit(EXIT_FAILURE);
        }
}

/* ----------------- Execution ----------------- */
static inline void Exec(Cpu* cpu, Memory* mem) {
        while (cpu->program_counter < MEMORY_SIZE) {
                u8 opcode = mem->memory[cpu->program_counter];
                if (opcode == OPCODE_HALT) {
                        break;
                }
                ExecOpcode(cpu, mem, opcode);
                PRINT_CPU(cpu);
        }
}

static inline bool debugLine(i32 character, Cpu* cpu, Memory* mem, u8 opcode) {
        switch (character) {
                case 'q':
                        return true;
                case 'm':
                        DumpMemory(mem, 0, MEMORY_SIZE - 1);
                        return true;
                case 's':
                        ExecOpcode(cpu, mem, opcode);
                        DumpMemoryDiff(mem, 0, MEMORY_SIZE - 1);
                        return true;
                case 'c':
                        Exec(cpu, mem);
                        return false;
                default:
                        printf("Invalid command. Try again.\n");
                        return true;
        }
}

static inline int readDebugChar(int last_char) {
        int next = getchar();
        if (next == '\n' || next == EOF) {
                return last_char;
        }

        int discard = 0;
        while ((discard = getchar()) != '\n' && discard != EOF) {
        }
        return tolower(next);
}

static inline void Debug(Cpu* cpu, Memory* mem) {
        int last_char = 's';
        while (cpu->program_counter < MEMORY_SIZE) {
                u8 opcode = mem->memory[cpu->program_counter];
                if (opcode == OPCODE_HALT) {
                        break;
                }

                PRINT_CPU(cpu);
                printf("[s]tep, [c]ontinue, [m]em dump, [q]uit > ");

                int character = readDebugChar(last_char);
                if (character != 's' && character != 'c' && character != 'm' &&
                    character != 'q') {
                        character = 's';
                }

                last_char = character;

                if (!debugLine(character, cpu, mem, opcode)) {
                        break;
                }
        }
}

#endif  // CPU_EMULATOR_H
