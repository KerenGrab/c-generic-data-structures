// this file contains the main program of our daycare system.
// it reads the configuration file, creates the objects and handles the menu.
// it is also responsible for connecting the different modules in our project.

// the jerry module knows how to create and change the actual objects.
// the generic data structures know how to store and find elements.
// the main program decides which structures to use and gives them the functions
// they need to work with jerries and strings.

// we keep every jerry in one place in memory and use his address in different structures.
// the main linked list owns the jerries and keeps them in the order they arrived.
// the hash table helps us find a jerry by his id.
// the multi value hash table connects every characteristic to the jerries that have it.
// this lets us search and print only the relevant jerries when we need them.

// all changes that affect more than one structure are managed here.
// this is important because the structures must agree on which jerries are in the daycare.
// the main program also handles memory problems and releases the system before closing.

// daycare consistency rules

// every admitted jerry appears once in the main list and once in the id table.
// every characteristic of that jerry has a matching reference in the characteristic table.
// each stored characteristic key has at least one jerry in its list.
// all these references point to the original jerry, not another copy.

// these rules describe the system between successful operations.
// the main program is responsible for keeping them when it changes objects or indexes.
// a memory problem during an update can leave some steps completed and others unfinished.
// in that case we stop the menu and clean up the whole system instead of continuing.
// removal helpers also check their results before destroying a jerry.

#include <ctype.h>
#include "Defs.h"
#include "Jerry.h"
#include "LinkedList.h"
#include "HashTable.h"
#include "MultiValueHashTable.h"

// input sizes

// we use a fixed buffer for each word that the user enters in the menu.
// the extra cell is for the zero character at the end of the string.
// text that needs to stay in the system gets its own copy in the heap.

#define MAX_INPUT_LENGTH 300
#define INPUT_BUFFER_SIZE (MAX_INPUT_LENGTH + 1)

// the configuration file uses a dynamic line buffer instead.
// this is its initial size and we increase it when a line does not fit.

#define LINE_START_SIZE 128

// hash table sizes

// we expect more different jerry ids than names of physical characteristics.
// this is why the id table has more cells than the characteristic table.
// both sizes are prime numbers and differ from the multiplier of our text transform.
// this is a choice intended to keep the average lists short for the expected input.
// the number of cells is fixed, so collisions can still occur and searches can take longer.
// the linked lists inside the hash table handle those collisions.

#define JERRIES_TABLE_SIZE 101
#define CHARACTERISTICS_TABLE_SIZE 53

// activity rules

// these constants describe the limits and changes in happiness for option eight.
// keeping the rules here makes it easier to understand the activity code.

#define BETH_HAPPY_LIMIT 20
#define BETH_HAPPY_CHANGE 15
#define BETH_SAD_CHANGE (-5)
#define GOLF_HAPPY_LIMIT 50
#define GOLF_HAPPY_CHANGE 10
#define GOLF_SAD_CHANGE (-10)
#define TV_CHANGE 20

// daycare structure

// this structure groups all the information that the main program needs.
// it holds the planets and the three data structures that work with the jerries.
// only the linked list owns the jerries, the two tables hold their addresses.

typedef struct Daycare {

    // the array owns the planets and keeps them in the order of the file.
    // the counter records the number of planets that were actually created.
    // the maximum size comes from the command line.
    Planet** planets;
    int numberOfPlanets;
    int maxPlanets;

    // the main list is responsible for destroying the jerries.
    LinkedList jerries;

    // this table connects each unique id to its original jerry.
    // we use it for fast searches and to check for duplicate ids.
    hashTable jerriesById;

    // this table connects each characteristic name to a list of jerries.
    // the order inside each list is the order in which the jerries got the characteristic.
    MultiValueHashTable jerriesByCharacteristic;
} Daycare;

// private function declarations

// all the following helper functions belong to the main program.
// we declare them here so we can use them before their implementations.

// the first group contains the functions that connect the generic modules
// to our actual types of objects.

static Element keepSameJerry(Element jerry);
static status destroyJerryElement(Element jerry);
static status leaveJerryAlive(Element jerry);
static status printJerryElement(Element jerry);
static bool isSameJerry(Element firstJerry, Element secondJerry);
static bool jerryHasID(Element jerry, Element id);
static Element copyText(Element text);
static status freeText(Element text);
static status printKeyText(Element text);
static bool isSameText(Element firstText, Element secondText);
static int textToNumber(Element text);
static bool isCloserValue(double candidate, double best, double target);

// functions for creating the system, reading its initial data and cleaning it.

// these helpers are private and receive a valid daycare address from main or its handlers.
// creation receives an address to initialize, while cleanup also accepts a partially built daycare.
// other helpers expect a successfully initialized daycare and the valid objects required by them.
// we check input and lookup results before passing objects to helpers that use their fields.

static status createDaycare(Daycare* daycare, int numberOfPlanets);
static void destroyDaycare(Daycare* daycare);
static status readConfigurationFile(FILE* file, Daycare* daycare);
static status readFileLine(FILE* file, char** line, int* size);
static status readPlanetLine(char* line, Daycare* daycare);
static status readJerryLine(char* line, Daycare* daycare, Jerry** newJerry);
static status readCharacteristicLine(char* line, Daycare* daycare, Jerry* jerry);

// functions that coordinate changes between the different structures.

