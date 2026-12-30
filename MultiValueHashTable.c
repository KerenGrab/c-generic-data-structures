// this file contains the implementation of our generic multi value hash table.
// regular hash tables connect every key to one value.
// in this module we want to keep several values under the same key.

// instead of writing another hash table from the beginning we use the one we already have.
// the value of every key in the inner table is a linked list.
// each of these lists holds the actual values of its key in the order they were added.
// the inner table handles the keys and collisions, and the lists handle the values.

// in our daycare the keys are names of physical characteristics and the values are jerries.
// for example all the jerries that have a height are kept in the same list under that key.
// when we search for a characteristic we only need to look at its own list.
// we do not need to search through all the jerries in the daycare.

// this module does not know anything about jerries or their characteristics.
// it gets all the functions it needs from the user just like our other generic modules.
// this allows us to use it with different types of keys and values.
#include "MultiValueHashTable.h"
#include "HashTable.h"

// multi value hash table structure

// the structure is defined here so other modules cannot access its fields directly.
// we keep the inner hash table and the functions that we need for creating lists.
// the inner table has its own functions for handling keys and lists.
// we do not need to save all of those functions again in this structure.
struct MultiValueHashTable_s {
    // the inner table connects each key to a separate linked list of values.
    // this module owns the inner table and destroys it when it is no longer needed.
    hashTable table;
    // these functions work with one actual value and not with a whole linked list.
    // we give them to every new list when we create it.
    // the search function allows us to find a value using only part of its information.
    CopyFunction copyValue;
    FreeFunction freeValue;
    PrintFunction printValue;
    EqualFunction searchValue;
    // we save this function separately because we also need to print individual keys.
    PrintFunction printKey;
};

// private helper functions

// these functions connect the inner hash table to the linked list module.
// the inner table works with generic elements, so we provide functions that know
// how to treat its values as linked lists.

// copy values list

// receives a list and creates a new list with the same functions and elements.
// the inner table uses this function when it creates a new key value pair.

// in this module we only give empty lists to the inner table when adding a key.
// copying an empty list takes constant time and does not copy any actual values.
// this also avoids sharing ownership of the same nodes or elements between lists.
// the temporary list still belongs to us and we can destroy it after the insertion.

// returns the new list or null if the copy fails.
static Element copyValuesList(Element list) {
    return (Element)copyList((LinkedList)list);
}

// free values list

// receives the list that belongs to a key and passes it to the destroy function.
// this function is called by the inner table when it releases a stored list.
// the linked list releases its nodes and calls the free function of each actual value.

// in our daycare the values are borrowed jerry pointers, so freeing these lists
// does not destroy the jerries themselves. the main list is responsible for that.
static status freeValuesList(Element list) {
    return destroyList((LinkedList)list);
}

// print values list

// prints all the values of a key using the display function of the linked list.
// the list goes over its elements and calls the print function it received.
// this way neither this helper nor the inner table needs to know the actual value type.
// returns the status of the display operation.
static status printValuesList(Element list) {
    return displayList((LinkedList)list);
}

// compare values

// compares two values by their addresses in memory.
// when removing a value we first search for it using the search function of the user.
// this search returns the actual element stored in the list.
// we can then use its address to find the exact element that needs to be removed.
// there is no need for another comparison function from the user.
static bool isSameValue(Element firstValue, Element secondValue) {
    return firstValue == secondValue;
}

// public functions

// create multi value hash table

// creates an empty multi value hash table with an inner regular hash table.
// receives the functions for working with keys and actual values.
// we check that every required function exists and that the table size is positive.

// when we create the inner table we pass the key functions directly to it.
// for its value functions we use our private helpers because its values are lists.
// the functions for the actual values are saved in our own structure instead.
// we will use them whenever we need to create a list for a new key.

// if creating the inner table fails, we send the partially created structure
// to its own destroy function so the allocated memory is released.
// returns the new table or null if the parameters are invalid or creation fails.
MultiValueHashTable createMultiValueHashTable(CopyFunction copyKey, FreeFunction freeKey, PrintFunction printKey,
                                              CopyFunction copyValue, FreeFunction freeValue, PrintFunction printValue,
                                              EqualFunction equalKey, EqualFunction searchValue,
                                              TransformIntoNumberFunction transformIntoNumber, int hashNumber) {
    MultiValueHashTable newTable;
    if (!copyKey || !freeKey || !printKey || !copyValue || !freeValue || !printValue || !equalKey ||
        !searchValue || !transformIntoNumber || hashNumber <= 0) {
        return NULL;
    }

    newTable = (MultiValueHashTable)malloc(sizeof(struct MultiValueHashTable_s));
    if (!newTable) {
        return NULL;
    }
    newTable->table = createHashTable(copyKey, freeKey, printKey,
                                      copyValuesList, freeValuesList, printValuesList,
                                      equalKey, transformIntoNumber, hashNumber);
    if (!newTable->table) {
        destroyMultiValueHashTable(newTable);
        return NULL;
    }
    newTable->copyValue = copyValue;
    newTable->freeValue = freeValue;
    newTable->printValue = printValue;
    newTable->searchValue = searchValue;
    newTable->printKey = printKey;
    return newTable;
}

// destroy multi value hash table

// releases the inner table before releasing the multi value table itself.
// the inner table destroys its key value pairs through its own destroy function.
// each pair releases its key and calls our helper to destroy its list of values.
// the list then releases its nodes and handles the actual values using its free function.

