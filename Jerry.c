// this file contains the implementation of the jerry module.
// this module is responsible for creating, changing, printing and destroying
// jerries, planets, origins and physical characteristics.

// in our daycare every jerry exists only one time in memory.
// the main linked list owns the jerries and the two hash tables keep their addresses.
// when the information of a jerry changes, all these structures can still access
// the same object without needing to create a new copy.

// this module does not manage the generic data structures or the menu.
// it only knows how to work with the objects themselves.
// the main program is responsible for keeping the different data structures updated.
// this separation allows us to reuse the jerry module in different programs.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Jerry.h"


// private helper functions

// these functions are declared as static because they are only needed in this file.
// an origin is a part of a jerry, so its creation and destruction are handled here.
// we declare both functions before their implementations so we can use them
// from other functions in this module.

static Origin* createOrigin(const Planet* planet, const char* dimension);
static status destroyOrigin(Origin* origin);


// copy string

// creates a separate copy of a string in the heap.
// we allocate the exact length of the string plus one byte for the null character.
// this allows every object to keep its own text without depending on the input buffer.

// returns the new string, or null if the source is null or the allocation fails.
// the object that keeps the returned string is responsible for freeing it.

static char* copyString(const char* source) {
    char* copy;
    if (!source) {
        return NULL;
    }
    copy = (char*)malloc(strlen(source) + 1);
    if (!copy) {
        return NULL;
    }
    strcpy(copy, source);
    return copy;
}


// find characteristic index

// searches the array of physical characteristics of a specific jerry.
// we compare the names using strcmp, so capital and small letters are different.
// we use this helper in several functions to avoid writing the same search again.

// returns the index of the characteristic, or minus one if it was not found
// or if one of the received pointers is null.

// a nonnull jerry is expected to have a valid array and matching counter.
// all the array entries must be valid characteristics with valid names.
// these conditions are kept by the create, add and delete functions of this module.

static int findCharacteristicIndex(const Jerry* jerry, const char* characteristicName) {
    int i;
    if (!jerry || !characteristicName) {
        return -1;
    }
    for (i = 0; i < jerry->numOfCharacteristics; i++) {
        if (strcmp(jerry->characteristics[i]->name, characteristicName) == 0) {
            return i;
        }
    }
    return -1;
}


// creating objects

// all the objects in this module are allocated in their own create functions.
// if a creation fails after some memory was allocated, we use the matching
// destroy function to release the parts that were already created.

// create planet

// creates a planet with its name and three coordinates.
// the coordinates are saved directly and the name gets its own copy in the heap.
// our system creates each planet once, so several jerries can share the same planet.

// returns the new planet, or null if the name is null or an allocation fails.

Planet* createPlanet(const char* name, double x, double y, double z) {
    Planet* newPlanet;
    if (!name) {
        return NULL;
    }

    newPlanet = (Planet*)malloc(sizeof(Planet));
    if (!newPlanet) {
        return NULL;
    }

    newPlanet->x = x;
    newPlanet->y = y;
    newPlanet->z = z;
    newPlanet->name = copyString(name);
    if (!newPlanet->name) {
        destroyPlanet(newPlanet);
        return NULL;
    }
    return newPlanet;
}


// create origin

// creates the origin of a jerry using an existing planet and a dimension name.
// we keep the address of the planet instead of creating another planet object.
// the dimension name gets its own copy because it belongs to this origin.

// this function is private because the jerry module creates the origin itself.
// returns the new origin, or null if a parameter is null or an allocation fails.

static Origin* createOrigin(const Planet* planet, const char* dimension) {
    Origin* newOrigin;
    if (!planet || !dimension) {
        return NULL;
    }

    newOrigin = (Origin*)malloc(sizeof(Origin));
    if (!newOrigin) {
        return NULL;
    }

    newOrigin->planet = planet;
    newOrigin->dimension = copyString(dimension);
    if (!newOrigin->dimension) {
        destroyOrigin(newOrigin);
        return NULL;
    }
    return newOrigin;
}