static status admitJerry(Daycare* daycare, Jerry* jerry);
static status addCharacteristicToJerry(Daycare* daycare, Jerry* jerry, const char* name, double value);
static status removeJerryFromDaycare(Daycare* daycare, Jerry* jerry);

// functions for reading and preparing text.

static bool readUserInput(char* buffer);
static void removeSurroundingSpaces(char* str);

// functions for finding existing objects.

static Planet* findPlanetByName(const Daycare* daycare, const char* name);
static Jerry* askForJerry(const Daycare* daycare);

// functions for the menu and its different options.

static void displayMenu(void);
static status runMenu(Daycare* daycare);
static status handleTakeJerry(Daycare* daycare);
static status handleAddCharacteristic(Daycare* daycare);
static status handleRemoveCharacteristic(Daycare* daycare);
static status handleReturnJerry(Daycare* daycare);
static status handleSimilarJerry(Daycare* daycare);
static status handleSaddestJerry(Daycare* daycare);
static status handleShowInformation(Daycare* daycare);
static status handleLetTheJerriesPlay(Daycare* daycare);

// main function

// receives the number of planets and the path of the configuration file.
// we open the file, create an empty daycare and fill it before starting the menu.
// the file is closed after reading because the system keeps its own data.

// we handle memory problems in one place instead of closing the program from every module.
// when a memory problem reaches this function we destroy the daycare and return an error.
// we also destroy the daycare when the menu ends normally.
// this makes sure that both ways of closing the program use the same cleanup function.

int main(int argc, char* argv[]) {
    Daycare daycare;
    FILE* configurationFile;
    status result;

    if (argc != 3) {
        printf("Usage: %s <numberOfPlanets> <configurationFile> \n", argv[0]);
        return 1;
    }

    configurationFile = fopen(argv[2], "r");
    if (!configurationFile) {
        printf("Can't open the configuration file %s \n", argv[2]);
        return 1;
    }

    result = createDaycare(&daycare, atoi(argv[1]));
    if (result == success) {
        result = readConfigurationFile(configurationFile, &daycare);
    }
    fclose(configurationFile);
    if (result == success) {
        result = runMenu(&daycare);
    }

    if (result == memoryProblem) {
        printf("A memory problem has been detected in the program \n");
        destroyDaycare(&daycare);
        return 1;
    }

    destroyDaycare(&daycare);
    printf("The daycare is now clean and close ! \n");
    return 0;
}

// functions for the generic data structures

// these functions connect the generic element type to the actual objects in our system.
// the data structures receive them when they are created and call them when needed.

// keep same jerry

// returns the original address of the jerry without allocating a new object.
// this is used by all three structures so changes to a jerry are visible through all of them.

static Element keepSameJerry(Element jerry) {
    return jerry;
}

// destroy jerry element

// converts the generic element into a jerry and calls the destroy function of the jerry module.
// only the main linked list receives this function because it owns the jerries.

static status destroyJerryElement(Element jerry) {
    return destroyJerry((Jerry*)jerry);
}

// leave jerry alive

// this is the free function that we give to both hash tables for their jerry values.
// removing a reference from a table must not destroy the actual jerry.
// returns failure for null and success otherwise without freeing the object.

static status leaveJerryAlive(Element jerry) {
    if (!jerry) {
        return failure;
    }
    return success;
}

// print jerry element

// converts a generic element to the correct type and uses the printing function of the jerry module.
// this lets the generic structures print a jerry without knowing his fields.

static status printJerryElement(Element jerry) {
    return printJerry((const Jerry*)jerry);
}

// compare jerries

// checks if both pointers refer to the same object in memory.
// we can use this comparison because every jerry exists only once in the system.

static bool isSameJerry(Element firstJerry, Element secondJerry) {
    return firstJerry == secondJerry;
}

// search jerry by id

// receives a jerry and an id string as generic elements.
// we compare the stored id with the given string and capital letters matter.
// this lets a list find a jerry using only his id instead of a complete jerry object.
// returns false if either pointer is null or the ids do not match.

static bool jerryHasID(Element jerry, Element id) {
    if (!jerry || !id) {
        return false;
    }
    return strcmp(((Jerry*)jerry)->id, (const char*)id) == 0;
}

// copy text

// creates a separate copy of a key string in the heap with room for the zero character.
// both hash tables use this function so their keys do not depend on menu buffers
// or on strings that belong to a jerry or his characteristics.
// returns null for invalid input or a failed allocation.

static Element copyText(Element text) {
    char* copy;
    if (!text) {
        return NULL;
    }
    copy = (char*)malloc(strlen((const char*)text) + 1);
    if (!copy) {
        return NULL;
    }
    strcpy(copy, (const char*)text);
    return copy;
}

// free text

// releases a key string that was copied for the table.
// this works together with the copy function so the table manages its own key memory.
// returns failure for null and success after freeing the string.

static status freeText(Element text) {
    if (!text) {
        return failure;
    }
    free(text);
    return success;
}

// print key text

// prints the text in the format used for the title of a physical characteristic.
// returns failure if the text is null or printing fails.

static status printKeyText(Element text) {
    if (!text || printf("%s : \n", (const char*)text) < 0) {
        return failure;
    }
    return success;
}

// compare text keys

// checks whether two key strings contain exactly the same text.
// we use this function in both hash tables to decide if two keys are equal.
// returns false if either pointer is null.

