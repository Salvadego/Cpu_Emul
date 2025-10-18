
## **CPU / Emulator Features**

1. **Core CPU improvements**

   * [ ] Add **stack pointer** and stack operations (`PUSH`, `POP`).
   * [ ] Add **CALL / RET** for subroutines.
   * [ ] Support **immediate operands for arithmetic** (`ADD A, #5`) without storing in memory first.
   * [ ] Support **memory arithmetic** (`ADD [addr], reg` and `SUB [addr], reg`).

2. **Instruction set expansion**

   * [ ] Implement `MUL` / `DIV`.
   * [ ] Implement `NOP` for alignment or padding.
   * [ ] Optional: bitwise ops (`AND`, `OR`, `XOR`, `NOT`).
   * [ ] Optional: shift/rotate (`SHL`, `SHR`, `ROL`, `ROR`).

3. **Memory improvements**

   * [ ] Wrap `MEMORY` in `mem_read(u16 addr)` / `mem_write(u16 addr, u8 val)` functions.
   * [ ] Support **memory watchpoints** for debugging changes.
   * [ ] Implement bounds checking (detect invalid memory access).

4. **Flags and branching**

   * [ ] Track flags consistently for every arithmetic operation.
   * [ ] Add additional conditional branches if needed (`BGE`, `BLE`, etc.).
   * [ ] Support both **relative offsets** and **absolute jumps**.

5. **Debugging improvements**

   * [ ] Breakpoints at specific addresses.
   * [ ] Memory watchpoints (highlight changes automatically).
   * [ ] Step-by-step execution with instruction decoding printout.
   * [ ] Display **last executed instruction** and operands.
   * [ ] Optionally, save execution log to a file.

6. **Execution loop**

   * [ ] Replace `switch` with **function pointer table** for extensibility.
   * [ ] Add execution time / instruction count statistics.

---

## **Assembler / Development Features**

1. **Labels and symbolic addresses**

   * [ ] Support labels (you already parse them) but improve with **automatic offset calculation**.
   * [ ] Support **forward references** (jump to label defined later).

2. **Directives**
   * [ ] `.DB` / `.DW` for embedding raw bytes or words.
   * [ ] `.ORG` to set the starting memory address.
   * [ ] `.EQU` for named constants.

3. **Macros / pseudo-instructions**

   * [ ] Support `INC [addr]` as a pseudo-instruction (assembler generates `MOV A,[addr]; ADD A,B; MOV [addr],A`).
   * [ ] Allow simple loops in macros.

4. **Better error handling**

   * [ ] Syntax errors with **line number and reason**.
   * [ ] Operand errors with **expected vs given**.

5. **Output formats**

   * [ ] C array for embedding (`u8 program[]`).
   * [ ] Raw binary for external tools.
   * [ ] Optional hex dump for debugging.

6. **Immediate vs register detection**

   * [ ] Your current assembler sometimes guesses values for CMP; clarify:

     * `CMP A, 10` → immediate
     * `CMP A, B` → register
   * [ ] Extend to memory comparison: `CMP [addr], A`.

7. **Advanced: include / file support**

   * [ ] Support `INCLUDE "file.asm"` for modular code.

---

## **Suggested C Emulator + Assembler Integration**

* [ ] The assembler should output a **memory image**, not C macros only.
* [ ] Emulator should be able to **load a `.bin` directly**.
* [ ] Emulator can optionally **interpret assembly strings** for rapid testing.
* [ ] Integrate **assembler as a library** in C, not just Python script, for tighter dev loop.

---

## **Optional Quality-of-Life Features**

* [ ] Syntax highlighting in Python assembler output for easier debugging.
* [ ] Mini "IDE mode": show CPU + memory + breakpoints in one terminal.
* [ ] CLI options: `-s` step, `-c` continue, `-m` memory dump, `-l` load assembly directly.

---

### **Immediate Next Step**

1. Rewrite assembler to:

   * Handle labels properly with **relative offsets**.
   * Distinguish **immediate vs memory vs register operands** automatically.
   * Output raw binary memory that the emulator can load directly.
2. Refactor emulator:

   * Use **opcode function table**.
   * Add stack / CALL / RET.
   * Add memory abstraction and breakpoints/watchpoints.
   * Improve debugger interface.

---

## **1: Assembler**

**Goal:** Generate memory image with labels and correct offsets.

1. **Label resolution**

   * First pass: collect all labels with their `PC`.
   * Second pass: convert label references in jumps/branches to **relative offsets**.

2. **Operand type distinction**

   * Immediate: `#10` or numeric literal.
   * Register: `A, B, C, D`.
   * Memory: `[100]`.

3. **Output format**

   * Produce raw byte array (`u8 memory[]`) for emulator.
   * Optional: `.bin` file for future use.

4. **Error handling**

   * Unknown opcode → line number and message.
   * Invalid operand types → descriptive message.

---

## **2: Memory Abstraction**

**Goal:** Centralize memory access for safety and debugging.

* Implement:

```c
u8 mem_read(u16 addr);
void mem_write(u16 addr, u8 val);
```

* Replace all direct `MEMORY[...]` accesses with these functions.

* Benefits:

  * Can track memory changes for debug logging.
  * Can check bounds (0–255).

* Add optional watchpoints:

```c
bool watchpoints[256];
```

---

## **3: Opcode Function Table**

**Goal:** Make opcode execution modular and extensible.

* Replace `switch(opcode)` in `exec_opcode` with:

```c
typedef void (*OpcodeHandler)(Cpu*);
OpcodeHandler handlers[256];

void exec_opcode(Cpu* cpu) {
    u8 opcode = MEMORY[cpu->ProgramCounter];
    if (!handlers[opcode]) { fprintf(stderr,"Unknown opcode\n"); exit(1); }
    handlers[opcode](cpu);
}
```

* Implement each opcode as a separate function (e.g., `void op_ld(Cpu*)`).

---

## **4: Stack and Subroutine Support**

**Goal:** Support structured programming with CALL/RET.

1. Reserve memory for stack (`0xF0–0xFF`).
2. Add `Cpu.SP` (stack pointer).
3. Implement:

   * `PUSH reg`
   * `POP reg`
   * `CALL label` → push `PC`, jump
   * `RET` → pop `PC`

* Test with simple function calls.

---

## **5: Debugger Enhancements**

**Goal:** Make debugging easy and informative.

1. Step execution:

   * Show **instruction + operands + PC**.
   * Show **registers and flags**.
   * Highlight memory changes.

2. Breakpoints:

   * Array `bool breakpoints[256]`.
   * Pause execution when `PC` hits a breakpoint.

3. Memory watchpoints:

   * Pause when a watched memory address changes.

4. Optional: log executed instructions to a file.

---

## **6: Instruction Set Expansion (Optional)**

1. Arithmetic:

   * `ADD [addr], reg`
   * `SUB [addr], reg`
   * Immediate arithmetic: `ADD A, #10`

2. Logical / bitwise operations:

   * `AND`, `OR`, `XOR`, `NOT`

3. Multiply / divide:

   * `MUL`, `DIV` (register only or memory versions later)

4. NOP (for alignment)

---

## **7: Assembler Features (Optional)**

1. Directives:

   * `.DB` / `.DW` for raw bytes
   * `.ORG` for setting memory start
   * `.EQU` for named constants

2. Macros / pseudo-instructions:

   * Example: `INC [addr]` → `MOV A,[addr]; ADD A,B; MOV [addr],A`

3. Include files:

   * `INCLUDE "file.asm"`

