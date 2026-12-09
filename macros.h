// macros for vm.c, to hide the ugliness

/************************************
 macros for 16 bits long instructions
*************************************/
#define GET_R0(name) u16 name = (instr >> 9) & 0x7
#define GET_R1(name) u16 name = (instr >> 6) & 0x7
#define RUN_IMM_FLAG(r0, r1, op) \
      u16 imm_flag = (instr >> 5) & 0x1; \
      if (imm_flag) { \
        u16 imm5 = sign_extend(instr & 0x1F, 5); \
        reg[r0] = reg[r1] op imm5; \
      } else { \
        u16 r2 = instr & 0x7; \
        reg[r0] = reg[r1] op  reg[r2]; \
      }

#define GET_PCOFFS9(name) u16 name = sign_extend(instr & 0x1FF, 9)
#define GET_OFFS6(offset) u16 offset = sign_extend(instr & 0x3F, 6)

/************************************
 macros for 32 bits long instructions
*************************************/

// format str is a string to tell what format this is
// to report error.
// could not put the switch in the macro, because
// it was not generating the closing brace } for some reason
#define DISPATCH_ALU_32(src2, format_str) \
  case 0: \
    reg[r0] = reg[r1] + src2; \
    break; \
  case 1: \
    reg[r0] = reg[r1] - src2; \
    break; \
  case 2: \
    reg[r0] = reg[r1] * src2; \
    break; \
  case 3: \
    reg[r0] = reg[r1] & src2; \
    break; \
  case 4: \
    reg[r0] = reg[r1] | src2; \
    break; \
  case 5: \
    reg[r0] = reg[r1] ^ src2; \
    break; \
  case 6: \
    reg[r0] = reg[r1] << src2; \
    break; \
  case 7: \
    reg[r0] = reg[r1] >> src2; \
    break; \
  case 8: \
    reg[r0] = (int32_t) reg[r1] >> src2; \
    break; // arithemetic shift right \
  default: \
    fprintf(stderr, "error, opcode %u not supported in " format_str " format", opcode); \
    break; \
    
#define GET_R0_R1_32(r0, r1) r0 = (instr >> 20) & 0xF; r1 = (instr >> 16) & 0xF
#define GET_R0_32(r0) r0 = (instr >> 20) & 0xF

#define DISPATCH_MEM_32(addr, format_str) \
case 0: \
  // 0b00, load direct \
  reg[r0] = mem_read((u16) addr); \
  update_flags(r0); \
case 1: \
  // 0b01, load indirect \
  reg[r0] = mem_read(mem_read((u16) addr)); \
  update_flags(r0);\
case 2: \
  // 0b10, store direct \
  mem_write(addr, reg[r0]); \
case 3: \
  // 0b11, store indirect \
  mem_write(mem_read((u16) addr), reg[r0]); \
default: \
  fprintf(stderr, "error, opcode not supported in " format_str  " format"); \
  exit(1)