// create physical characteristic

// creates a physical characteristic with its name and numerical value.
// the characteristic owns its own copy of the name in the heap.

// both the configuration file and the menu can provide new characteristics.
// the main program can then give the new object to the jerry that needs it.
// returns null if the name is null or an allocation fails.

PhysicalCharacteristics* createPhysicalCharacteristics(const char* name, double value) {
    PhysicalCharacteristics* newCharacteristic;
    if (!name) {
        return NULL;
    }

    newCharacteristic = (PhysicalCharacteristics*)malloc(sizeof(PhysicalCharacteristics));
    if (!newCharacteristic) {
        return NULL;
    }

    newCharacteristic->value = value;
    newCharacteristic->name = copyString(name);
    if (!newCharacteristic->name) {
        destroyPhysicalCharacteristics(newCharacteristic);
        return NULL;
    }
    return newCharacteristic;
}


// create jerry

// creates a new jerry with an id, a happiness level and an origin.
// the jerry gets his own copy of the id and owns the origin that we create for him.
// the origin only points to an existing planet that belongs to the main program.

// a new jerry starts without physical characteristics.
// we initialize the pointers and the counter so the destroy function can safely
// release the jerry even if part of the creation fails.

// returns the new jerry, or null if a required pointer is null or an allocation fails.

Jerry* createJerry(const char* id, int happiness, const Planet* planet, const char* dimension) {
    Jerry* newJerry;
    if (!id || !planet || !dimension) {
        return NULL;
    }

    newJerry = (Jerry*)malloc(sizeof(Jerry));
    if (!newJerry) {
        return NULL;
    }

    // set safe initial values before creating the id and the origin.
    newJerry->happiness = happiness;
    newJerry->origin = NULL;
    newJerry->characteristics = NULL;
    newJerry->numOfCharacteristics = 0;

    newJerry->id = copyString(id);
    if (!newJerry->id) {
        destroyJerry(newJerry);
        return NULL;
    }

    newJerry->origin = createOrigin(planet, dimension);
    if (!newJerry->origin) {
        destroyJerry(newJerry);
        return NULL;
    }
    return newJerry;
}


// physical characteristics

// check if a physical characteristic exists

// checks if a jerry already has a characteristic with the given name.
// we use our private search function and convert its result to a boolean.
// this helps the main program avoid adding the same characteristic twice.

// returns true if the characteristic exists and false otherwise.
// a null pointer also gives back false.

bool isPhysicalCharacteristicExist(const Jerry* jerry, const char* characteristicName) {
    if (!jerry || !characteristicName) {
        return false;
    }
    if (findCharacteristicIndex(jerry, characteristicName) == -1) {
        return false;
    }
    return true;
}


// add physical characteristic

// adds an existing characteristic object to the end of the array of a jerry.
// we do not allow two characteristics with the same name in the same jerry.
// the array grows by one cell so its size matches the number of characteristics.

// we use a temporary pointer when calling realloc to keep the original array
// safe if the allocation fails. after a successful addition the jerry owns the object.
// if the operation fails, the characteristic still belongs to the caller.

// returns success if the characteristic was added, failure for invalid pointers
// or a duplicate name, and memoryproblem if the array could not grow.

// the characteristic must be a valid object that the caller is allowed to transfer.
// it must not already be owned by another jerry.
// the main program updates its separate index only after this operation succeeds.

status addPhysicalCharacteristic(Jerry* jerry, PhysicalCharacteristics* characteristic) {
    PhysicalCharacteristics** temp;
    int newSize;

    if (!jerry || !characteristic) {
        return failure;
    }

    if (isPhysicalCharacteristicExist(jerry, characteristic->name)) {
        return failure;
    }

    // keep the old array until realloc succeeds.
    newSize = jerry->numOfCharacteristics + 1;
    temp = (PhysicalCharacteristics**)realloc(jerry->characteristics,
                                              newSize * sizeof(PhysicalCharacteristics*));
    if (!temp) {
        return memoryProblem;
    }

    jerry->characteristics = temp;
    jerry->characteristics[newSize - 1] = characteristic;
    jerry->numOfCharacteristics = newSize;
    return success;
}


