# super-LC-3
the ideia is to take LC-3 and add instructions and addressing modes to improve code density,
while keeping most core features: 16 bits registers, 128KiB memory and load-store arch

it is binary compatible with LC-3 code, so you can mix and match LC-3 and super-LC-3 code,
using the reserved opcode (1101) to encode 32 and 48 bits instruction.

we rely on custoasm to assemble the assembly code, also a python script for translating syntax,
any recent-ish version should be enough
