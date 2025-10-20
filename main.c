#include "utils/types.h"

#define A_MEM 100
#define I_MEM 101

#define MAX 10

#define JUMP_BYTES_TO_CHECK 17
#define JUMP_BACK_BYTES_TO_BODY ((uint8_t)-25)

int main(void) {
        Cpu cpu = {0};
        cpu.program_counter = 0;
        Memory mem = {0};

        uint8_t program[] = {
            LD_A, 0x00,
            STORE_MEM, A_MEM, REG_A,
            STORE_MEM, I_MEM, REG_A,
            JUMP, JUMP_BYTES_TO_CHECK,
            LOAD_MEM, REG_A, A_MEM,
            LOAD_MEM, REG_B, I_MEM,
            ADD, REG_A, REG_B,
            STORE_MEM, A_MEM, REG_A,
            INC, REG_B,
            STORE_MEM, I_MEM, REG_B,
            LOAD_MEM, REG_A, I_MEM,
            CMP, REG_A, MAX,
            BR_LT, JUMP_BACK_BYTES_TO_BODY,
            LOAD_MEM, REG_A, A_MEM,
            OPCODE_HALT
        };

        for (size_t i = 0; i < sizeof(program); i++) {
                mem.memory[i] = program[i];
        }

        Debug(&cpu, &mem);
        return EXIT_SUCCESS;
}