// delete physical characteristic

// finds a characteristic by its name, removes it from the array and destroys it.
// we keep the order of all the other characteristics and reduce the array size by one.
// if this is the last characteristic, we free the array and set its pointer to null.

// otherwise we save the last pointer before shrinking the array with realloc.
// this allows us to move the remaining pointers only after the allocation succeeds.
// if realloc fails, the original array and its objects stay unchanged.

// returns failure if a parameter is null or the characteristic does not exist.
// returns memoryproblem if shrinking fails, and success after removing the object.

status deletePhysicalCharacteristic(Jerry* jerry, const char* characteristicName) {
    PhysicalCharacteristics** temp;
    PhysicalCharacteristics* toRemove;
    PhysicalCharacteristics* last;
    int indexToRemove;
    int newSize;
    int i;

    if (!jerry || !characteristicName) {
        return failure;
    }

    indexToRemove = findCharacteristicIndex(jerry, characteristicName);
    if (indexToRemove == -1) {
        return failure;
    }

    toRemove = jerry->characteristics[indexToRemove];
    newSize = jerry->numOfCharacteristics - 1;

    if (newSize == 0) {
        free(jerry->characteristics);
        jerry->characteristics = NULL;
    } else {

        // save the last pointer before realloc removes its cell.
        last = jerry->characteristics[newSize];
        temp = (PhysicalCharacteristics**)realloc(jerry->characteristics,
                                                  newSize * sizeof(PhysicalCharacteristics*));
        if (!temp) {
            return memoryProblem;
        }

        // close the gap only if we removed a characteristic before the last one.
        if (indexToRemove < newSize) {
            for (i = indexToRemove; i < newSize - 1; i++) {
                temp[i] = temp[i + 1];
            }
            temp[newSize - 1] = last;
        }
        jerry->characteristics = temp;
    }

    jerry->numOfCharacteristics = newSize;
    destroyPhysicalCharacteristics(toRemove);
    return success;
}


// get physical characteristic value

// finds a characteristic of a jerry and saves its value through the received pointer.
// we use the same private search function that we use for adding and deleting.
// this function is useful in the main program when we search for a jerry with
// a physical characteristic that has a value close to the one requested by rick.

// returns success if the value was found.
// returns failure if a pointer is null or the characteristic does not exist.
// in this case the output value is not changed.

status getPhysicalCharacteristicValue(const Jerry* jerry, const char* characteristicName, double* value) {
    int index;
    if (!jerry || !characteristicName || !value) {
        return failure;
    }
    index = findCharacteristicIndex(jerry, characteristicName);
    if (index == -1) {
        return failure;
    }
    *value = jerry->characteristics[index]->value;
    return success;
}


// happiness

// change happiness

// changes the happiness level of a jerry by the amount that we receive.
// a positive amount increases the happiness and a negative amount decreases it.
// the main program uses this function for the different activities in the daycare.

// we calculate the sum using long long to avoid int overflow before checking the limits.
// the final happiness level is always between zero and one hundred.
// returns failure if the jerry is null and success otherwise.

status changeHappiness(Jerry* jerry, int amount) {
    long long newHappiness;
    if (!jerry) {
        return failure;
    }
    newHappiness = (long long)jerry->happiness + amount;
    if (newHappiness > 100) {
        newHappiness = 100;
    } else if (newHappiness < 0) {
        newHappiness = 0;
    }
    jerry->happiness = (int)newHappiness;
    return success;
}


// printing objects

// print planet

// prints the planet name and its three coordinates using two digits after the decimal point.
// we keep the printing format here so the main program and the jerry printing function
// can both use the same format without repeating the code.
// returns failure if the planet is null or printf fails, and success otherwise.