static bool isSameText(Element firstText, Element secondText) {
    if (!firstText || !secondText) {
        return false;
    }
    return strcmp((const char*)firstText, (const char*)secondText) == 0;
}

// transform text into a number

// both hash tables receive this function because their keys are strings.
// we multiply the current number by 31 and add the value of the next character.
// this makes the order of the characters affect the result.

// we use an unsigned number while calculating so overflow follows the rules for unsigned values.
// at the end we keep the lower 31 bits to get a nonnegative number on our platform.
// the hash table uses the result to calculate the actual cell index.

static int textToNumber(Element text) {
    const unsigned char* current = (const unsigned char*)text;
    unsigned int number = 0;
    if (!current) {
        return 0;
    }
    while (*current != '\0') {
        number = number * 31 + *current;
        current++;
    }
    return (int)(number & 0x7FFFFFFF);
}

// compare characteristic values

// option five uses this function to decide if a new value is closer to the target.
// when both values are below the target the larger value is closer.
// when both are above the target the smaller value is closer.
// we compare the values directly in these cases to avoid losing precision when subtracting.

// when the values are on different sides we calculate their distances from the target.
// we only return true for a strictly closer candidate, so equal calculated distances
// keep the earlier jerry in the search.

// we expect valid finite numerical values from the input.
// this comparison reduces rounding problems on the same side of the target.
// when the values are on different sides the calculated distances still use double precision.

static bool isCloserValue(double candidate, double best, double target) {
    double candidateDistance;
    double bestDistance;
    if (candidate <= target && best <= target) {
        return candidate > best;
    }
    if (candidate >= target && best >= target) {
        return candidate < best;
    }
    candidateDistance = (candidate > target) ? candidate - target : target - candidate;
    bestDistance = (best > target) ? best - target : target - best;
    return candidateDistance < bestDistance;
}

// building and destroying the daycare

// create daycare

// initializes the fields before allocating any memory so cleanup can handle a partial system.
// we allocate the array of planets and create the three empty generic structures.

// the main list receives the function that destroys a jerry.
// the two tables receive the function that leaves him alive and functions that copy and free keys.
// this separates ownership from searching and allows all three structures to share the same objects.
// returns memoryproblem if a required allocation fails and success otherwise.

static status createDaycare(Daycare* daycare, int numberOfPlanets) {
    daycare->planets = NULL;
    daycare->numberOfPlanets = 0;
    daycare->maxPlanets = numberOfPlanets;
    daycare->jerries = NULL;
    daycare->jerriesById = NULL;
    daycare->jerriesByCharacteristic = NULL;

    if (numberOfPlanets > 0) {
        daycare->planets = (Planet**)malloc(numberOfPlanets * sizeof(Planet*));
        if (!daycare->planets) {
            return memoryProblem;
        }
    }
    daycare->jerries = createLinkedList(keepSameJerry, destroyJerryElement, printJerryElement,
                                        isSameJerry, jerryHasID);
    if (!daycare->jerries) {
        return memoryProblem;
    }
    daycare->jerriesById = createHashTable(copyText, freeText, printKeyText,
                                           keepSameJerry, leaveJerryAlive, printJerryElement,
                                           isSameText, textToNumber, JERRIES_TABLE_SIZE);
    if (!daycare->jerriesById) {
        return memoryProblem;
    }
    daycare->jerriesByCharacteristic = createMultiValueHashTable(copyText, freeText, printKeyText,
                                                                 keepSameJerry, leaveJerryAlive, printJerryElement,
                                                                 isSameText, jerryHasID, textToNumber,
                                                                 CHARACTERISTICS_TABLE_SIZE);
    if (!daycare->jerriesByCharacteristic) {
        return memoryProblem;
    }
    return success;
}

// destroy daycare

// releases the system in the reverse order of its dependencies.
// first we destroy both tables so they no longer contain references to the jerries.
// then we destroy the main list which destroys the actual jerries and their own data.
// finally we destroy the planets because the origins of the jerries refer to them.

// this order prevents us from leaving references to objects that were already freed.
// the function also works after a failed allocation because unused fields were set to null.

static void destroyDaycare(Daycare* daycare) {
    int i;
    destroyMultiValueHashTable(daycare->jerriesByCharacteristic);
    daycare->jerriesByCharacteristic = NULL;
    destroyHashTable(daycare->jerriesById);
    daycare->jerriesById = NULL;
    destroyList(daycare->jerries);
    daycare->jerries = NULL;

    for (i = 0; i < daycare->numberOfPlanets; i++) {
        destroyPlanet(daycare->planets[i]);
    }
    free(daycare->planets);
    daycare->planets = NULL;
    daycare->numberOfPlanets = 0;
}

// reading the configuration file

// read configuration file

// reads the configuration file one line at a time and sends each line to the right helper.
// the file starts with the planets and then moves to the jerries and their characteristics.
// we remember the last jerry so an indented characteristic line can be added to him.
// we check for indentation before removing spaces from the line.

// lines that cannot be used are skipped unless a memory problem occurs.
// the line buffer belongs to this function and is freed before returning.
// returns memoryproblem if reading or creating an object fails because of memory.

