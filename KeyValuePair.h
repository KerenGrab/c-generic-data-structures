// this file defines the public interface of our generic key value pair.
// every pair keeps one key and one value that belongs to that key.
// the key and the value can have different types, so each one gets its own functions.

// in our hash table every linked list keeps pairs of this type.
// the hash table uses the key to find the correct pair and get its value.
// the pair itself does not need to know how the hash table or the linked list works.

#ifndef KEYVALUEPAIR_H
#define KEYVALUEPAIR_H
#include "Defs.h"


// key value pair type

// a pointer to the actual structure of the pair.
// the structure is hidden inside the source file, so other modules can work
// with the pair only through the functions defined here.

typedef struct KeyValuePair_s* KeyValuePair;


// create key value pair

// creates a new pair from the key and value that we received.
// receives separate copy, free and print functions for the key and the value.
// the equal function tells the pair how to compare its key with another key.

// the pair keeps whatever the copy functions return.
// this can be a new copy of an object or its original address.
// the copy and free functions must agree on who owns the object.

// if the value cannot be copied, the key already stored in the pair is released
// using its free function, and the partially created pair is destroyed.
// returns null if a required pointer is null or an allocation or copy fails.

// if the key copy returns the original address and its free function destroys it,
// a failure while copying the value can also destroy that original key.
// use separate copies or borrowed objects if the caller needs to keep its originals alive.
// the hash table can also destroy a completed pair if attaching it to a cell fails.
// this is why the ownership rules must cover failed operations as well as successful ones.

KeyValuePair createKeyValuePair(CopyFunction copyKey, FreeFunction freeKey, PrintFunction printKey,
                                CopyFunction copyValue, FreeFunction freeValue, PrintFunction printValue,
                                EqualFunction equalKey, Element key, Element value);


// destroy key value pair

// releases the key and the value using the free functions given during creation.
// after that the memory of the pair itself is released.

// in our id table the key is a copy of the id, but the value points to a jerry.
// destroying the pair releases the key without destroying the actual jerry.
// returns failure if the pair is null and success otherwise.

status destroyKeyValuePair(KeyValuePair pair);


// display value

// prints only the value using the print function that belongs to it.
// the pair does not need to know the type or the printing format of the value.
// returns failure if the pair is null, otherwise returns the result of printing.

status displayValue(KeyValuePair pair);


// display key

// prints only the key using its own print function.
// keeping the two printing functions separate allows the hash table to decide
// when to print the key and when to print the value.
// returns failure if the pair is null, otherwise returns the result of printing.

status displayKey(KeyValuePair pair);


// get value

// returns the value already stored in the pair and not a new copy.
// the hash table uses this function after finding a pair by its key.
// the caller does not receive ownership of the stored value.
// returns null if the pair is null.

// the returned address may become invalid when the pair releases its value.
// its lifetime depends on the free function and the owner of the actual object.

Element getValue(KeyValuePair pair);


// get key

// returns the key already stored in the pair and not a new copy.
// the caller should not free or change the stored key.
// returns null if the pair is null.

// the stored key must stay valid and unchanged while it is used for hashing or comparison.
// the returned address may become invalid when the pair is destroyed.

Element getKey(KeyValuePair pair);


// equal key

// compares the key stored in the pair with the key that we received.
// the comparison is done using the equal function given during creation.
// this allows the hash table to search for a pair without knowing the key type.
// returns true if the keys match and false if they do not or a pointer is null.

bool isEqualKey(KeyValuePair pair, Element key);

#endif // this closes the include guard of the key value pair header file.
