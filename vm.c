#include <signal.h>
#include <stdint.h>
#include <stdio.h>
// unix only
#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/termios.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

// this is a modified version of https://www.jmeiners.com/lc3-vm/src/lc3.c

typedef uint32_t u32;
typedef uint16_t u16;

enum {
  R_R0 = 0,
  R_R1,
  R_R2,
  R_R3,
  R_R4,
  R_R5,
  R_R6,
  R_R7,
  // super-lc-3 registers
  R_R8,
  R_R9,
  R_R10,
  R_R11,  
  R_R12,
  R_R13,
  R_R14,  
  R_R15,  
    
    
  R_PC, // program counter
  R_COND,
  R_COUNT
};
enum {
  FL_POS = 1 << 0, // P
  FL_ZRO = 1 << 1, // Z
  FL_NEG = 1 << 2, // N
};
enum {
  OP_BR = 0, // branch
  OP_ADD,    // add
  OP_LD,     // load
  OP_ST,     // store
  OP_JSR,    // jump register
  OP_AND,    // bitwise and
  OP_LDR,    // load register
  OP_STR,    // store register
  OP_RTI,    // unused
  OP_NOT,    // bitwise not
  OP_LDI,    // load indirect
  OP_STI,    // store indirect
  OP_JMP,    // jump
  OP_32,     // +32 bits long instruction
  OP_LEA,    // load effective address
  OP_TRAP    // execute trap
};
enum {
  MR_KBSR = 0xFE00, // keyboard status
  MR_KBDR = 0xFE02  // keyboard data
};
enum {
  TRAP_GETC = 0x20, // get character from keyboard, not echoed onto the terminal
  TRAP_OUT = 0x21,  // output a character
  TRAP_PUTS = 0x22, // output a word string
  TRAP_IN = 0x23,   // get character from keyboard, echoed onto the terminal
  TRAP_PUTSP = 0x24, // output a byte string
  TRAP_HALT = 0x25   // halt the program
};

#define MEMORY_MAX (1 << 16)
u16 memory[MEMORY_MAX]; // 65536 locations
u16 reg[R_COUNT];

#include "helpers.h"

// forward declarations, so code is cleaner to read.
// definitions after main

// assign return to running.
int execute_trap(u16 instr);

// execute 32 and 48 bits long instructionsi
// it fetches and advance PC for you
void execute_long_instruction(u16 first_word);
// helper macros to cut boilerplate
#include "macros.h"

