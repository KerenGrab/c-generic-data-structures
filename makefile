TARGET = JerryBoree

# this file defines how we build the jerryboree program.
# every c source file is compiled separately into its own object file.
# after all the object files are ready, we link them into one executable.

# this way we do not need to compile the whole program every time we change something.
# each rule tells make which files are needed to build a specific target.
# if a dependency is newer than its target, make builds that target again.
# we list the relevant header files as well as the source files.
# this helps keep the different modules consistent when a shared definition changes.

# we use the c99 standard because our definitions file declares its own bool type.
# this also includes the names true and false, which are reserved in c23.
# we enable the common compiler warnings to help us find possible problems.

# building the final program

# this is the first target, so make uses it by default.
# it depends on the object files of the main program and all five modules.
# the linker connects the functions used by one module to their definitions in another.
# the result is the executable that we use to run the daycare.

JerryBoree: JerryBoreeMain.o Jerry.o LinkedList.o KeyValuePair.o HashTable.o MultiValueHashTable.o
	gcc -std=c99 -Wall JerryBoreeMain.o Jerry.o LinkedList.o KeyValuePair.o HashTable.o MultiValueHashTable.o -o JerryBoree

# main program

# the main program connects the jerry module with the generic data structures.
# it depends on their public interfaces and the common definitions.
# the compile command creates only the object file without linking the program.

JerryBoreeMain.o: JerryBoreeMain.c Defs.h Jerry.h LinkedList.h HashTable.h MultiValueHashTable.h
	gcc -std=c99 -Wall -c JerryBoreeMain.c

# jerry module

# this module handles the objects of the daycare and their information.
# it uses its own header and the common types from the definitions file.

Jerry.o: Jerry.c Jerry.h Defs.h
	gcc -std=c99 -Wall -c Jerry.c

# linked list module

# the linked list is a generic module and does not depend on the jerry module.
# it works with the generic element type and the functions from the definitions file.

LinkedList.o: LinkedList.c LinkedList.h Defs.h
	gcc -std=c99 -Wall -c LinkedList.c

# key value pair module

# this module keeps a generic key and its value.
# it can be compiled separately without knowing how the hash table uses its pairs.

KeyValuePair.o: KeyValuePair.c KeyValuePair.h Defs.h
	gcc -std=c99 -Wall -c KeyValuePair.c

# hash table module

# the hash table uses linked lists to keep its key value pairs.
# this is why its rule also depends on the headers of these two modules.
# changes inside their source files do not require compiling this module again.
# their updated object files are used when linking the final program.

HashTable.o: HashTable.c HashTable.h LinkedList.h KeyValuePair.h Defs.h
	gcc -std=c99 -Wall -c HashTable.c

# multi value hash table module

# this module uses the regular hash table and the linked list together.
# it depends on both interfaces because every key is connected to a list of values.

MultiValueHashTable.o: MultiValueHashTable.c MultiValueHashTable.h HashTable.h LinkedList.h Defs.h
	gcc -std=c99 -Wall -c MultiValueHashTable.c

# cleaning the project

# running make clean removes the object files and the executable.
# our source files and header files stay unchanged.
# after cleaning, the next build needs to compile all the modules again.

clean:
	rm -f *.o JerryBoree