static status readConfigurationFile(FILE* file, Daycare* daycare) {
    char* line = NULL;
    int lineSize = 0;
    status lineStatus;
    status result = success;
    bool readingJerries = false;
    bool isCharacteristicLine;
    Jerry* lastJerry = NULL;

    while ((lineStatus = readFileLine(file, &line, &lineSize)) == success) {
        isCharacteristicLine = (line[0] == '\t' || line[0] == ' ');
        removeSurroundingSpaces(line);

        if (line[0] == '\0' || strcmp(line, "Planets") == 0) {
            continue;
        }
        if (strcmp(line, "Jerries") == 0) {
            readingJerries = true;
            continue;
        }

        if (!readingJerries) {
            result = readPlanetLine(line, daycare);
        } else if (isCharacteristicLine) {
            result = readCharacteristicLine(line, daycare, lastJerry);
        } else {
            result = readJerryLine(line, daycare, &lastJerry);
        }
        if (result == memoryProblem) {
            break;
        }
    }

    free(line);
    if (lineStatus == memoryProblem || result == memoryProblem) {
        return memoryProblem;
    }
    return success;
}

// read file line

// reads a complete line using a buffer that can grow when needed.
// we receive the addresses of the buffer pointer and its size so changes remain between calls.
// the first call allocates the buffer and later calls reuse the existing memory.

// if the line does not fit we use realloc with a temporary pointer and continue reading.
// this protects the old buffer if the allocation fails.
// we also handle the last line of a file when it does not end with a new line character.
// returns success for a line, failure when no line remains and memoryproblem if allocation fails.

// this helper expects an open file and valid addresses of the line pointer and size.
// read configuration file initializes the buffer pointer to null and its size to zero.
// after the first call, the saved size must describe the allocated buffer.

static status readFileLine(FILE* file, char** line, int* size) {
    char* temp;
    int length = 0;

    if (*line == NULL) {
        *line = (char*)malloc(LINE_START_SIZE);
        if (!*line) {
            return memoryProblem;
        }
        *size = LINE_START_SIZE;
    }

    while (fgets(*line + length, *size - length, file) != NULL) {
        length += (int)strlen(*line + length);
        if ((length > 0 && (*line)[length - 1] == '\n') || feof(file)) {
            return success;
        }
        temp = (char*)realloc(*line, (size_t)(*size) * 2);
        if (!temp) {
            return memoryProblem;
        }
        *line = temp;
        *size *= 2;
    }

    if (length > 0) {
        return success;
    }
    return failure;
}

// read planet line

// splits the line into a name and three coordinates using the commas in the file.
// we reject missing fields, duplicate planet names and planets beyond the given capacity.
// the jerry module creates the actual planet and copies its name.
// we keep the new planet in the next available cell of the array and update the counter.
// returns failure for a rejected line or memoryproblem if creation fails.

// the line is a writable string from the configuration reader and the daycare is initialized.
// we use strtok to change that temporary buffer, while the planet keeps its own name.
// the numeric fields are expected to contain valid numbers from the input file.

static status readPlanetLine(char* line, Daycare* daycare) {
    char* name = strtok(line, ",");
    char* x = strtok(NULL, ",");
    char* y = strtok(NULL, ",");
    char* z = strtok(NULL, ",");
    Planet* planet;

    if (!name || !x || !y || !z || daycare->numberOfPlanets >= daycare->maxPlanets ||
        findPlanetByName(daycare, name)) {
        return failure;
    }

    planet = createPlanet(name, atof(x), atof(y), atof(z));
    if (!planet) {
        return memoryProblem;
    }
    daycare->planets[daycare->numberOfPlanets] = planet;
    daycare->numberOfPlanets++;
    return success;
}

// read jerry line

// reads the id, dimension, planet name and happiness from one line.
// we look up the existing planet and use the id table to reject duplicate jerries.
// the jerry module creates the object and we use the admission function to store it.

// we return the new jerry through the pointer parameter for the following characteristic lines.
// if the line cannot be used we leave this pointer null so those lines do not change another jerry.
// returns the status of the operation.

// the caller supplies a writable line and the address of its last jerry pointer.
// we expect the numeric happiness field to contain a valid value in the required range.

static status readJerryLine(char* line, Daycare* daycare, Jerry** newJerry) {
    char* id = strtok(line, ",");
    char* dimension = strtok(NULL, ",");
    char* planetName = strtok(NULL, ",");
    char* happiness = strtok(NULL, ",");
    Planet* planet;
    Jerry* jerry;
    status result;

    *newJerry = NULL;
    if (!id || !dimension || !planetName || !happiness) {
        return failure;
    }
    planet = findPlanetByName(daycare, planetName);
    if (!planet || lookupInHashTable(daycare->jerriesById, id)) {
        return failure;
    }

    jerry = createJerry(id, atoi(happiness), planet, dimension);
    if (!jerry) {
        return memoryProblem;
    }
    result = admitJerry(daycare, jerry);
    if (result != success) {
        return result;
    }
    *newJerry = jerry;
    return success;
}

// read characteristic line

// splits the line into the name and value of a physical characteristic.
// if there is no current jerry or a field is missing the line is rejected.
// we call the same helper that is used by the menu so the jerry and the characteristic table
// are updated together instead of repeating the logic here.

static status readCharacteristicLine(char* line, Daycare* daycare, Jerry* jerry) {
    char* name = strtok(line, ":");
    char* value = strtok(NULL, ":");
    if (!jerry || !name || !value) {
        return failure;
    }
    return addCharacteristicToJerry(daycare, jerry, name, atof(value));
}

