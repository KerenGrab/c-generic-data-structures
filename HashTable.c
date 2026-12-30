// this file contains the implementation of our generic hash table.
// the main purpose of this module is to connect every key to a value
// and allow us to find the value without going over the entire table.

// the hash table is built using an array of linked lists.
// every cell in the array can hold a linked list of key value pairs.
// when different keys get the same cell index we keep their pairs
// inside the same linked list. this method is called chaining.

// instead of implementing the linked list and the key value pair again,
// we use the modules that we already created for this project.
// we only work with them through the functions in their header files.
// this way every module is responsible for its own implementation.

// the hash table is generic and does not know what its keys and values are.
// in our daycare we use it to connect every id to its jerry.
// we also use it inside the multi value hash table to connect
// every physical characteristic name to a linked list of jerries.

#include "HashTable.h"
#include "LinkedList.h"
#include "KeyValuePair.h"


// hash table structure

// the actual structure of the hash table is defined only inside this file.
// other modules can use the table but cannot directly access its internal fields.
// this is how we keep the encapsulation of our generic data structure.

struct hashTable_s {
    // an array of linked lists that hold the key value pairs.
    // a cell starts null and gets a list when we first need to add a pair.
    // an allocated list can remain empty after removing its last pair.
    LinkedList* cells;

    // the total number of cells in the array.
    // we receive this number when the table is created.
    int hashNumber;

    // the functions that know how to work with the keys and values.
    // we save them here because every new pair needs these functions.
    CopyFunction copyKey;
    FreeFunction freeKey;
    PrintFunction printKey;
    CopyFunction copyValue;
    FreeFunction freeValue;
    PrintFunction printValue;

    // the functions that allow us to compare keys and calculate their cell index.
    EqualFunction equalKey;
    TransformIntoNumberFunction transformIntoNumber;
};



// private helper functions

// all the following functions are static because we only need them inside this file.
// some of them are passed to the linked lists that we create inside the table.
// the linked list is generic so it needs these functions to work with our pairs.



// keep same pair

// receives a pair and returns its original address without creating a copy.
// the hash table already created the pair before giving it to the linked list.

// after a successful append the linked list becomes responsible for the pair.
// this way we avoid creating unnecessary copies and allocating extra memory.

static Element keepSamePair(Element pair) {
    return pair;
}


// free pair

// receives a generic element that represents a key value pair.
// we convert it back to its actual type and call its destroy function.

// the linked list uses this function when a pair is removed or when
// the entire list is destroyed.
// the pair module is responsible for releasing its own key and value.

static status freePair(Element pair) {
    return destroyKeyValuePair((KeyValuePair)pair);
}


// print pair

// prints the key and then the value of a specific pair.
// we use the functions of the pair module instead of accessing its fields.

// the actual printing format is decided by the functions that the user
// gave us when the hash table was created.
// returns failure if one of the printing operations fails.

static status printPair(Element pair) {
    if (displayKey((KeyValuePair)pair) != success) {
        return failure;
    }
    return displayValue((KeyValuePair)pair);
}


// compare pairs

// checks if two pointers point to the exact same pair in memory.
// when we remove a pair from a cell we already know which pair we want to remove.
// because of this we can compare their addresses instead of comparing their keys
// or the information inside their values.

static bool isSamePair(Element firstPair, Element secondPair) {
    return firstPair == secondPair;
}


// search pair by key

// receives a complete pair and a key that we want to find.
// we use the comparison function of the pair module to check if the keys match.

// this function allows the linked list to search for a pair using only its key.
// the linked list does not need to know what a key value pair contains.

static bool pairHasKey(Element pair, Element key) {
    return isEqualKey((KeyValuePair)pair, key);
}


// find cell index

// calculates the position of a key inside the array of the hash table.
// first we use the function that transforms the generic key into a number.
// then we calculate the remainder using the number of cells in the table.

// a negative number can give us a negative remainder in c.
// in this case we add the number of cells to get a valid array index.
// the final index is always between zero and the size of the table minus one.

// this private function expects a valid table and a valid key.
// the public functions check these pointers before calling the search or removal helpers.
// the positive table size and transform function were checked during creation.

