
we use custoasm [https://github.com/hlorenzi/customasm] to define
the assembly semantics in lc-3.asm

but since standard lc-3 assembly is not supported by custoasm
(no : to define labels, # for decimals and x for hex, ...) we have a script
py.py to translate the syntax. add new files on the ./translate_asm.sh script

the python script currently has some limitations, it cant use literals in the
offset of pc-relative instructions (BR, LD, ST ...), since custoasm rules
treat labels and int literals the same. also it cant translate some .STRINGZ
directives if a label is also defined on the same line, just put the directive
on its own line. but those changes are pretty easy to do and keeps the code
compatible with standard assemblers.

the assembler was tested against my fork of the laser assembler, since the
standard lc-3 tools were not working well on my computer. it generates the
exact same binary code, use diff to check. my fork is pretty simple, it just
fixes the headers to make the code actually build and add support for \e (escape).

https://github.com/Richard-de-Jesus/laser 