// changing the daycare structures

// admit jerry

// adds a new jerry to the main list and the id table.
// we add him to the list first so there is one clear owner of the object.
// if the list cannot accept him we destroy him here.

// if adding the id fails the list already owns the jerry.
// we return memoryproblem and the main cleanup function will release him.
// this avoids both losing the object and freeing it twice.

// the caller must provide an initialized daycare and a newly created jerry with an unused id.
// this helper takes responsibility for the jerry even if admission fails.
// after a failed append we destroy him here, and after a successful append the main list owns him.

static status admitJerry(Daycare* daycare, Jerry* jerry) {
    status result = appendNode(daycare->jerries, jerry);
    if (result != success) {
        destroyJerry(jerry);
        return memoryProblem;
    }
    result = addToHashTable(daycare->jerriesById, jerry->id, jerry);
    if (result != success) {
        return memoryProblem;
    }
    return success;
}

// add characteristic to jerry

// creates a characteristic and gives it to the jerry module.
// if the jerry does not accept it we still own it and must destroy it here.
// a successful addition transfers ownership to the jerry.

// we then add the address of this jerry to the list connected to the characteristic name.
// the table keeps its own key and adds the jerry at the end of the relevant list.
// this keeps the order in which the jerries received the characteristic.
// if the table cannot be updated we return memoryproblem and the main program cleans up the system.

// the caller provides a valid daycare, an admitted jerry and a valid name.
// if the index update fails after the jerry accepts the characteristic, we do not undo that step.
// the returned memoryproblem stops the menu or file reading and main releases the entire system.

static status addCharacteristicToJerry(Daycare* daycare, Jerry* jerry, const char* name, double value) {
    PhysicalCharacteristics* characteristic;
    status result;

    characteristic = createPhysicalCharacteristics(name, value);
    if (!characteristic) {
        return memoryProblem;
    }
    result = addPhysicalCharacteristic(jerry, characteristic);
    if (result != success) {
        destroyPhysicalCharacteristics(characteristic);
        return result;
    }
    if (addToMultiValueHashTable(daycare->jerriesByCharacteristic, (Element)name, jerry) != success) {
        return memoryProblem;
    }
    return success;
}

// remove jerry from daycare

// removes the references to a jerry from both tables before destroying him.
// we first go over his characteristics and remove him from each relevant list.
// then we remove his id from the id table.

// we check the result of every removal because the tables must not point to a destroyed jerry.
// if a removal fails we return failure without destroying the jerry, although earlier removals may remain.
// only after the tables no longer reference him do we delete him from the main list.
// that list calls the function that destroys the actual object.

// the caller must pass an existing jerry from the daycare, not a separate copy.
// under the normal consistency rules every required table entry exists.
// a failed removal is not a rollback, so earlier removals may remain if an index is inconsistent.

static status removeJerryFromDaycare(Daycare* daycare, Jerry* jerry) {
    int i;
    for (i = 0; i < jerry->numOfCharacteristics; i++) {
        if (removeFromMultiValueHashTable(daycare->jerriesByCharacteristic,
                                          jerry->characteristics[i]->name, jerry->id) != success) {
            return failure;
        }
    }
    if (removeFromHashTable(daycare->jerriesById, jerry->id) != success) {
        return failure;
    }
    return deleteNode(daycare->jerries, jerry);
}

// reading and preparing user input

// read user input

// reads one word into the buffer with a limit of 300 characters.
// scanf skips spaces and new line characters before the word.
// the buffer is large enough for the word and its zero character.
// returns false and leaves an empty string if no word was read.

// the caller provides a writable buffer with room for at least 301 characters.
// the input is expected to use words of at most 300 characters as required by the format.
// a longer word is not fully consumed by one call.

static bool readUserInput(char* buffer) {
    if (scanf("%300s", buffer) != 1) {
        buffer[0] = '\0';
        return false;
    }
    return true;
}

// remove surrounding spaces

// removes spaces, tabs and line ending characters from both ends of a string.
// we first find the beginning of the actual text and move it to the start of the buffer.
// we use memmove because the source and destination can overlap.
// then we walk back from the end and remove the remaining spaces.

// the caller passes a valid writable string read from the configuration file.

static void removeSurroundingSpaces(char* str) {
    char* start = str;
    int length;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    length = (int)strlen(str);
    while (length > 0 && isspace((unsigned char)str[length - 1])) {
        length--;
        str[length] = '\0';
    }
}

// finding existing objects

// find planet by name

// searches the array of planets for an exact match with the given name.
// returns the original planet so several jerries can share the same object.
// returns null when the planet is not known to the daycare.

// the caller supplies an initialized daycare and a valid name string.
// we use a simple pass over the planets because they are kept in their own array.

static Planet* findPlanetByName(const Daycare* daycare, const char* name) {
    int i;
    for (i = 0; i < daycare->numberOfPlanets; i++) {
        if (strcmp(daycare->planets[i]->name, name) == 0) {
            return daycare->planets[i];
        }
    }
    return NULL;
}

// ask for jerry

// used by menu options two, three and four to read the id of an existing jerry.
// we use the id table instead of going over the main list of jerries.
// returns the original jerry or null if the input ends or the id is not found.
// when the id is not found we also print the message for the user.