// this chain of calls keeps memory management inside the module that is responsible for it.
// we do not need to go over all the keys or manually destroy the lists here.
// the function also works if the inner table was not successfully created.
// returns failure if the table is null and success otherwise.
status destroyMultiValueHashTable(MultiValueHashTable table) {
    if (!table) {
        return failure;
    }
    if (table->table) {
        destroyHashTable(table->table);
    }
    free(table);
    return success;
}

// add to multi value hash table

// adds a value at the end of the list that belongs to the given key.
// we first search for the key in the inner table to see if its list already exists.
// if the key exists we can use its current list without creating another pair.
// this is what allows one key to hold several values without repeating the key.

// if the key is new we first create an empty list using the value functions.
// we give this list to the inner table, which creates its own copy of the list.
// our temporary list can be destroyed whether the insertion succeeds or fails.
// we then get the actual list stored inside the table and add the value to it.

// adding at the end preserves the order in which the values were added.
// in the daycare this means that jerries are kept in the order they got the characteristic.
// if the first value could not be added, we remove the newly created empty entry.
// this keeps the table from reporting that a key exists when it has no values.

// returns failure for invalid pointers, or the status of the insertion.
// a memory problem is passed back to the caller so it can handle the cleanup.
status addToMultiValueHashTable(MultiValueHashTable table, Element key, Element value) {
    LinkedList values;
    LinkedList emptyList;
    status result;
    if (!table || !key || !value) {
        return failure;
    }

    values = (LinkedList)lookupInHashTable(table->table, key);
    if (!values) {
        // the temporary list and the list stored by the inner table are separate objects.
        // we only copy an empty list, so there are no actual values to copy at this stage.
        emptyList = createLinkedList(table->copyValue, table->freeValue, table->printValue,
                                     isSameValue, table->searchValue);
        if (!emptyList) {
            return memoryProblem;
        }
        result = addToHashTable(table->table, key, emptyList);
        destroyList(emptyList);
        if (result != success) {
            return result;
        }
        // we need to use the stored list and not the temporary one that we just destroyed.
        values = (LinkedList)lookupInHashTable(table->table, key);
    }

    result = appendNode(values, value);
    // if the list is still empty after a failed append we remove its key as well.
    // if it already contains values we leave those values in the table.
    if (result != success && getLengthList(values) == 0) {
        removeFromHashTable(table->table, key);
    }
    return result;
}

// lookup in multi value hash table

// receives a key and gives back the linked list of all its values.
// the inner hash table already knows how to find the correct list using the key.
// we reuse its lookup function instead of searching through all the lists ourselves.

// returns the original list that belongs to the inner table and not a copy.
// the caller can use it to read the values without allocating more memory.
// the caller should not destroy the list or change its contents directly,
// because the multi value table is responsible for keeping its keys and lists consistent.
// the list may stop existing when its last value is removed or the table is destroyed.

// returns null if the key does not exist or if one of the parameters is null.
LinkedList lookupInMultiValueHashTable(MultiValueHashTable table, Element key) {
    if (!table || !key) {
        return NULL;
    }
    return (LinkedList)lookupInHashTable(table->table, key);
}

// remove from multi value hash table

// removes one value from the list of a specific key.
// we first find the relevant list using the lookup function of the inner table.
// we then search inside this list using the part of the value that we received.
// in our daycare this part is the id of the jerry we want to remove.

// there are two different comparisons here, one for finding a value by its information
// and another for deleting the exact element that was found.
// we use the search function of the user for the first step and our address comparison
// for the second step. this lets us remove a value without knowing its actual type.

// if the list still has other values we keep the key and its list in the table.
// if the removed value was the last one, we remove the key from the inner table too.
// the inner table then releases the key and the empty list through its free functions.
// this keeps every stored key connected to at least one value.

// returns failure if a parameter is null or the key or matching value does not exist.
// otherwise returns the result of the removal operation.
status removeFromMultiValueHashTable(MultiValueHashTable table, Element key, Element partOfValue) {
    LinkedList values;
    Element valueToRemove;
    status result;
    if (!table || !key || !partOfValue) {
        return failure;
    }

    values = (LinkedList)lookupInHashTable(table->table, key);
    if (!values) {
        return failure;
    }
    valueToRemove = searchByKeyInList(values, partOfValue);
    if (!valueToRemove) {
        return failure;
    }
    result = deleteNode(values, valueToRemove);
    if (result != success) {
        return result;
    }
    // removing the key also destroys the list, so we must not access it after this call.
    if (getLengthList(values) == 0) {
        return removeFromHashTable(table->table, key);
    }
    return success;
}

// display multi value hash elements by key

// prints one key and all the values connected to it.
// we first find the list of the key in the inner table.
// if the key does not exist there is nothing to print and we return failure.

// we print the key using the print function that we saved when creating the table.
// then we ask the linked list to print all its values in their original insertion order.
// the actual format of the key and the values is decided by the user of the module.

// in the daycare this is used to print all the jerries that have a certain characteristic.
// we only visit the values of that characteristic and not all the values in the table.
// returns failure if the parameters are invalid, the key is missing or printing fails.
// returns success if the key and all its values were printed successfully.
status displayMultiValueHashElementsByKey(MultiValueHashTable table, Element key) {
    LinkedList values;
    if (!table || !key) {
        return failure;
    }
    values = (LinkedList)lookupInHashTable(table->table, key);
    if (!values) {
        return failure;
    }
    if (table->printKey(key) != success) {
        return failure;
    }
    return displayList(values);
}
