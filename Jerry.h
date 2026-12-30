// this file defines the structures and functions of the jerry module.
// the module is responsible for creating, changing, printing and destroying
// the jerries, planets, origins and physical characteristics in our system.

// the module does not need to know about the menu or the generic data structures.
// the main program decides where to keep the jerries and how to find them.
// this allows us to change the way the daycare works without changing this module.

#ifndef JERRY_H
#define JERRY_H
#include "Defs.h"


// the public functions expect live objects created by the matching create functions.
// a nonnull object must also have valid internal fields, such as its name or origin.
// the caller must not directly change owned pointers, counters or array entries.
// use the functions below to keep the objects and their memory consistent.
// ids and characteristic names used as table keys must not be changed behind the tables.
// the caller is responsible for keeping the shared planet alive and for using valid input values.

// structures of the module

// planet

// represents a planet with a name and three coordinates.
// every planet is created only one time in our daycare.
// all the jerries that come from the same planet point to the same object.
// the planet owns its name and the daycare is responsible for destroying it.

typedef struct Planet {
    char* name;
    double x;
    double y;
    double z;
} Planet;


// origin

// represents the place and dimension that a jerry comes from.
// every origin keeps its own copy of the dimension name.
// the planet pointer is const because we do not need to change the planet here.
// the origin only keeps its address and is not responsible for freeing it.

typedef struct Origin {
    const struct Planet* planet;
    char* dimension;
} Origin;


// physical characteristic

// represents one physical characteristic of a jerry, such as height or weight.
// every characteristic has its own name in the heap and a numerical value.
// a jerry cannot have two characteristics with the same name.

typedef struct PhysicalCharacteristics {
    char* name;
    double value;
} PhysicalCharacteristics;


// jerry

// represents one jerry in our daycare.
// every jerry has an id, a happiness level and his own origin.
// the daycare checks that the id is unique before admitting him.
// the happiness level is expected to be between zero and one hundred.

// the physical characteristics are kept in a dynamic array of pointers.
// the array has exactly as many cells as the number of characteristics.
// when there are no characteristics the array is null and the counter is zero.

// the jerry owns his id, origin, array and all the characteristics inside it.
// the main linked list owns the jerry while the two hash tables only keep his address.
// this allows all three structures to work with the same jerry and see his changes.

typedef struct Jerry {
    char* id;
    int happiness;
    struct Origin* origin;
    struct PhysicalCharacteristics** characteristics;
    int numOfCharacteristics;
} Jerry;


// creation functions

// the creation functions allocate memory for the new objects in the heap.
// every string that belongs to a new object gets its own copy.
// this allows the caller to reuse the original strings after the call.
// the functions return null if a required pointer is null or an allocation fails.

// creates a planet using its name and three coordinates.
// the main program creates the planets before creating the jerries that use them.
// returns a pointer to the new planet.

Planet* createPlanet(const char* name, double x, double y, double z);


// creates a physical characteristic using its name and value.
// the caller owns the new characteristic until it is successfully added to a jerry.
// do not give the same owned characteristic to more than one jerry.
// returns a pointer to the new characteristic.

PhysicalCharacteristics* createPhysicalCharacteristics(const char* name, double value);


// creates a jerry using his id, happiness level, planet and dimension.
// the caller must provide a happiness level between zero and one hundred.
// the create function saves it as received, it does not limit it to this range.
// the module also creates an origin for the new jerry.
// the planet must already exist and must stay alive while the jerry uses it.
// the new jerry starts with no physical characteristics.
// returns a pointer to the new jerry.

Jerry* createJerry(const char* id, int happiness, const Planet* planet, const char* dimension);


// physical characteristic functions

// these functions work only with the characteristics of one jerry.
// the main program is responsible for keeping the multi value hash table updated
// when a characteristic is added or removed from a jerry.

// checks if the jerry already has a characteristic with the given name.
// the comparison is exact and capital letters matter when comparing the names.
// returns true if the characteristic exists and false if it does not exist
// or if one of the pointers is null.

bool isPhysicalCharacteristicExist(const Jerry* jerry, const char* characteristicName);


// adds a characteristic at the end of the dynamic array of the jerry.
// the array grows by one cell and keeps the original order of the characteristics.
// after a successful add the jerry becomes the owner of the characteristic.
// the characteristic itself is not copied.

// returns failure for null pointers or if the name already exists.
// returns memoryproblem if the array cannot grow, and success otherwise.
// if the operation fails the caller still owns the characteristic and must free it.

status addPhysicalCharacteristic(Jerry* jerry, PhysicalCharacteristics* characteristic);


// removes a characteristic by its name and destroys it.
// the array shrinks by one cell and the remaining characteristics keep their order.
// if the last characteristic is removed the array becomes null.

// returns failure for null pointers or if the characteristic does not exist.
// returns memoryproblem if the array cannot shrink, and success otherwise.
// if the operation fails the jerry and his characteristics stay unchanged.

status deletePhysicalCharacteristic(Jerry* jerry, const char* characteristicName);


// finds a characteristic by its name and saves its numerical value
// in the memory that the value pointer points to.
// the search goes over the characteristics of this jerry only.
// the main program uses this function when looking for a similar jerry.
// returns failure for null pointers or a missing characteristic, and success otherwise.
// the output value is not changed if the search fails.

status getPhysicalCharacteristicValue(const Jerry* jerry, const char* characteristicName, double* value);


// happiness functions

// changes the happiness level of a jerry by the given amount.
// a positive amount increases the level and a negative amount decreases it.
// the result is limited to the range between zero and one hundred.
// the main program uses this function when the jerries take part in activities.
// returns failure if the jerry is null and success otherwise.

status changeHappiness(Jerry* jerry, int amount);


// printing functions

// prints the information of a jerry including his id, happiness, origin,
// planet and physical characteristics if he has any.
// the same function can be used when printing a jerry from any data structure.
// returns failure if the pointer is null or printing fails, and success otherwise.

status printJerry(const Jerry* jerry);


// prints the name and the three coordinates of a planet in one line.
// the coordinates are printed with two digits after the decimal point.
// returns failure if the pointer is null or printing fails, and success otherwise.

status printPlanet(const Planet* planet);


// destroy functions

// every destroy function releases the object and the memory that belongs to it.
// returns failure if the pointer is null and success otherwise.

// destroys the planet and its name.
// the daycare must destroy the jerries before destroying the planets
// because their origins still point to the shared planets while they are alive.

status destroyPlanet(Planet* planet);


// destroys the physical characteristic and its name.
// this function is also used when removing a characteristic from a jerry.

status destroyPhysicalCharacteristics(PhysicalCharacteristics* characteristic);


// destroys a jerry together with his id, origin and all his physical characteristics.
// the array that holds the characteristics is also released.
// the planet is not destroyed because it belongs to the daycare.
// the main program must remove the references from the hash tables before
// destroying the jerry so they do not keep pointers to released memory.

status destroyJerry(Jerry* jerry);

#endif // closes the include guard of the jerry module.