static Jerry* askForJerry(const Daycare* daycare) {
    char id[INPUT_BUFFER_SIZE];
    Jerry* jerry;

    printf("What is your Jerry's ID ? \n");
    if (!readUserInput(id)) {
        return NULL;
    }
    jerry = (Jerry*)lookupInHashTable(daycare->jerriesById, id);
    if (!jerry) {
        printf("Rick this Jerry is not in the daycare ! \n");
    }
    return jerry;
}

// menu functions

// display menu

// prints the nine options in the required format.
// this function only displays the options, the menu loop handles the input.

static void displayMenu(void) {
    printf("Welcome Rick, what are your Jerry's needs today ? \n");
    printf("1 : Take this Jerry away from me \n");
    printf("2 : I think I remember something about my Jerry \n");
    printf("3 : Oh wait. That can't be right \n");
    printf("4 : I guess I will take back my Jerry now \n");
    printf("5 : I can't find my Jerry. Just give me a similar one \n");
    printf("6 : I lost a bet. Give me your saddest Jerry \n");
    printf("7 : Show me what you got \n");
    printf("8 : Let the Jerries play \n");
    printf("9 : I had enough. Close this place \n");
}

// run menu

// keeps showing the menu and sends each valid choice to its own handler.
// we check that the choice is one character before using the switch.
// a normal failure leaves the menu running so the user can choose again.
// option nine or the end of input returns success to main.
// a memory problem stops the loop and is passed back to main for cleanup.

static status runMenu(Daycare* daycare) {
    char choice[INPUT_BUFFER_SIZE];
    status result;

    while (true) {
        displayMenu();
        if (!readUserInput(choice)) {
            return success;
        }
        if (strlen(choice) != 1) {
            printf("Rick this option is not known to the daycare ! \n");
            continue;
        }

        result = success;
        switch (choice[0]) {
            case '1':
                result = handleTakeJerry(daycare);
                break;
            case '2':
                result = handleAddCharacteristic(daycare);
                break;
            case '3':
                result = handleRemoveCharacteristic(daycare);
                break;
            case '4':
                result = handleReturnJerry(daycare);
                break;
            case '5':
                result = handleSimilarJerry(daycare);
                break;
            case '6':
                result = handleSaddestJerry(daycare);
                break;
            case '7':
                result = handleShowInformation(daycare);
                break;
            case '8':
                result = handleLetTheJerriesPlay(daycare);
                break;
            case '9':
                return success;
            default:
                printf("Rick this option is not known to the daycare ! \n");
                break;
        }
        if (result == memoryProblem) {
            return memoryProblem;
        }
    }
}

// option one, take a new jerry

// reads the id and checks the id table before asking for the rest of the information.
// we also check that the given planet already exists in the system.
// if the id and planet are valid we read the dimension and happiness and create the jerry.
// we use the admission helper to add him to the main list and id table.
// the new jerry starts without physical characteristics and is printed after admission.
// returns failure for invalid input or memoryproblem when creation or admission fails.

static status handleTakeJerry(Daycare* daycare) {
    char id[INPUT_BUFFER_SIZE];
    char planetName[INPUT_BUFFER_SIZE];
    char dimension[INPUT_BUFFER_SIZE];
    char happiness[INPUT_BUFFER_SIZE];
    Planet* planet;
    Jerry* jerry;
    status result;

    printf("What is your Jerry's ID ? \n");
    if (!readUserInput(id)) {
        return failure;
    }
    if (lookupInHashTable(daycare->jerriesById, id)) {
        printf("Rick did you forgot ? you already left him here ! \n");
        return failure;
    }

    printf("What planet is your Jerry from ? \n");
    if (!readUserInput(planetName)) {
        return failure;
    }
    planet = findPlanetByName(daycare, planetName);
    if (!planet) {
        printf("%s is not a known planet ! \n", planetName);
        return failure;
    }

    printf("What is your Jerry's dimension ? \n");
    if (!readUserInput(dimension)) {
        return failure;
    }
    printf("How happy is your Jerry now ? \n");
    if (!readUserInput(happiness)) {
        return failure;
    }

    jerry = createJerry(id, atoi(happiness), planet, dimension);
    if (!jerry) {
        return memoryProblem;
    }
    result = admitJerry(daycare, jerry);
    if (result != success) {
        return result;
    }
    printJerry(jerry);
    return success;
}

// option two, add a physical characteristic

// finds the jerry by his id and reads the name of the new characteristic.
// we check that he does not already have it before asking for its value.
// we use the shared helper to update both the actual jerry and the characteristic table.

// after a successful addition we print the jerries who have this characteristic.
// the multi value table allows us to visit only the relevant list instead of all the jerries.
// the list also keeps the order in which each jerry received the characteristic.

static status handleAddCharacteristic(Daycare* daycare) {
    char characteristicName[INPUT_BUFFER_SIZE];
    char valueText[INPUT_BUFFER_SIZE];
    Jerry* jerry;
    status result;

    jerry = askForJerry(daycare);
    if (!jerry) {
        return failure;
    }

    printf("What physical characteristic can you add to Jerry - %s ? \n", jerry->id);
    if (!readUserInput(characteristicName)) {
        return failure;
    }
    if (isPhysicalCharacteristicExist(jerry, characteristicName)) {
        printf("The information about his %s already available to the daycare ! \n", characteristicName);
        return failure;
    }

    printf("What is the value of his %s ? \n", characteristicName);
    if (!readUserInput(valueText)) {
        return failure;
    }
    result = addCharacteristicToJerry(daycare, jerry, characteristicName, atof(valueText));
    if (result != success) {
        return result;
    }
    displayMultiValueHashElementsByKey(daycare->jerriesByCharacteristic, characteristicName);
    return success;
}