static int findCellIndex(hashTable table, Element key) {
    int index = table->transformIntoNumber(key) % table->hashNumber;
    if (index < 0) {
        index += table->hashNumber;
    }
    return index;
}


// find pair

// finds the key value pair that belongs to a specific key.
// first we calculate the cell index and get the linked list of that cell.
// if the cell is empty we already know that the key does not exist.

// otherwise we search only inside the linked list of this cell.
// this is the main advantage of using a hash table instead of searching
// through one large linked list that holds all the elements.

// returns the original pair or null if the key was not found.

// this helper also expects valid arguments from the public functions.
// with a good distribution and a bounded average number of pairs per cell,
// we expect to search only a short list.
// if all keys fall into one cell, a search can visit all the pairs.
// the total cost also includes the work of hashing and comparing the keys.

static KeyValuePair findPair(hashTable table, Element key) {
    LinkedList cell = table->cells[findCellIndex(table, key)];
    if (!cell) {
        return NULL;
    }
    return (KeyValuePair)searchByKeyInList(cell, key);
}



// public functions of the hash table


// create hash table

// creates a new empty generic hash table with the number of cells
// and the functions that we received from the user.

// we first check that all the required functions exist and that the
// number of cells is greater than zero.
// without these things the table cannot work correctly.

// we allocate memory for the table itself and for its array of cells.
// every cell starts with null and we only create its linked list when needed.
// this allows us to avoid allocating memory for lists that we may never use.

// the functions that we received are saved inside the table so we can
// use them later when creating new key value pairs.

// returns the new table or null if the parameters are not valid
// or if one of the memory allocations fails.

hashTable createHashTable(CopyFunction copyKey, FreeFunction freeKey, PrintFunction printKey,
                          CopyFunction copyValue, FreeFunction freeValue, PrintFunction printValue,
                          EqualFunction equalKey, TransformIntoNumberFunction transformIntoNumber, int hashNumber) {
    hashTable newTable;
    int i;
    if (!copyKey || !freeKey || !printKey || !copyValue || !freeValue || !printValue || !equalKey ||
        !transformIntoNumber || hashNumber <= 0) {
        return NULL;
    }

    newTable = (hashTable)malloc(sizeof(struct hashTable_s));
    if (!newTable) {
        return NULL;
    }

    // we initialize the pointer before allocating the array.
    // this allows the destroy function to handle a table that was not fully created.
    newTable->cells = NULL;
    newTable->hashNumber = hashNumber;
    newTable->cells = (LinkedList*)malloc(hashNumber * sizeof(LinkedList));
    if (!newTable->cells) {
        destroyHashTable(newTable);
        return NULL;
    }

    for (i = 0; i < hashNumber; i++) {
        newTable->cells[i] = NULL;
    }

    newTable->copyKey = copyKey;
    newTable->freeKey = freeKey;
    newTable->printKey = printKey;
    newTable->copyValue = copyValue;
    newTable->freeValue = freeValue;
    newTable->printValue = printValue;
    newTable->equalKey = equalKey;
    newTable->transformIntoNumber = transformIntoNumber;
    return newTable;
}


// destroy hash table

// releases all the memory that belongs to the hash table.
// we first go over all the cells and destroy their linked lists.

// every linked list is responsible for destroying its nodes and pairs.
// every pair is responsible for releasing its key and value according
// to the free functions that it received.

// after destroying the lists we release the array and the table itself.
// this way every module releases the memory that it is responsible for.

// this function can also handle a table that was only partially created.
// returns failure if the table is null and success otherwise.

// an unused cell can be null, and the list destroy function handles this safely.
// we do not need to check every cell separately before asking the list to clean it.

status destroyHashTable(hashTable table) {
    int i;
    if (!table) {
        return failure;
    }

    if (table->cells) {
        for (i = 0; i < table->hashNumber; i++) {
            destroyList(table->cells[i]);
        }
    }

    free(table->cells);
    free(table);
    return success;
}


// add to hash table

// adds a new connection between a key and a value inside the hash table.
// every key must be unique so we first check if it already exists.
// if the key exists we return failure without adding anything.

// we create a new key value pair using the functions saved inside the table.
// the pair module is responsible for preparing the key and value that it will keep.

