
#subruledef reg {
	R0 => 0`3,
	R1 => 1`3,
	R2 => 2`3,
	R3 => 3`3,
	R4 => 4`3,
	R5 => 5`3,
	R6 => 6`3,
	R7 => 7`3,
}

#bankdef {
	bits: 16
	;addr = 0x0000
	;size = 0xFFFF
	outp: 0x0
}

#ruledef {
	ADD {dr: reg}, {sr1: reg}, {sr2: reg} => 0x1 @ dr @ sr1 @ 0`3 @ sr2
	ADD {dr: reg}, {sr1: reg}, {imm: i5} => 0x1 @ dr @ sr1 @ 1`1 @ imm
	AND {dr: reg}, {sr1: reg}, {sr2: reg} => 0x5 @ dr @ sr1 @ 0`3 @ sr2
	AND {dr: reg}, {sr1: reg}, {imm: i5} => 0x5 @ dr @ sr1 @ 1`1 @ imm

	BR    {pcoffs: i9 } => 0x0 @ 0b111 @ pcoffs
	BRNZP {pcoffs: i9 } => asm {BR} ; BR is alias to BRNZP
	BRN   {pcoffs: i9 } => 0x0 @ 0b100 @ pcoffs
	BRZ   {pcoffs: i9 } => 0x0 @ 0b010 @ pcoffs
	
	BRP   {pcoffs: i9 } => 0x0 @ 0b001 @ pcoffs
	BRZP  {pcoffs: i9 } => 0x0 @ 0b011 @ pcoffs
	BRNP  {pcoffs: i9 } => 0x0 @ 0b101 @ pcoffs
	BRNZ  {pcoffs: i9 } => 0x0 @ 0b110 @ pcoffs
	 
	JMP {baseR: reg} => 0xC @ 0`3 @ baseR @ 0`6
	JSR {pcoffs: i11} => 0x4 @ 1`1 @ pcoffs
	JSRR {baseR: reg} => 0x4 @ 0`3 @ baseR @ 0`6
	LD {dr: reg}, {pcoffs: i9} => 0x2 @ dr @ pcoffs 	
	LDI {dr: reg}, {pcoffs: i9} => 0xA @ dr @ pcoffs 	
	LDR {dr: reg}, {baseR: reg} {pcoffs: i6} => 0x6 @ dr @ baseR @ pcoffs

	LEA {dr: reg}, {pcoffs: i9} =>0xE @ dr @ pcoffs
	NOT {dr: reg}, {sr: reg} => 0x9 @ dr @ sr @ 0b111_111
	RET => asm {JMP R7}
	RTI => 0x8000
	
	ST {sr: reg}, {pcoffs: i9} => 0x3 @ sr @ pcoffs 	
	STI {sr: reg}, {pcoffs: i9} => 0xB  @ sr @ pcoffs 	
	STR {sr: reg}, {baseR: reg} {pcoffs: i6} => 0x7 @ sr @ baseR @ pcoffs 	

	TRAP {imm: u8} => 0xF0 @ imm

	; psuedo ops
	GETC => 0xF020
	OUT => 0xF021
	PUTS => 0xF022
	IN => 0xF023
	PUTSP => 0xF024
	HALT => 0xF025

	; directives
	FILL {imm:i16} => imm
	ORIG {imm:u16} => imm
}