// a nonnull planet must have a valid name, as established by its create function.

status printPlanet(const Planet* planet) {
    if (!planet) {
        return failure;
    }
    if (printf("Planet : %s (%.2f,%.2f,%.2f) \n", planet->name, planet->x, planet->y, planet->z) < 0) {
        return failure;
    }
    return success;
}


// print jerry

// prints the id, happiness, origin and planet of a jerry.
// we use the planet printing function instead of writing the same format again.
// if the jerry has physical characteristics, we print them in their original order.
// if there are none, we do not print the characteristics title or list.

// our generic data structures can use this function through a print function
// provided by the main program, without knowing the fields of the jerry struct.
// returns failure if the jerry is null or printing fails, and success otherwise.

// we expect a fully created jerry with a valid id, origin and planet.
// the create functions establish these fields before returning an object to the caller.
// this is why we check the outer pointer here and use the initialized fields directly.

status printJerry(const Jerry* jerry) {
    int i;
    if (!jerry) {
        return failure;
    }

    if (printf("Jerry , ID - %s : \n", jerry->id) < 0 ||
        printf("Happiness level : %d \n", jerry->happiness) < 0 ||
        printf("Origin : %s \n", jerry->origin->dimension) < 0 ||
        printPlanet(jerry->origin->planet) == failure) {
        return failure;
    }

    if (jerry->numOfCharacteristics == 0) {
        return success;
    }

    if (printf("Jerry's physical Characteristics available : \n\t") < 0) {
        return failure;
    }
    for (i = 0; i < jerry->numOfCharacteristics; i++) {
        if (printf("%s%s : %.2f", (i == 0) ? "" : " , ",
                   jerry->characteristics[i]->name, jerry->characteristics[i]->value) < 0) {
            return failure;
        }
    }
    if (printf(" \n") < 0) {
        return failure;
    }
    return success;
}


// destroying objects

// destroy planet

// releases the name of the planet and then the planet itself.
// the main program owns the planets, so they must be destroyed only after
// all the jerries that point to them have been destroyed.
// returns failure if the planet is null and success otherwise.

status destroyPlanet(Planet* planet) {
    if (!planet) {
        return failure;
    }
    free(planet->name);
    free(planet);
    return success;
}


// destroy origin

// releases the dimension name and the origin itself.
// we do not free the planet because it is shared by other origins
// and its memory is managed by the main program.
// returns failure if the origin is null and success otherwise.

static status destroyOrigin(Origin* origin) {
    if (!origin) {
        return failure;
    }
    free(origin->dimension);
    free(origin);
    return success;
}


// destroy physical characteristic

// releases the name of the characteristic and the characteristic itself.
// this function is used when a characteristic is removed or when its jerry is destroyed.
// it can also be used to clean up a characteristic that was only partially created.
// returns failure if the characteristic is null and success otherwise.

status destroyPhysicalCharacteristics(PhysicalCharacteristics* characteristic) {
    if (!characteristic) {
        return failure;
    }
    free(characteristic->name);
    free(characteristic);
    return success;
}


// destroy jerry

// releases all the memory owned by a jerry.
// we destroy every physical characteristic and then free the array of pointers.
// we also destroy the origin and free the id before freeing the jerry itself.
// the planet is not destroyed because it does not belong to the jerry.

// in our daycare the main linked list calls this function when it removes a jerry.
// the two hash tables must stop pointing to that jerry before he is destroyed.
// this prevents the tables from keeping addresses of objects that no longer exist.

// returns failure if the jerry is null and success otherwise.

status destroyJerry(Jerry* jerry) {
    int i;
    if (!jerry) {
        return failure;
    }

    for (i = 0; i < jerry->numOfCharacteristics; i++) {
        destroyPhysicalCharacteristics(jerry->characteristics[i]);
    }
    free(jerry->characteristics);
    destroyOrigin(jerry->origin);
    free(jerry->id);
    free(jerry);
    return success;
}
