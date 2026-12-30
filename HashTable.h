// this file defines the public interface of our generic hash table.
// every key is connected to one value and each key can appear only once.
// the table finds the relevant cell using the key and searches only inside that cell.
// collisions are handled by linked lists of key value pairs.

// in the daycare we use this table to find a jerry by his id.
// the multi value hash table also uses it to connect keys to lists of values.
// the internal structure is hidden so both modules use the same public interface.

#ifndef HASH_TABLE_H
#define HASH_TABLE_H
#include "Defs.h"

// hash table type

// a pointer to the private structure defined in the source file.
// users keep this pointer and pass it to the functions below.
// they do not need direct access to the cells or pairs of the table.

typedef struct hashTable_s *hashTable;

// create hash table

// creates a new empty table with the given number of cells.
// the number must be positive and all the functions must be provided.

// the key functions
// the key copy function prepares the key that the table keeps.
// the key free function releases that stored key when needed.
// the key print function prints one key in the chosen format.
// the equal function decides if two keys represent the same key.

// the value functions
// the value copy function prepares the value that belongs to a key.
// the value free function releases that stored value when needed.
// the value print function prints one value in the chosen format.

// the transform function and the table size
// the transform function turns a key into a number for calculating its cell index.
// equal keys must give the same number and the result must stay stable while stored.
// do not change the information in a stored key that affects hashing or equality.
// the number of cells is fixed and does not limit how many pairs can be stored.

// the copy and free functions must agree on the ownership of the stored objects.
// use independent copies or borrowed addresses with a free function that leaves them alive.
// if a copy returns an original address and its free function destroys it,
// a later allocation failure can release that original object during cleanup.

// returns the new table or null if a required function is null, the size is invalid
// or memory cannot be allocated.

hashTable createHashTable(CopyFunction copyKey, FreeFunction freeKey, PrintFunction printKey, CopyFunction copyValue, FreeFunction freeValue, PrintFunction printValue, EqualFunction equalKey, TransformIntoNumberFunction transformIntoNumber, int hashNumber);

// destroy hash table

// releases the cells and pairs and then the table itself.
// every stored key and value is passed to its own free function.
// the free functions decide whether to destroy objects or leave borrowed objects alive.
// the id table of our daycare owns its keys but does not own the jerries.
// do not use the table after this call or use any objects that it has destroyed.
// returns failure if the table is null and success otherwise.

status destroyHashTable(hashTable);

// add to hash table

// receives a table, a key and a value and creates a new mapping.
// a key that already exists is rejected without replacing its value.
// the pair uses the supplied copy functions to prepare the key and value.
// if a later step fails the pair releases whatever it already stored.
// the caller must follow the ownership rules described during creation.

// returns success if the pair was added.
// returns failure if a parameter is null or the key already exists.
// returns memoryproblem if creation, copying or insertion cannot be completed.

status addToHashTable(hashTable, Element key,Element value);

// lookup in hash table

// receives a table and a key and returns its stored value, not a new copy.
// the caller does not receive ownership just by looking up a value.
// do not free a stored value while the table still needs it.
// a value owned by the table can become invalid when its pair or the table is destroyed.
// a borrowed object can remain alive if its actual owner keeps it alive.
// returns null if a parameter is null or the key is not found.

// lookup searches only the list of the cell reached by the key.
// with a good distribution and a bounded average number of pairs per cell,
// this takes constant expected time if hashing and comparison have constant cost.
// with many collisions the search may need to visit all the stored pairs.
// the real cost also depends on the time needed to hash and compare keys.

Element lookupInHashTable(hashTable, Element key);

// remove from hash table

// finds the pair of the given key and removes it from its cell.
// the stored key and value are released through their free functions.
// a pointer to a destroyed object is no longer valid after removal.
// returns failure if a parameter is null or the key does not exist.
// returns success if the pair was removed.

status removeFromHashTable(hashTable, Element key);

// display hash elements

// prints all stored pairs in cell order and in insertion order within each cell.
// each pair prints its key followed by its value using the given functions.
// this is not necessarily the original insertion order of all the pairs.
// the operation goes over the cells and their lists, and tries the other pairs
// even when printing one pair fails.
// returns failure if the table is null or printing fails, and success otherwise.

status displayHashElements(hashTable);

#endif // end of the include guard.
