// this file defines the public interface of our generic multi value hash table.
// unlike a regular hash table, this table can connect one key to many values.
// every key has its own linked list, and the values stay in the order they were added.

// we use the regular hash table to connect each key to its list of values.
// this allows us to reuse the existing hash table and linked list modules
// without implementing the same data structures again.

// in our daycare the keys are names of physical characteristics.
// the values of each key are the jerries that have that characteristic.
// for example a key for height allows us to find all the jerries that have
// information about their height without going over all the jerries in the daycare.

// the table is generic, so it does not need to know anything about jerries.
// the user decides how the keys and values are copied, freed, printed and compared.
// this file includes the linked list interface because the lookup function returns a list.

#ifndef MULTIVALUEHASHTABLE_H
#define MULTIVALUEHASHTABLE_H
#include "Defs.h"
#include "LinkedList.h"


// multi value hash table type

// a pointer to the actual structure of the multi value hash table.
// the internal fields are defined only in the source file.
// the user can work with the table through its public functions without knowing
// how the inner hash table is organized or how its lists are managed.
// this keeps the implementation separate from the rest of the system.

typedef struct MultiValueHashTable_s* MultiValueHashTable;


// create multi value hash table

// creates a new empty table and its inner hash table.
// the user must provide all the functions that the table needs to work with its data.
// the key functions and the value functions are separate because the keys and values
// can be of different types and can have different rules for managing memory.

// the key functions
// the copy function of the key decides what the table will keep for each new key.
// the free function releases the stored key when it is no longer needed.
// the print function decides how the key will be printed before its values.
// the equal function checks if two keys represent the same key.

// the value functions
// the copy function of the value decides what each linked list will keep.
// it can create a new object or return the address of an existing object.
// the free function releases the stored value according to its ownership.
// the print function prints one value, not the whole list of values.
// the copy and free functions must work together to prevent memory problems.

// the search function
// receives a stored value first and the information we want to search for second.
// the information can be of a different type than the value itself.
// for example in our daycare a value is a jerry and the search information is his id.
// the remove function uses this comparison to find the correct value inside a list.
// the same search function is used for all the lists in the table.

// the hash function and the table size
// the transform function turns a key into a number for the inner hash table.
// keys that are considered equal must give the same number.
// the number of cells must be greater than zero.
// it controls the size of the inner hash table and not the number of values per key.

// returns the new table if the creation succeeds.
// returns null if a required function is null, the size is not positive,
// or the required memory could not be allocated.

// do not change a stored key in a way that changes its hash or its equality result.
// if a key copy returns the original address, cleanup of a failed insertion can call
// its free function, so the caller must choose compatible ownership rules.

MultiValueHashTable createMultiValueHashTable(CopyFunction copyKey, FreeFunction freeKey, PrintFunction printKey,
                                              CopyFunction copyValue, FreeFunction freeValue, PrintFunction printValue,
                                              EqualFunction equalKey, EqualFunction searchValue,
                                              TransformIntoNumberFunction transformIntoNumber, int hashNumber);


// destroy multi value hash table

// destroys the table together with its inner hash table and all its lists.
// the stored keys and values are released using the free functions given by the user.
// each list is destroyed through the linked list module.

// destroying a stored value does not always mean destroying the original object.
// in our daycare the table owns its key strings and its lists, but not the jerries.
// the main linked list owns the jerries, so the value free function leaves them alive.

// the user must not use the table or any of its internal lists after this call.
// returns failure if the table is null and success otherwise.

status destroyMultiValueHashTable(MultiValueHashTable table);


// add to multi value hash table

// receives a table, a key and a value that we want to connect to that key.
// if the key already exists, the new value is added to the end of its existing list.
// if the key does not exist, the table creates a new list for it.
// the first value becomes the first element in that list.

// the key is stored using the key copy function when a new key is created.
// the value is stored using the value copy function when it is added to the list.
// the user must follow the ownership rules of these functions after a successful add.
// adding a value does not replace the previous values of the same key.
// this module does not check for duplicate values before adding them.

// in our daycare the order of the values is important because it tells us
// which jerry received a specific characteristic first.
// the table does not keep a new key without values if adding its first value fails.

// returns success if the value was added.
// returns failure if the table, key or value is null.
// returns memoryproblem if the required allocation or copy fails.

status addToMultiValueHashTable(MultiValueHashTable table, Element key, Element value);


// lookup in multi value hash table

// receives a table and a key and returns the linked list of all its values.
// the values are available in the same order in which they were added.
// returns null if a parameter is null or if the key does not exist.

// the returned list is the original list stored inside the table and not a copy.
// the table is still responsible for managing and destroying that list.
// the user can read its length and access its elements using the linked list interface.
// the user must not add or remove nodes directly or destroy the returned list.
// all changes should go through the multi value hash table functions.
// otherwise the table could keep a key without values or a pointer to freed memory.

// the list remains valid until its last value is removed or the table is destroyed.
// any stored value that is removed may also become invalid according to its ownership.
// finding the list takes constant expected time when the keys are well distributed
// and the average number of pairs per cell stays bounded, assuming constant key operation costs.
// if many keys collide, the inner table can take longer to find the list.
// reading the values from the returned list is a separate operation.

LinkedList lookupInMultiValueHashTable(MultiValueHashTable table, Element key);


// remove from multi value hash table

// receives a table, a key and the information that identifies a value to remove.
// first the table finds the list that belongs to the given key.
// then it uses the search function to find the first value that matches the information.
// the matching value is removed from the list and handled by the value free function.
// all the remaining values keep their original order.

// in our daycare the key is a characteristic name and the search information is a jerry id.
// this allows us to remove one jerry from the group of jerries with that characteristic
// without removing the other jerries or destroying the original jerry object.

// if the removed value was the last one, the table removes the key and its empty list.
// after this happens any previously returned pointer to that list is no longer valid.
// this keeps the table from holding keys that have no values.

// finding the key has the same expected and worst case costs as the inner table lookup.
// searching and removing the value takes time proportional to the length of its list,
// when the comparison and free functions take constant time.
// the function does not search through the values of unrelated keys.

// returns failure if a parameter is null, the key does not exist or no value matches.
// returns success when the removal finishes successfully.

status removeFromMultiValueHashTable(MultiValueHashTable table, Element key, Element partOfValue);


// display multi value hash elements by key

// receives a table and a key and prints the key followed by all its values.
// the key print function prints the given key and the linked list prints the values
// using the value print function that the user gave when the table was created.

// the values are printed from the first to the last in their insertion order.
// in our daycare this is the order in which the jerries received the characteristic.
// only the values of the requested key are printed, not the entire table.

// returns failure if a parameter is null, the key does not exist or printing fails.
// returns success if the key and all its values were printed successfully.

status displayMultiValueHashElementsByKey(MultiValueHashTable table, Element key);

#endif // this closes the include guard of the multi value hash table header file