int main(int argc, const char *argv[]) {
  if (argc < 2) {
    // show usage string
    printf("lc3 [image-file1] ...\n");
    exit(2);
  }

  for (int j = 1; j < argc; ++j) {
    if (!read_image(argv[j])) {
      printf("failed to load image: %s\n", argv[j]);
      exit(1);
    }
  }
  signal(SIGINT, handle_interrupt);
  disable_input_buffering();

  // since exactly one condition flag should be set at any given time, set the Z
  // flag
  reg[R_COND] = FL_ZRO;

  // set the PC to starting position
  // 0x3000 is the default
  enum { PC_START = 0x3000 };
  reg[R_PC] = PC_START;

  int running = 1;
  while (running) {
    // FETCH
    u16 instr = mem_read(reg[R_PC]++);
    u16 op = instr >> 12;
    
    bench.opcodes_executed++;
    bench.loaded_code++;
    
    reg[R_R15] = 0; // reset the zero register always.

    switch (op) {
    case OP_ADD: {
      GET_R0(r0); // destination register (DR)
      GET_R1(r1); // first operand (SR1)

      // add operands according to imm_flag
      RUN_IMM_FLAG(r0, r1, +);
      update_flags(r0);
    } break;
    case OP_AND: {
      GET_R0(r0);
      GET_R1(r1);

      RUN_IMM_FLAG(r0, r1, &);
      update_flags(r0);
    } break;
    case OP_NOT: {
      GET_R0(r0);
      GET_R1(r1);

      reg[r0] = ~reg[r1];
      update_flags(r0);
    } break;
    case OP_BR: {
      GET_PCOFFS9(pc_offset);
      u16 cond_flag = (instr >> 9) & 0x7;
      if (cond_flag & reg[R_COND]) {
        reg[R_PC] += pc_offset;
      }
    } break;
    case OP_JMP: {
      // Also handles RET
      GET_R1(r1);
      reg[R_PC] = reg[r1];
    } break;
    case OP_JSR: {
      u16 long_flag = (instr >> 11) & 1;
      reg[R_R7] = reg[R_PC];
      if (long_flag) {
        u16 long_pc_offset = sign_extend(instr & 0x7FF, 11);
        reg[R_PC] += long_pc_offset; // JSR
      } else {
        GET_R1(r1);
        reg[R_PC] = reg[r1]; // JSRR
      }
    } break;
    case OP_LD: {
      GET_R0(r0);
      GET_PCOFFS9(pc_offset);
      reg[r0] = mem_read(reg[R_PC] + pc_offset);
      update_flags(r0);
    } break;
    case OP_LDI: {
      GET_R0(r0); // destination register (DR)
      GET_PCOFFS9(pc_offset);
      // add pc_offset to the current PC, look at that memory location to get
      // the final address
      reg[r0] = mem_read(mem_read(reg[R_PC] + pc_offset));
      update_flags(r0);
    } break;
    case OP_LDR: {
      GET_R0(r0);
      GET_R1(r1);
      GET_OFFS6(offset);

  // assign return to running.(offset);
      reg[r0] = mem_read(reg[r1] + offset);
      update_flags(r0);
    } break;
    case OP_LEA: {
      GET_R0(r0);
      GET_PCOFFS9(pc_offset);
      reg[r0] = reg[R_PC] + pc_offset;
      update_flags(r0);
    } break;
    case OP_ST: {
      GET_R0(r0);
      GET_PCOFFS9(pc_offset);
      mem_write(reg[R_PC] + pc_offset, reg[r0]);
    } break;
    case OP_STI: {
      GET_R0(r0);
      GET_PCOFFS9(pc_offset);
      mem_write(mem_read(reg[R_PC] + pc_offset), reg[r0]);
    } break;
    case OP_STR: {
      GET_R0(r0);
      GET_R1(r1);
      GET_OFFS6(offset);
      mem_write(reg[r1] + offset, reg[r0]);
    } break;
    case OP_TRAP:
      running = execute_trap(instr);
      break;
    case OP_32:
        ; // fetch next word, since instruction is at least 32 bits
          // the function will fetch the next word and advance PC for us
        execute_long_instruction(instr);
        break;
    case OP_RTI:
    default:
      abort();
      break;
    }
  }
  printf("DEBUG: value of regs: ");
  for (int i = 0; i < R_COUNT; i++) {
    printf(" %hd", reg[i]);
  }
  printf("\n BENCH: loaded_data (%llu)\nloaded_code(%llu)\nstored_data(%llu)\nopcodes_executed(%llu)\n",
    bench.loaded_data, bench.loaded_code, bench.stored_data, bench.opcodes_executed);
  restore_input_buffering();
}

// return type is to be assigned to running.
int  execute_trap(u16 instr) {

  reg[R_R7] = reg[R_PC];

  switch (instr & 0xFF) {
  case TRAP_GETC:
    // read a single ASCII char
    reg[R_R0] = (u16)getchar();
    update_flags(R_R0);
    break;
  case TRAP_OUT:
    putc((char)reg[R_R0], stdout);
    fflush(stdout);
    break;
  case TRAP_PUTS: {
    // one char per word
    u16 *c = memory + reg[R_R0];
    while (*c) {
      putc((char)*c, stdout);
      ++c;
    }
    fflush(stdout);
  } break;
  case TRAP_IN: {
    printf("Enter a character: ");
    char c = getchar();
    putc(c, stdout);
    fflush(stdout);
    reg[R_R0] = (u16)c;
    update_flags(R_R0);
  } break;
  case TRAP_PUTSP: {
    /* one char per byte (two bytes per word)
       here we need to swap back to
       big endian format */
    u16 *c = memory + reg[R_R0];
    while (*c) {
      char char1 = (*c) & 0xFF;
      putc(char1, stdout);
      char char2 = (*c) >> 8;
      if (char2)
        putc(char2, stdout);
      ++c;
    }
    fflush(stdout);
  } break;
  case TRAP_HALT:
   ; puts("HALT");
    fflush(stdout);
    return 0; // stop running
  }
  return 1;
}


enum FORMAT_32 {
  FMT32_ALU_REG = 0,
  FMT32_ALU_IMM,
  FMT32_MEM_OFFS,
  FMT32_MEM_REG,
  FMT32_STIMM,
  FMT32_MISC,  
};


