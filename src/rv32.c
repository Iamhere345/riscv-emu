#include <stdlib.h>

#include "rv32.h"

// operands
#define RD		((opcode >> 07) & 0x1F)
#define RS1 	((opcode >> 15) & 0x1F)
#define RS2 	((opcode >> 20) & 0x1F)
#define OP 		((opcode & 0x7F))
#define FUNCT3 	((opcode >> 12) & 0x3)
#define FUNCT7 	((opcode >> 25) & 0x7F)
#define IMM12	(((i32)opcode >> 20) & 0xFFF)
#define IMM5	((opcode >> 07) & 0x1F)
#define IMM7	((opcode >> 25) & 0x7F)
#define IMM20	((opcode >> 12) & 0xFFFFF)
// opcode format
#define R_TYPE 0b0110011
#define I_TYPE 0b0010011
#define S_TYPE 0b0100011
#define B_TYPE 0b1100011
#define J_TYPE 0b1101111
// helpers
#define REGS cpu->regs
#define MEM cpu->memory

rv32_t* rv32_create(u32* program, u32 len) {
	rv32_t* cpu = (rv32_t*)malloc(sizeof(rv32_t));
	cpu->pc = 0;

	for (int i = 0; i < len; i++) {
		cpu->memory[i] = *(program + i);
	}

	return cpu;
}

void rv32_step(rv32_t* cpu) {
	// TODO check for address alignment
	u32 instr = rv32_read32(cpu, cpu->pc);

	rv32_exec_instr(cpu, instr);

	// x0 always equals 0
	cpu->regs[0] = 0;
}