// after creating the pair we calculate the cell index of the key.
// if the cell does not have a linked list yet we create one and give it
// the private helper functions that know how to work with pairs.

// we then add the pair to the end of the linked list.
// after a successful append the linked list becomes responsible for the pair.

// if one of these operations fails before the list takes the pair,
// we destroy the pair that we created to prevent a memory leak.
// the memory problem is then passed back to the module that called us.

// returns success if the pair was added, failure for invalid parameters
// or an existing key, and memoryproblem if the required allocation fails.

// the free functions may run on a saved key or value if a later step fails.
// for this reason the caller needs to choose compatible copy and free functions.
// in the daycare the key is copied and the value is either copied or borrowed.
// a failed append can leave an empty cell list allocated, but no new pair is stored.

status addToHashTable(hashTable table, Element key, Element value) {
    KeyValuePair newPair;
    int index;
    status result;
    if (!table || !key || !value) {
        return failure;
    }

    if (findPair(table, key)) {
        return failure;
    }

    newPair = createKeyValuePair(table->copyKey, table->freeKey, table->printKey,
                                 table->copyValue, table->freeValue, table->printValue,
                                 table->equalKey, key, value);
    if (!newPair) {
        return memoryProblem;
    }

    index = findCellIndex(table, key);

    // we create the linked list only when the cell needs its first pair.
    if (!table->cells[index]) {
        table->cells[index] = createLinkedList(keepSamePair, freePair, printPair, isSamePair, pairHasKey);
        if (!table->cells[index]) {
            destroyKeyValuePair(newPair);
            return memoryProblem;
        }
    }

    result = appendNode(table->cells[index], newPair);
    if (result != success) {
        destroyKeyValuePair(newPair);
        return memoryProblem;
    }

    return success;
}


// lookup in hash table

// receives a key and returns the value that belongs to it.
// we use the private search function to find the correct pair.
// after finding the pair we get its value through the interface of the pair module.

// the returned value is the actual value that the table holds and not a new copy.
// in our daycare this allows us to find and work with the original jerry
// without creating another object or allocating additional memory.

// returns null if the table or key is null or if the key does not exist.

Element lookupInHashTable(hashTable table, Element key) {
    KeyValuePair pair;
    if (!table || !key) {
        return NULL;
    }

    pair = findPair(table, key);
    if (!pair) {
        return NULL;
    }

    return getValue(pair);
}


// remove from hash table

// removes a key and its value from the hash table.
// we first find the pair that belongs to the given key.
// if the pair does not exist there is nothing to remove.

// after finding the pair we calculate its cell index and ask the linked list
// to remove this specific pair.
// the linked list calls its free function which destroys the pair.

// the way the key and value are released depends on the free functions
// that were originally given to the table.

// for example when we remove a jerry from the id table in our daycare,
// the table releases its own key but does not destroy the actual jerry.
// the main linked list is responsible for destroying the jerry.

// returns failure if the parameters are not valid or the key does not exist.
// otherwise returns the result of removing the pair from the linked list.

status removeFromHashTable(hashTable table, Element key) {
    KeyValuePair pair;
    if (!table || !key) {
        return failure;
    }

    pair = findPair(table, key);
    if (!pair) {
        return failure;
    }

    return deleteNode(table->cells[findCellIndex(table, key)], pair);
}


// display hash elements

// prints all the keys and values that are currently inside the hash table.
// we go over the array from the first cell to the last cell.
// for every cell that contains a linked list we call its display function.

// the linked list is responsible for going over its pairs.
// the print functions of the pairs are responsible for printing their information.
// this way we reuse the printing functions of the other modules.

// the printing order depends on the cell index of every key.
// it is not necessarily the original order in which the pairs were added.

// if printing one of the lists fails we still try to print the other lists.
// returns failure if the table is null or if one of the printing operations fails.

status displayHashElements(hashTable table) {
    int i;
    status result = success;
    if (!table) {
        return failure;
    }

    for (i = 0; i < table->hashNumber; i++) {
        if (table->cells[i] && displayList(table->cells[i]) != success) {
            result = failure;
        }
    }

    return result;
}