// option three, remove a physical characteristic

// finds the jerry by id and checks if he has the requested characteristic.
// we remove the characteristic from the actual jerry before removing his table reference.
// this order matters because shrinking the array in the jerry module can fail.
// if that happens the table is still unchanged.

// the table has its own copy of the key string so we can still search by name
// after the characteristic object itself has been destroyed.
// we print the updated jerry only after both operations succeed.

// the index removal should succeed when the daycare is consistent.
// if it fails after the characteristic was deleted, this handler returns failure without restoring it.

static status handleRemoveCharacteristic(Daycare* daycare) {
    char characteristicName[INPUT_BUFFER_SIZE];
    Jerry* jerry;
    status result;

    jerry = askForJerry(daycare);
    if (!jerry) {
        return failure;
    }

    printf("What physical characteristic do you want to remove from Jerry - %s ? \n", jerry->id);
    if (!readUserInput(characteristicName)) {
        return failure;
    }
    if (!isPhysicalCharacteristicExist(jerry, characteristicName)) {
        printf("The information about his %s not available to the daycare ! \n", characteristicName);
        return failure;
    }

    result = deletePhysicalCharacteristic(jerry, characteristicName);
    if (result != success) {
        return result;
    }
    result = removeFromMultiValueHashTable(daycare->jerriesByCharacteristic, characteristicName, jerry->id);
    if (result != success) {
        return result;
    }
    printJerry(jerry);
    return success;
}

// option four, return a jerry

// finds the requested jerry using the id table and calls the shared removal function.
// that function removes him from all the structures and destroys him through the main list.
// we print the final message only if the removal was successful.

static status handleReturnJerry(Daycare* daycare) {
    Jerry* jerry;
    status result;

    jerry = askForJerry(daycare);
    if (!jerry) {
        return failure;
    }
    result = removeJerryFromDaycare(daycare, jerry);
    if (result != success) {
        return result;
    }
    printf("Rick thank you for using our daycare service ! Your Jerry awaits ! \n");
    return success;
}

// option five, find a similar jerry

// reads the characteristic name and finds the list of jerries who have it.
// if no list exists there is no need to search the rest of the daycare.
// otherwise we read the remembered value and compare it with the value of each candidate.

// we keep the best jerry and his value as we go over the list.
// we replace the best only when the comparison finds a strictly closer candidate.
// this keeps the earlier jerry in the list when the compared distances are equal.
// sequential access uses the saved position of the linked list to avoid restarting at its head.

// we print the selected jerry before removing him from the daycare.
// after removal we must not use his address or the characteristic list again.
// the list itself may have been destroyed if he was its last jerry.

// the initial lookup has the cost of finding one key in the hash table.
// the cursor makes the pass over the matching jerries linear in their number.
// for each jerry we also search his own characteristic array.
// these costs describe the search for the best jerry, not the later removal from all the indexes.

static status handleSimilarJerry(Daycare* daycare) {
    char characteristicName[INPUT_BUFFER_SIZE];
    char valueText[INPUT_BUFFER_SIZE];
    LinkedList jerriesWithCharacteristic;
    Jerry* currentJerry;
    Jerry* bestJerry = NULL;
    double rememberedValue;
    double currentValue;
    double bestValue = 0;
    int numberOfJerries;
    int i;
    status result;

    printf("What do you remember about your Jerry ? \n");
    if (!readUserInput(characteristicName)) {
        return failure;
    }
    jerriesWithCharacteristic = lookupInMultiValueHashTable(daycare->jerriesByCharacteristic, characteristicName);
    if (!jerriesWithCharacteristic) {
        printf("Rick we can not help you - we do not know any Jerry's %s ! \n", characteristicName);
        return failure;
    }

    printf("What do you remember about the value of his %s ? \n", characteristicName);
    if (!readUserInput(valueText)) {
        return failure;
    }
    rememberedValue = atof(valueText);

    numberOfJerries = getLengthList(jerriesWithCharacteristic);
    for (i = 1; i <= numberOfJerries; i++) {
        currentJerry = (Jerry*)getDataByIndex(jerriesWithCharacteristic, i);
        if (getPhysicalCharacteristicValue(currentJerry, characteristicName, &currentValue) != success) {
            continue;
        }
        if (!bestJerry || isCloserValue(currentValue, bestValue, rememberedValue)) {
            bestJerry = currentJerry;
            bestValue = currentValue;
        }
    }
    if (!bestJerry) {
        return failure;
    }

    printf("Rick this is the most suitable Jerry we found : \n");
    printJerry(bestJerry);
    result = removeJerryFromDaycare(daycare, bestJerry);
    if (result != success) {
        return result;
    }
    printf("Rick thank you for using our daycare service ! Your Jerry awaits ! \n");
    return success;
}

// option six, find the saddest jerry

