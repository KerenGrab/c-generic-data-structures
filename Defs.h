// this file holds the common definitions used by all the modules in our project.
// we keep them here so all the generic structures use the same types and function signatures.
// the include guard prevents the definitions from being included more than once in a source file.
// the common libraries provide the functions for memory allocation, printing and strings.

#ifndef DEFS_H_
#define DEFS_H_
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// boolean type

// represents the result of a condition or a comparison.
// false is zero and true is one.
// a status is not a boolean, because success is also zero.
// always compare a returned status with the expected status value.

typedef enum e_bool { false, true } bool;

// status type

// success means the operation finished successfully.
// failure means the operation could not be completed, for example a missing key.
// memoryproblem tells the caller that memory allocation or copying failed.
// the exact effect of a failure depends on the contract of the function.
// for example a printing failure can happen after some information was printed.

// in the daycare a normal failure usually returns control to the menu.
// a memory problem during an update is passed to main so it can clean up and close.
// we do not assume that every failed operation leaves the entire system unchanged.

typedef enum e_status { success, failure, memoryProblem } status;

// generic element

// an element is a void pointer that can hold the address of an object of any type.
// a generic module does not know the actual type or size of that object.
// it uses the functions given by its user to work with the object instead.
// our lists and tables can therefore hold strings, jerries, pairs or other lists.

typedef void * Element;

// generic function pointers and ownership

// the user supplies these functions when creating a generic structure.
// the structure manages its own memory and uses the functions to handle its elements.
// the copy and free functions must agree on the ownership of each stored object.

// a copy function can allocate an independent object that the free function destroys.
// it can also return a borrowed address that the free function must leave alive.
// another option is to transfer ownership by storing the original address and later freeing it.
// this last option is used by the main list of jerries and the lists of hash table pairs.
// it is not safe for copying a nonempty list into two owners of the same objects.

// the caller must also consider partial creation and failed insertions.
// a stored object may be released by its free function if a later step fails.
// in the pair and hash table of our daycare we use independent copies or borrowed addresses.
// this makes cleanup safe even when an insertion fails after copying a key or value.

// copy function

// receives an element and returns the element that the structure will keep.
// returns null if it cannot prepare the element.
// in our system the tables copy their key strings but share the addresses of the jerries.

typedef Element(*CopyFunction) (Element);

// free function

// receives a stored element and releases it according to the ownership rules.
// it may destroy the actual object or leave a borrowed object alive.
// only the main list destroys jerries, while the tables release their own keys and nodes.
// returns a status describing the result of the operation.

typedef status(*FreeFunction) (Element);

// print function

// receives one stored element and prints it in the format chosen by the user.
// the generic structure does not need to know the fields or format of the object.
// returns a status describing the printing operation.

typedef status(*PrintFunction) (Element);

// transform into number function

// receives a generic key and turns it into an integer.
// the hash table uses this number to calculate a valid cell index.
// keys that are considered equal must always give the same number.
// the information used for hashing and equality must stay stable while a key is stored.

typedef int(*TransformIntoNumberFunction) (Element);

// equal function

// receives two generic elements and returns true when they match, and false otherwise.
// the meaning of the comparison depends on the function that the user provides.
// it can compare two complete objects or their addresses.
// a separate search function of this same type can compare a stored object with a search key.
// for example the stored object can be a jerry and the search key can be his id string.
// the caller must provide parameters of the types expected by the chosen function.

typedef bool(*EqualFunction) (Element, Element);

#endif // end of the include guard.