void execute_long_instruction(u16 first_word) {
      
    u32 second_word = mem_read(reg[R_PC]++);
    u32 instr = (u32) first_word | second_word;
    bench.loaded_code++;

    u32 format = (instr >> 24) & 0xF; // format is in 2nd nibble

    u32 r0, r1, r2, r3, opcode, imm, pc_offset, addr, amount, sp;
    switch (format) {
      case FMT32_ALU_REG:
        
        GET_R0_R1_32(r0, r1);  // 3rd nibble and 4th nibble
        opcode = (instr >> 12) & 0xF; // 5th nibble
        r2 = instr & 0xF; // last / 8th nibble

        switch (opcode) {
          DISPATCH_ALU_32(r2, "ALU_REG");
        }
        update_flags(r0);
        break;
      case FMT32_ALU_IMM:
        
        GET_R0_R1_32(r0, r1);  // 3rd nibble and 4th nibble
        opcode = (instr >> 12) & 0xF; // 5th nibble
        imm = sign_extend(instr & 0xFFF, 12); // last 3 nibbles.

        switch (opcode) {
          DISPATCH_ALU_32(imm, "ALU_IMM");
        }        
        update_flags(r0);
        break;
      case FMT32_MEM_OFFS:

        GET_R0_32(r0);
        opcode = (instr >> 18) & 0x3; // 2 bits after r0
        addr = reg[R_PC] + (instr & 0xFFFF); // pcoffs is last 16 bits,
        // no sign extension needed

        switch (opcode) {
          DISPATCH_MEM_32(addr, "MEM_OFFS");
        }
        // the macro update the flags on loads for us.
        break;
      case FMT32_MEM_REG:
        GET_R0_R1_32(r0, r1); // r1 is base register
        opcode = (instr >> 14) & 0x3; // 2 bits after r1
        imm = instr & 0xFFF; // last 12 bits the offset
            
        addr = reg[r1] + imm;
        switch (opcode) {
          DISPATCH_MEM_32(addr, "MEM_REG");
        }
        // the macro update the flags on loads for us.
        break;
      case FMT32_STIMM:
        addr = reg[R_PC] + sign_extend(instr & 0xFFF, 12);
        imm = sign_extend((instr >> 12) & 0xFFF, 12); // just before pc offset
        
        mem_write(addr, imm);

        break;
      case FMT32_MISC:
        ;
        u32 sub_opcode = (instr >> 20) & 0xF; // insruction starts with 0xD5

        switch (sub_opcode) {
          case 0: // JSR / JSRR

            reg[R_R7] = reg[R_PC];
            // i changed the encoding of JSR to be 1 before
            // JMP, so that we could just fall to JMP to do the rest of the work.
          case 1: // JMP
            r0 = (instr >> 16) & 0xF;// baseR
            pc_offset = (instr) & 0xFFFF; // pcoffs

            // either the register or the imm are used
            if (r0 == R_R15) {
              reg[R_PC] += pc_offset;
            } else {
              reg[R_PC] = reg[r0];
            }
            break;
          case 2: // BR
            ;
            u32 ccodes = (instr >> 17) & 0x7;
            // 5 reserved bits
            pc_offset = sign_extend(instr & 0xFFF, 12);
                       
            if (ccodes & reg[R_COND]) {
              reg[R_PC] += pc_offset;
            }
            break;
          case 3: // NOT
            r0 = (instr >> 16) & 0xF;
            r1 = (instr >> 12) & 0xF;
            reg[r0] = ~reg[r1];
            update_flags(r0);
            
          case 4: // LEA
            
            reg[r0] = reg[R_PC] + pc_offset;
            update_flags(r0);
          case 5: // PUSH
            
            r0 = (instr >> 16) & 0xF;
            amount = (instr >> 2) & 0x3; // 2 bits

            sp = reg[R_R6];
            mem_write(sp, r0); sp--;

            if  (amount >= 1) {
              r1 = (instr >> 12) & 0xF;
              mem_write(sp, r1); sp--;
            }
            if  (amount >= 2) {
              r2 = (instr >> 8) & 0xF;
              mem_write(sp, r2); sp--;
            }
            if (amount == 3) {
              r3 = (instr >> 4) & 0xF;
              mem_write(sp, r3); sp--;
            }
            reg[R_R6] = sp;
            break;
          case 6: // POP
            r0 = (instr >> 16) & 0xF;
            amount = (instr >> 2) & 0x3; // 2 bits

            sp = reg[R_R6];
            reg[r0] =  mem_read(sp); sp++;
            update_flags(r0);

            if  (amount >= 1) {
              r1 = (instr >> 12) & 0xF;
              reg[r1] =  mem_read(sp); sp++;
              update_flags(r1);
            }
            if  (amount >= 2) {
              r2 = (instr >> 8) & 0xF;
              reg[r2] =  mem_read(sp); sp++;
              update_flags(r2);
            }
            
            if (amount == 3) {
              r3 = (instr >> 4) & 0xF;
              reg[r3] =  mem_read(sp); sp++;
              update_flags(r3);
            }
            reg[R_R6] = sp;
            break;
            
          default:
            fprintf(stderr, "error, subopcode %u of misc 32 bits opcodes not supported", sub_opcode);
        }  
        
        
        break;
      default:
        fprintf(stderr, "error, 32 bits format not supported: %u", format);
        
    }
}