void rv32_exec_instr(rv32_t* cpu, u32 opcode) {
	u32 new_pc = 0;

	switch (OP) {
		case R_TYPE: {
			switch (FUNCT3) {
				// ADD / SUB
				case 0x0: {
					switch (FUNCT7) {
						// ADD
						case (0x0):
							REGS[RD] = REGS[RS1] + REGS[RS2];
							break;
						// SUB
						case (0x20):
							REGS[RD] = REGS[RS1] - REGS[RS2];
							break;
					}
					break;
				}
				
				// XOR
				case 0x4:
					REGS[RD] = REGS[RS1] ^ REGS[RS2];
					break;
				// OR
				case 0x6:
					REGS[RD] = REGS[RS1] | REGS[RS2];
					break;
				// AND
				case 0x7:
					REGS[RD] = REGS[RS1] & REGS[RS2];
					break;
				// SLL
				case 0x1:
					REGS[RD] = REGS[RS1] << REGS[RS2];
					break;
				// SRL / SRA
				case 0x5: {
					switch (FUNCT7) {
						// SRL
						case 0x0:
							REGS[RD] = REGS[RS1] >> REGS[RS2];
							break;
						// SRA
						case 0x20:
							REGS[RD] = (i32)REGS[RS1] >> REGS[RS2];
							break;
					}
					break;
				}
				// SLT
				case 0x2:
					REGS[RD] = (REGS[RS1] < REGS[RS2]) ? 1 : 0;
					break;
				// SLTU
				case 0x3:
					REGS[RD] = ((i32)REGS[RS1] < (i32)REGS[RS2]) ? 1 : 0;
					break;
			}
			break;
		}
		case I_TYPE: {
			switch (FUNCT3) {
				// ADDI
				case 0x0:
					REGS[RD] = REGS[RS1] + IMM12;
					break;
				// XORI
				case 0x4:
					REGS[RD] = REGS[RS1] ^ IMM12;
					break;
				// ORI
				case 0x6:
					REGS[RD] = REGS[RS1] | IMM12;
				// ANDI
				case 0x7:
					REGS[RD] = REGS[RS1] & IMM12;
				// SLLI
				case 0x1:
					REGS[RD] = REGS[RS1] << (IMM12 & 0xF);
				// SRLI / SRAI
				case 0x5: {
					switch (FUNCT7) {
						// SRLI
						case 0x0:
							REGS[RD] = REGS[RS1] >> (IMM12 & 0xF);
							break;
						// SRAI
						case 0x20:
							REGS[RD] = (i32)REGS[RS1] >> (IMM12 & 0xF);

					}
					break;
				}
				// SLTI
				case 0x2:
					REGS[RD] = (REGS[RS1] < REGS[RS2]) ? 1 : 0;
					break;
				// SLTIU
				case 0x3:
					REGS[RD] = ((u32)REGS[RS1] < (u32)REGS[RS2]) ? 1 : 0;
					break;
			}
			break;
		}

		// load instructions use different opcode
		case I_TYPE & 0b1101111: {
			u32 offset_addr = REGS[RS1] + IMM12; 

			switch (FUNCT3) {
				// LB
				case 0x0:
					REGS[RD] = (i8)rv32_read8(cpu, offset_addr);
					break;
				// LH
				case 0x1:
					REGS[RD] = (i16)rv32_read16(cpu, offset_addr);
					break;
				// LW
				case 0x2:
					REGS[RD] = rv32_read32(cpu, offset_addr);
					break;
				// LBU
				case 0x4:
					REGS[RD] = rv32_read8(cpu, offset_addr);
				// LHU
				case 0x5:
					REGS[RD] = rv32_read16(cpu, offset_addr);
			}
			break;
		}
		// Store instructions
		case S_TYPE: {
			// sign extend the 10-bit offset
			u32 offset = ((i32)(IMM7 << 5 | IMM5) << 20) >> 20;
			u32 addr = REGS[RS1] + offset;
			u32 write = REGS[RS2];

			switch (FUNCT3) {
				// SB
				case 0x0:
					rv32_write8(cpu, addr, write);
					break;
				// SH
				case 0x1:
					rv32_write16(cpu, addr, write);
					break;
				// SW
				case 0x2:
					rv32_write32(cpu, addr, write);
					break;
			}
			break;
		}
		case J_TYPE: {
			u32 offset = (((opcode >> 21) & 0x3FF) << 1) | (((opcode >> 20) & 0x1) << 11) | ((opcode >> 31) << 20);
			offset = (i32)(offset << 11) >> 11;

			// JAL is the only J-type?
			REGS[RD] = cpu->pc + 4;
			new_pc = cpu->pc + offset;
			break;
		}
		// JALR
		case 0b1100111: {
			// ? do i need to check for FUNCT3?
			REGS[RD] = cpu->pc + 4;
			new_pc = (REGS[RS1] + IMM12) | ~1;
		}
	}
}

u8 rv32_read8(rv32_t* cpu, u32 addr) {
	return cpu->memory[addr & 0x7FFFFFFF];
}
u16 rv32_read16(rv32_t* cpu, u32 addr) {
	return (u16)(rv32_read8(cpu, addr) << 8 | rv32_read8(cpu, addr + 1));
}
u32 rv32_read32(rv32_t* cpu, u32 addr) {
	return (u32)(rv32_read8(cpu, addr) << 24 
		| rv32_read8(cpu, addr + 1) << 16
		| rv32_read8(cpu, addr + 2) << 8
		| rv32_read8(cpu, addr + 3));
}


void rv32_write8(rv32_t* cpu, u32 addr, u8 write) {
	cpu->memory[addr & 0x7FFFFFFF] = write;
}
void rv32_write16(rv32_t* cpu, u32 addr, u16 write) {
	rv32_write8(cpu, addr, write >> 8);
	rv32_write8(cpu, addr + 1, write & 0xFF);
}
void rv32_write32(rv32_t* cpu, u32 addr, u32 write) {
	rv32_write8(cpu, addr + 0, (write >> 24) & 0xFF);
	rv32_write8(cpu, addr + 1, (write >> 16) & 0xFF);
	rv32_write8(cpu, addr + 2, (write >> 8) & 0xFF);
	rv32_write8(cpu, addr + 3, (write >> 0) & 0xFF);
}