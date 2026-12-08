package main

//import "assembler"
import "core:fmt"
import "core:os"
import "simulator"


main :: proc() {
	argc := len(os.args)
	if argc < 2 {
		fmt.println("slc-3 [image_file] ...")
		os.exit(2)
	} /*
	c, err := os.read_entire_file(os.args[1], context.allocator)
	terr := assembler.lex(string(c))
	*/

	//_a, err0 := assembler.assemble(string(c))

	//fmt.println(err0)
	simulator.run_classic_simulator(os.args[1:])


}