// uses the main list because we need to check the happiness of all the jerries.
// if the list is empty we report that there are no jerries to return.
// we keep the jerry with the lowest happiness and only replace him with a strictly sadder one.
// this keeps the jerry who arrived first when two jerries have the same happiness.
// we print him before calling the shared removal function.

// the cursor lets us visit the main list in linear time for the selection step.
// removing the chosen jerry afterwards also searches the relevant indexes and main list.

static status handleSaddestJerry(Daycare* daycare) {
    Jerry* currentJerry;
    Jerry* saddestJerry = NULL;
    int numberOfJerries = getLengthList(daycare->jerries);
    int i;
    status result;

    if (numberOfJerries <= 0) {
        printf("Rick we can not help you - we currently have no Jerries in the daycare ! \n");
        return failure;
    }
    for (i = 1; i <= numberOfJerries; i++) {
        currentJerry = (Jerry*)getDataByIndex(daycare->jerries, i);
        if (!saddestJerry || currentJerry->happiness < saddestJerry->happiness) {
            saddestJerry = currentJerry;
        }
    }

    printf("Rick this is the most suitable Jerry we found : \n");
    printJerry(saddestJerry);
    result = removeJerryFromDaycare(daycare, saddestJerry);
    if (result != success) {
        return result;
    }
    printf("Rick thank you for using our daycare service ! Your Jerry awaits ! \n");
    return success;
}

// option seven, show information

// shows a second menu with three types of information.
// we use the main list to print all jerries in arrival order.
// we use the multi value table to print only the jerries with a requested characteristic.
// we use the planet array to print the planets in the order of the configuration file.

// these operations do not change the actual objects or their membership in the structures.
// we return to the main menu after one choice or after an invalid choice.

static status handleShowInformation(Daycare* daycare) {
    char choice[INPUT_BUFFER_SIZE];
    char characteristicName[INPUT_BUFFER_SIZE];
    int i;

    printf("What information do you want to know ? \n");
    printf("1 : All Jerries \n");
    printf("2 : All Jerries by physical characteristics \n");
    printf("3 : All known planets \n");
    if (!readUserInput(choice)) {
        return failure;
    }
    if (strlen(choice) != 1) {
        printf("Rick this option is not known to the daycare ! \n");
        return failure;
    }

    switch (choice[0]) {
        case '1':
            if (getLengthList(daycare->jerries) <= 0) {
                printf("Rick we can not help you - we currently have no Jerries in the daycare ! \n");
                return failure;
            }
            displayList(daycare->jerries);
            return success;
        case '2':
            printf("What physical characteristics ? \n");
            if (!readUserInput(characteristicName)) {
                return failure;
            }
            if (!lookupInMultiValueHashTable(daycare->jerriesByCharacteristic, characteristicName)) {
                printf("Rick we can not help you - we do not know any Jerry's %s ! \n", characteristicName);
                return failure;
            }
            displayMultiValueHashElementsByKey(daycare->jerriesByCharacteristic, characteristicName);
            return success;
        case '3':
            for (i = 0; i < daycare->numberOfPlanets; i++) {
                printPlanet(daycare->planets[i]);
            }
            return success;
        default:
            printf("Rick this option is not known to the daycare ! \n");
            return failure;
    }
}

// option eight, activities for the jerries

// lets the user choose one activity for all the jerries in the daycare.
// we check that the list is not empty and that the selected activity is valid.

// we go over the main list and calculate the change in happiness for every jerry.
// the fake beth and golf activities depend on the current happiness of each jerry.
// the tv activity gives the same increase to everyone.
// we use the jerry module to apply the change so the happiness stays within the valid range.

// we do not need to update either table because the keys and the addresses do not change.
// all the structures refer to the same jerry, so they can see his new happiness.
// we print the main list at the end to show the updated information.

static status handleLetTheJerriesPlay(Daycare* daycare) {
    char choice[INPUT_BUFFER_SIZE];
    Jerry* jerry;
    int numberOfJerries = getLengthList(daycare->jerries);
    int i;

    if (numberOfJerries <= 0) {
        printf("Rick we can not help you - we currently have no Jerries in the daycare ! \n");
        return failure;
    }

    printf("What activity do you want the Jerries to partake in ? \n");
    printf("1 : Interact with fake Beth \n");
    printf("2 : Play golf \n");
    printf("3 : Adjust the picture settings on the TV \n");
    if (!readUserInput(choice)) {
        return failure;
    }
    if (strlen(choice) != 1 || choice[0] < '1' || choice[0] > '3') {
        printf("Rick this option is not known to the daycare ! \n");
        return failure;
    }

    for (i = 1; i <= numberOfJerries; i++) {
        jerry = (Jerry*)getDataByIndex(daycare->jerries, i);
        if (choice[0] == '1') {
            changeHappiness(jerry, jerry->happiness >= BETH_HAPPY_LIMIT ? BETH_HAPPY_CHANGE : BETH_SAD_CHANGE);
        } else if (choice[0] == '2') {
            changeHappiness(jerry, jerry->happiness >= GOLF_HAPPY_LIMIT ? GOLF_HAPPY_CHANGE : GOLF_SAD_CHANGE);
        } else {
            changeHappiness(jerry, TV_CHANGE);
        }
    }

    printf("The activity is now over ! \n");
    displayList(daycare->jerries);
    return success;
}
