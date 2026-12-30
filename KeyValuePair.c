// this file contains the implementation of our generic key value pair.
// a pair connects one key to one value without knowing their actual types.
// our hash table keeps these pairs inside the linked lists of its cells.

// the pair uses the functions it receives to work with the key and value.
// this allows the same module to work with strings, jerries and linked lists.
// the hash table manages where the pairs are stored, while this module
// manages the information inside each pair.

#include "KeyValuePair.h"

// key value pair structure

// the structure is private to this file and keeps the key and value together.
// we save the free, print and equal functions because we need them later.
// the copy functions are only used during creation so we do not save them.

struct KeyValuePair_s {
    Element key;
    Element value;
    FreeFunction freeKey;
    PrintFunction printKey;
    FreeFunction freeValue;
    PrintFunction printValue;
    EqualFunction equalKey;
};

// create key value pair

// creates a pair and prepares its key and value using the given copy functions.
// these functions can create new objects or return existing addresses.
// if any step fails we use the destroy function to clean the part already built.
// returns the new pair or null if the parameters are invalid or creation fails.

// cleanup releases any already stored object using its free function.
// if a copy returns an original address, its free function must follow the ownership agreement.
// in our hash tables the key is copied and the jerry values are borrowed.

KeyValuePair createKeyValuePair(CopyFunction copyKey, FreeFunction freeKey, PrintFunction printKey,
                               CopyFunction copyValue, FreeFunction freeValue, PrintFunction printValue,
                               EqualFunction equalKey, Element key, Element value) {
    KeyValuePair newPair;
    if (!copyKey || !freeKey || !printKey || !copyValue || !freeValue || !printValue || !equalKey ||
        !key || !value) {
        return NULL;
    }

    newPair = (KeyValuePair)malloc(sizeof(struct KeyValuePair_s));
    if (!newPair) {
        return NULL;
    }
    // we set both pointers to null before copying so partial cleanup is safe.
    newPair->key = NULL;
    newPair->value = NULL;
    newPair->freeKey = freeKey;
    newPair->printKey = printKey;
    newPair->freeValue = freeValue;
    newPair->printValue = printValue;
    newPair->equalKey = equalKey;

    // we copy the key first, then the value.
    // if the second copy fails the destroy function also releases the saved key.
    newPair->key = copyKey(key);
    if (!newPair->key) {
        destroyKeyValuePair(newPair);
        return NULL;
    }
    newPair->value = copyValue(value);
    if (!newPair->value) {
        destroyKeyValuePair(newPair);
        return NULL;
    }
    return newPair;
}

// destroy key value pair

// releases the key and value using the functions saved inside the pair.
// in our id table the key is a copied string and the jerry is only a shared address.
// the free functions decide which objects actually need to be freed.
// null fields are skipped so this also works for a partially created pair.

status destroyKeyValuePair(KeyValuePair pair) {
    if (!pair) {
        return failure;
    }
    if (pair->key) {
        pair->freeKey(pair->key);
    }
    if (pair->value) {
        pair->freeValue(pair->value);
    }
    free(pair);
    return success;
}

// display value

// prints the value using its own print function and returns its status.

status displayValue(KeyValuePair pair) {
    if (!pair) {
        return failure;
    }
    return pair->printValue(pair->value);
}

// display key

// prints the key using its own print function and returns its status.
// keeping the two print operations separate allows the hash table to use both.

status displayKey(KeyValuePair pair) {
    if (!pair) {
        return failure;
    }
    return pair->printKey(pair->key);
}

// get value

// returns the saved value and not a new copy of it.

Element getValue(KeyValuePair pair) {
    if (!pair) {
        return NULL;
    }
    return pair->value;
}

// get key

// returns the saved key without copying it or changing its ownership.
// returns null if the pair is null.

Element getKey(KeyValuePair pair) {
    if (!pair) {
        return NULL;
    }
    return pair->key;
}

// compare keys

// compares the saved key with the key we received using the equal function.
// the hash table uses this when searching for a pair inside a cell.
// returns false if the pair or the given key is null, otherwise returns the comparison result.

bool isEqualKey(KeyValuePair pair, Element key) {
    if (!pair || !key) {
        return false;
    }
    return pair->equalKey(pair->key, key);
}
