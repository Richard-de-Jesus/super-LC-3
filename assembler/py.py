from operator import concat
import typing



#def check_directive(line: str) -> bool:
#
#    if line.startswith(".FILL"):
#        return True
#    elif line.startswith(".ORIG"):
#        return True
#    elif line.startswith(".END"):
#        return True
#    elif line.startswith(".STRINGZ"):
#        return True
#
#    return False

def get_ident(text: str) -> str:
    result: str = ""
    for ch in text:
        if ch.isalpha() or ch == '_':
            result += ch
            # dont accept 1st char if it is digit
        elif ch.isdigit() and len(result) != 0:
            result += ch
        else:
            break

    return result

def get_label_or_opcode(line: str, idx: int) -> str:
    result: str = get_ident(line)

    names: list[str]  = ["ADD", "AND", "JMP", "JSR", "JSRR", "LD", "LDI", "LDR",
        "ST", "STI", "STR", "TRAP", "LEA", "NOT", "RET", "RTI",
        "HALT", "OUT", "IN", "GETC", "PUTS", "PUTSP",
        "BR", "BRN", "BRZ", "BRP", "BRZP", "BRNP", "BRNZ", "BRNZP"]
    
    zero_arg: list[str] = ["OUT", "PUTS", "GETC", "HALT", "RET", "PUTSP"]

    super_names: list[str] = ["SUB", "MUL", "OR", "XOR", "SHL", "SHR", "SHRA",
        "LDRI", "STRI", "STIMM"]

    upp: str = result.upper()
    global is_super
    # customasm is case insensitive
    if upp in names or (is_super and upp in super_names):
        # zero argument instructions need a extra newline
        if result.upper() in zero_arg:
            result += '\n'
        result = '\t' + result
        
        return result # opcode

    if idx == 0:
        result += ":\n" # add colon that customasm requires for label definition
    return result

def get_directive(text: str) -> str:

    #print("@@" + text + "@@")
    if text.startswith(".FILL"):
        return "FILL"
    elif text.startswith(".ORIG"):
        return "ORIG"
    elif text.startswith(".STRINGZ"):
        # customasm only uses strings in #d directives
        # 1st byte is empty, equivalent to utf16 big endian
        idx = len(".STRINGZ")
        quote_count = 0
        result = ""
        while quote_count < 2:
            
            if text[idx] == '"' and text[idx - 1] != '\\':
                quote_count += 1
            # add null terminator before quotes
            if quote_count == 2:
                result += '\0'
            # customasm does not support \e for escape, use raw code
            if text[idx] == '\\' and text[idx + 1] == 'e':
                result += '\\' + "x1B"
                idx += 2
            else:
                result += text[idx]
                idx += 1
        
        return "#d $utf16be(" + result + ')\n'
    elif text.startswith(".END"):
        # END is not necessary, we emit a comment so that the
        # main loop skip over 4 chars in the line
        return ";END" # END dont output any data
    else:
        return '.'

import sys

is_super: bool = False

def main():
    if len(sys.argv) != 3:
        print("error, reguire file and wich ISA to use", file = sys.stderr)
    with open(sys.argv[1], "r") as file:

        global is_super
        if sys.argv[2] == "lc-3":
            print("#include \"../lc-3.asm\"")
        elif sys.argv[2] == "super-lc-3":
            print("#include \"../super_lc-3.asm\"")
            is_super = True
        print("value of is_super: ", is_super)
        for line in file:
            
            code: str  = line.lstrip()

            length = len(code)
            idx = 0
            
#            print("debug: " + code, end="")
            while idx < length:
                ch = code[idx]
                if ch == ';':
                    # print rest of line and skip to next line
                    print(code[idx:], end = "")
                    break
                elif ch == '.':
                    dir = get_directive(code[idx:])
                    idx += len(dir)
                    print(dir + " ", end = "")
                elif ch == '#':
                    # if next char is digit or minus, assume it is
                    # a decimal literal, skip the #
                    if code[idx + 1].isdigit() or code[idx + 1] == '-':
                        pass
                    else:
                        print(ch, end = "")
                elif ch == 'x':
                    first = code[idx + 1].upper()
                    # convert hexadecimal notation from x123 to 0x123
                    if first.isdigit() or (first >= 'A' and first <= 'F'):
                       print("0x", end = "")
                    else:
                        print(ch, end="") 
                elif ch.isalpha():
                    # if at the start of line, may be a labeli definition
                    data = get_label_or_opcode(code[idx:], idx)
                    print(data, end = " ")
                    idx += len(data) - 1
                
                else:
                    print(ch, end = "")    
                idx += 1

main()    
