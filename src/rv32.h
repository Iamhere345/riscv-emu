#include "types.h"

typedef struct {
	u32 pc;
	u32 regs[32];
	// half the 32-bit address range
	u8 memory[0x7FFFFFFF];
} rv32_t;

rv32_t* rv32_create(u32*, u32 len);
void rv32_step(rv32_t*);
void rv32_exec_instr(rv32_t*, u32 opcode);

u8 rv32_read8(rv32_t*, u32 addr);
u16 rv32_read16(rv32_t*, u32 addr);
u32 rv32_read32(rv32_t*, u32 addr);

void rv32_write8(rv32_t*, u32 addr, u8 write);
void rv32_write16(rv32_t*, u32 addr, u16 write);
void rv32_write32(rv32_t*, u32 addr, u32 write);