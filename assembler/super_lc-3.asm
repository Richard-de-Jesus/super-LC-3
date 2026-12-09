; this is the super-lc-3 extension of lc-3
; since it is binary compatible, we just include
; lc-3.asm and extend it with more rules and subrules

#include "lc-3.asm"

; 16 registers for longer instructions
#subruledef reg_4 {
	R0  => 0`4
	R1  => 1`4
	R2  => 2`4
	R3  => 3`4
	R4  => 4`4
	R5  => 5`4
	R6  => 6`4
	R7  => 7`4
	R8  => 8`4
	R9  => 9`4
	R10 => 10`4
	R11 => 11`4
	R12 => 12`4
	R13 => 13`4
	R14 => 14`4
	R15 => 15`4
}

#subruledef pc_i12 {
	{addr: u16} => {
		relative = addr - $ - 1
		$assert(relative <= 2047)
		$assert(relative >= -2048)
		relative`12
	}
}

#subruledef pc_i16 {
	{addr: u16} => {
		relative = addr - $ - 1
		$assert(relative <= 32_767)
		$assert(relative >= -32_768)
		relative`16
	}
}


; extended 32 bits long instructions, rules starting with a
; underscore are helpers and should not be used outside 
#ruledef {
        ; helpers
	_ALU_REG {sub_opcode: u4}, {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => {
                0xD0 @ dr @ sr1 @ sub_opcode @ 0`8 @ sr2
        }
	_ALU_IMM {sub_opcode: u4}, {dr: reg_4}, {sr1: reg_4}, {imm: i12} => {
                0xD1 @ dr @ sr1 @ sub_opcode @ imm
        }
        
        ; ALU-reg opcodes, start with 0xD0
	ADD  {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 0, {dr}, {sr1}, {sr2} }
	SUB  {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 1, {dr}, {sr1}, {sr2} }
	MUL  {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 2, {dr}, {sr1}, {sr2} }
	AND  {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 3, {dr}, {sr1}, {sr2} }
	OR   {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 4, {dr}, {sr1}, {sr2} }
	XOR  {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 5, {dr}, {sr1}, {sr2} }
	SHL  {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 6, {dr}, {sr1}, {sr2} }
	SHR  {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 7, {dr}, {sr1}, {sr2} }
	SHRA {dr: reg_4}, {sr1: reg_4}, {sr2: reg_4} => asm { _ALU_REG 8, {dr}, {sr1}, {sr2} }

        ; ALU-imm opcodes, start with 0xD1
	ADD   {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 0, {dr}, {sr1}, {imm} }
	SUB   {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 1, {dr}, {sr1}, {imm} }
	MUL   {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 2, {dr}, {sr1}, {imm} }
	AND   {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 3, {dr}, {sr1}, {imm} }
	OR    {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 4, {dr}, {sr1}, {imm} }
	XOR   {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 5, {dr}, {sr1}, {imm} }
	SHL   {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 6, {dr}, {sr1}, {imm} }
	SHR   {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 7, {dr}, {sr1}, {imm} }
	SHRA  {dr: reg_4}, {sr1: reg_4}, {imm: i12} => asm { _ALU_IMM 8, {dr}, {sr1}, {imm} }

        ; loads and stores with offset, there are 2 bits (b0 and b1)
        ; b0 says if it is a load(0) or store(1), b1 says if it is indirect or not
        LD  {dr: reg_4}, {pcoffs: pc_i16} => 0xD2 @ dr @ 0b00 @ 0`2 @ pcoffs
        ST  {sr: reg_4}, {pcoffs: pc_i16} => 0xD2 @ sr @ 0b10 @ 0`2 @ pcoffs
        LDI {dr: reg_4}, {pcoffs: pc_i16} => 0xD2 @ dr @ 0b01 @ 0`2 @ pcoffs
        STI {sr: reg_4}, {pcoffs: pc_i16} => 0xD2 @ sr @ 0b11 @ 0`2 @ pcoffs

        ; loads and stores with index, same rules for b0 and b1
        LDR  {dr: reg_4}, {baseR: reg_4}, {pcoffs: pc_i12} => 0xD3 @ dr @ baseR @ 0b00 @ 0`2 @ pcoffs 
        STR  {dr: reg_4}, {baseR: reg_4}, {pcoffs: pc_i12} => 0xD3 @ dr @ baseR @ 0b10 @ 0`2 @ pcoffs 
        LDRI {dr: reg_4}, {baseR: reg_4}, {pcoffs: pc_i12} => 0xD3 @ dr @ baseR @ 0b01 @ 0`2 @ pcoffs 
        STRI {dr: reg_4}, {baseR: reg_4}, {pcoffs: pc_i12} => 0xD3 @ dr @ baseR @ 0b11 @ 0`2 @ pcoffs

        ; store immediate
        STIMM {imm: i12}, {pcoffs: pc_i12} => 0xD4 @ imm @ pcoffs

        ; now we have misc opcodes, wich need less bits.

        ; those 2 are the same, but the pcoffs version uses R15
        ; the zero register, other registers will suppress pcoffs
        JSRR {baseR: reg_4} => {
                $assert(baseR != 0xF, "cant use R15 on JSRR")
                0xD50 @ baseR @ 0`16
        }
        JSR {pcoffs: pc_i16} => 0xD50 @ 0xF @ pcoffs

        JMP {baseR: reg_4} => {
                $assert(baseR != 0xF, "cant use R15 on JMP")
                0xD51 @ baseR @ 0`16
        }
        JMP {pcoffs: pc_i16} => 0xD51 @ 0xF @ pcoffs
        

        BR    {pcoffs: pc_i12} => 0xD52 @ 0b111 @ 0`5 @ pcoffs
        BRNZP {pcoffs: pc_i12} => 0xD52 @ 0b111 @ 0`5 @ pcoffs

        BRN {pcoffs: pc_i12} => 0xD52 @ 0b100 @ 0`5 @ pcoffs
        BRZ {pcoffs: pc_i12} => 0xD52 @ 0b010 @ 0`5 @ pcoffs
        BRP {pcoffs: pc_i12} => 0xD52 @ 0b001 @ 0`5 @ pcoffs

        BRZP {pcoffs: pc_i12} => 0xD52 @ 0b011 @ 0`5 @ pcoffs
        BRNP {pcoffs: pc_i12} => 0xD52 @ 0b101 @ 0`5 @ pcoffs
        BRNZ {pcoffs: pc_i12} => 0xD52 @ 0b110 @ 0`5 @ pcoffs


        NOT {dr: reg_4}, {sr: reg_4} => 0xD53 @ dr @ sr @ 0`12
        LEA {dr: reg_4}, {pcoffs: pc_i16} => 0xD54 @ dr @ pcoffs

	PUSH {sr1: reg_4}, {sr2: reg_4}, {sr3: reg_4}, {sr4: reg_4} => {
		0xD55 @ sr1 @ sr2 @ sr3 @ sr4 @ 0b11 @ 0`2
	}        
	PUSH {sr1: reg_4}, {sr2: reg_4}, {sr3: reg_4} => {
		0xD55 @ sr1 @ sr2 @ sr3 @ 0xF @ 0b10 @ 0`2
	}        
	PUSH {sr1: reg_4}, {sr2: reg_4} => {
		0xD55 @ sr1 @ sr2 @  0xF @ 0xF @ 0b01 @ 0`2
	}        
	PUSH {sr1: reg_4} => {
		0xD55 @ sr1 @ 0xF @  0xF @ 0xF @ 0b00 @ 0`2
	}
	       
	POP {dr1: reg_4}, {dr2: reg_4}, {dr3: reg_4}, {dr4: reg_4} => {
		0xD56 @ dr1 @ dr2 @ dr3 @ dr4 @ 0b11 @ 0`2
	}        
	POP {dr1: reg_4}, {dr2: reg_4}, {dr3: reg_4} => {
		0xD56 @ dr1 @ dr2 @ dr3 @ 0xF @ 0b10 @ 0`2
	}        
	POP {dr1: reg_4}, {dr2: reg_4} => {
		0xD56 @ dr1 @ dr2 @  0xF @ 0xF @ 0b01 @ 0`2
	}        
	POP {dr1: reg_4} => {
		0xD56 @ dr1 @ 0xF @  0xF @ 0xF @ 0b00 @ 0`2
	}        
}

