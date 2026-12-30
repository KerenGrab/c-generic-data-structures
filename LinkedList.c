// this file contains the implementation of our generic linked list.
// the list keeps elements in nodes, and every node points to the next node.
// the list does not know the actual type of the elements it holds.
// instead we receive functions that know how to copy, free, print and compare them.

// in our daycare the main list keeps all the jerries in the order they arrived.
// the hash table also uses this module to keep pairs that belong to the same cell.
// the multi value hash table uses it to keep all the jerries of a characteristic.
// each of these lists gets different functions according to its purpose.

// the nodes and the internal fields of the list are hidden from the other modules.
// this lets us change the internal implementation without changing its interface.

// the main list is the owner of the jerries and releases them when they leave.
// the lists inside the characteristic table only keep their addresses.
// the lists inside the regular hash table hold the pairs created by that table.
// the same linked list code works in all these cases because the functions
// given to each list decide what happens to its elements.

// the list takes care of the connections between nodes and their memory.
// it does not decide how the objects themselves are built or destroyed.
// this keeps the jerry module separate from the generic data structures.

#include "LinkedList.h"


// node structure

// every node holds one generic element and the address of the next node.
// only this module creates and destroys the nodes.

// the data pointer is what the copy function returned when the node was created.
// the next pointer is null when the node is the last one in the list.
// every node points forward only, so we cannot move directly to the previous node.

typedef struct Node_s {
    Element data;
    struct Node_s* next;
} Node;

// linked list structure

// we save the first and last nodes so we can add at the end without searching.
// we also save the length so we can get the number of elements in constant time.

// the cursor remembers the last position we reached when reading by index.
// this allows us to go over the list in order in linear time instead of starting
// from the first node every time. a zero cursor index means no position is saved.

// the list saves the functions it received at creation so it can work with any type.

// in an empty list both head and tail are null and the length is zero.
// in a list with one element both pointers point to the same node.
// we need to keep these fields correct whenever we add or remove a node.

// the cursor is only another pointer to a node that already belongs to the list.
// it does not create a new node and does not own any additional memory.
// we must clear it if removing a node could make its saved information invalid.

struct LinkedList_s {
    Node* head;
    Node* tail;
    int length;
    int cursorIndex;
    Node* cursorNode;
    CopyFunction copyElement;
    FreeFunction freeElement;
    PrintFunction printElement;
    EqualFunction equalElement;
    EqualFunction searchElement;
};


// private helper functions

// these functions handle the memory of the nodes and are only used in this file.
// we declare the destroy function here because the create function uses it.

// the node gets its own create and destroy functions so its allocation and
// cleanup stay in one place, just like the other objects in our system.
// other functions use these helpers instead of allocating or freeing nodes directly.

static void destroyNode(LinkedList list, Node* node);


// create node

// creates a node and saves the element returned by the copy function of the list.
// this can be a new object or the original address, depending on the list.
// we initialize the pointers before copying so we can safely destroy a partial node.
// if allocation or copying fails we return null without adding a node to the list.

// first we allocate the node itself and only then prepare its data.
// if the copy function returns null the node does not contain an element yet.
// the destroy function can then release the node without freeing the input element.

// this function does not connect the node to any other node or change the length.
// connecting the node is the job of the append function after creation succeeds.

// this private helper receives a valid list and element from the append function.
// the append function checks both pointers and the list constructor checks its callbacks.

static Node* createNode(LinkedList list, Element element) {
    Node* newNode = (Node*)malloc(sizeof(Node));
    if (!newNode) {
        return NULL;
    }
    newNode->data = NULL;
    newNode->next = NULL;
    newNode->data = list->copyElement(element);
    if (!newNode->data) {
        destroyNode(list, newNode);
        return NULL;
    }
    return newNode;
}

// destroy node

// releases the element using the free function of the list, then frees the node.
// the node must no longer be needed by the list before we destroy it.
// this also works for a partial node that does not have an element yet.

// for a list that owns its elements the free function destroys the actual object.
// for a list that only keeps addresses the free function can leave the object alive.
// the memory of the node itself is released in both cases.
// we do not follow the next pointer here because the next node is a separate object.

// the list must still be valid because we use its free function.
// all callers are inside this module and keep the list alive until node cleanup is finished.

static void destroyNode(LinkedList list, Node* node) {
    if (!node) {
        return;
    }
    if (node->data) {
        list->freeElement(node->data);
    }
    free(node);
}


// create linked list

// creates an empty list and saves all five functions that the user gives us.
// all of them are required because the list cannot work with the elements by itself.
// the equal function is used to compare elements and the search function can
// compare an element with only a part of its information.
// returns the new list or null if the parameters are not valid or allocation fails.

// the copy and free functions must work together so the list knows how to
// release whatever the copy function gave it.
// the print function lets us display a list without knowing its actual data type.

// we allocate only the structure of the list at this point.
// there are no nodes until elements are added, so an empty list needs no node memory.

LinkedList createLinkedList(CopyFunction copyElement, FreeFunction freeElement, PrintFunction printElement,
                            EqualFunction equalElement, EqualFunction searchElement) {
    LinkedList newList;
    if (!copyElement || !freeElement || !printElement || !equalElement || !searchElement) {
        return NULL;
    }

    newList = (LinkedList)malloc(sizeof(struct LinkedList_s));
    if (!newList) {
        return NULL;
    }

    newList->head = NULL;
    newList->tail = NULL;
    newList->length = 0;
    newList->cursorIndex = 0;
    newList->cursorNode = NULL;
    newList->copyElement = copyElement;
    newList->freeElement = freeElement;
    newList->printElement = printElement;
    newList->equalElement = equalElement;
    newList->searchElement = searchElement;
    return newList;
}

// destroy list

// goes over every node and releases it using the private destroy function.
// we save the next address before freeing the current node so we can keep walking.
// the elements are released according to the free function of this specific list.
// for example the main daycare list destroys jerries, but the characteristic lists
// only hold their addresses and do not destroy them.
// returns failure if the list is null and success otherwise.

// the next node is saved before the current node is destroyed because reading
// a field of a node after freeing it would mean reading memory that no longer belongs to us.
// after all the nodes are gone we can release the structure of the list itself.
// the cursor does not need a separate free because it only points to an existing node.

status destroyList(LinkedList list) {
    Node* current;
    Node* next;
    if (!list) {
        return failure;
    }

    current = list->head;
    while (current) {
        next = current->next;
        destroyNode(list, current);
        current = next;
    }
    free(list);
    return success;
}


// append node

// creates a new node and connects it to the end of the list using the tail pointer.
// the connection takes constant time because we already know the last node.
// if the list was empty the new node also becomes the first node.

// we only change the list after the node was created successfully.
// adding at the end does not change the positions of the older nodes,
// so the saved cursor can still be used.
// returns failure for null parameters or memoryproblem if node creation fails.

// the new node already has a null next pointer, so it is ready to become the tail.
// we update the length only after the new node is connected to the list.
// if creation fails the head, tail, length and cursor all stay the same.

// the connection itself takes the same time no matter how many nodes we have.
// the work done by the copy function can still depend on the type of the element.
// adding at the end also keeps the order in which the elements were received.
// this order matters when the daycare chooses between two equally suitable jerries.

status appendNode(LinkedList list, Element element) {
    Node* newNode;
    if (!list || !element) {
        return failure;
    }

    newNode = createNode(list, element);
    if (!newNode) {
        return memoryProblem;
    }

    if (!list->head) {
        list->head = newNode;
    } else {
        list->tail->next = newNode;
    }
    list->tail = newNode;
    list->length++;
    return success;
}

// delete node

// searches for the first element that matches using the equal function.
// we keep the previous node so we can connect it to the node after the removed one.
// if the first or last node is removed we update the head or tail as needed.

// we clear the saved cursor because the removed node may be the saved node,
// or the positions of the nodes after it may have changed.
// only after disconnecting the node do we release it and its element.
// returns failure if a parameter is null or the element is not found.

// because the list only points forward we need to remember the previous node
// while searching, otherwise we would not know which connection to change.
// when the first node is removed there is no previous node, so we change the head.
// when the last node is removed the previous node becomes the new tail.
// if there was only one node both head and tail become null.

// in the daycare the equal function compares addresses when removing a jerry.
// inside the hash table it compares the addresses of pairs.
// the list itself does not need to know which kind of object is being removed.
// if the search fails no node is disconnected and the cursor stays as it was.
// the search may need to visit every node, so deletion takes linear time in the worst case.

status deleteNode(LinkedList list, Element element) {
    Node* current;
    Node* previous = NULL;
    if (!list || !element) {
        return failure;
    }

    current = list->head;
    while (current) {
        if (list->equalElement(current->data, element)) {
            if (!previous) {
                list->head = current->next;
            } else {
                previous->next = current->next;
            }
            if (current == list->tail) {
                list->tail = previous;
            }
            list->length--;
            list->cursorIndex = 0;
            list->cursorNode = NULL;
            destroyNode(list, current);
            return success;
        }
        previous = current;
        current = current->next;
    }
    return failure;
}


// display list

// prints the elements in the order they appear in the list.
// the print function decides how each element should be printed.
// if one print fails we still try to print the rest and return failure at the end.

// the list does not add its own text between the elements.
// the print function of each element is responsible for the output format.
// this allows the same function to print jerries or key value pairs.
// an empty list has nothing to print and returns success.

status displayList(LinkedList list) {
    Node* current;
    status result = success;
    if (!list) {
        return failure;
    }
    for (current = list->head; current; current = current->next) {
        if (list->printElement(current->data) != success) {
            result = failure;
        }
    }
    return result;
}

// get data by index

// returns the element at the given position, starting from one and not zero.
// if we need the last element we can use the tail without walking through the list.
// otherwise we start from the cursor if the requested position is at or after it.
// when we cannot use the cursor we start from the head.

// every successful call saves the position we reached for the next call.
// this is useful when the daycare goes over the jerries by index in order.
// a whole pass takes linear time, but a single random access can still take linear time.
// returns the stored element and not a copy, or null if the index or list is invalid.

// unlike an array a linked list cannot jump directly to any position.
// without the cursor, reading the first node and then the second and so on
// would mean walking through the same nodes again and again.

// for example when we ask for the second node after asking for the first,
// we can start at the first node that we saved and take just one step forward.
// if we ask for an earlier position we start again at the head because the
// nodes do not have pointers to the nodes before them.

// the tail also gives us direct access to the last element at any time.
// after adding at the end the old saved position is still correct.
// after deleting a node we reset the cursor so it cannot point to released memory.
// the daycare uses this function when looking for the saddest jerry,
// finding a similar jerry and changing the happiness of all the jerries.

Element getDataByIndex(LinkedList list, int index) {
    Node* current;
    int currentIndex;
    if (!list || index < 1 || index > list->length) {
        return NULL;
    }

    if (index == list->length) {
        current = list->tail;
        currentIndex = index;
    } else if (list->cursorNode && index >= list->cursorIndex) {
        current = list->cursorNode;
        currentIndex = list->cursorIndex;
    } else {
        current = list->head;
        currentIndex = 1;
    }
    while (currentIndex < index) {
        current = current->next;
        currentIndex++;
    }

    list->cursorNode = current;
    list->cursorIndex = currentIndex;
    return current->data;
}

// get length list

// returns the saved number of elements without going over the list.
// returns minus one if the list is null.

// we increase the counter after a successful append and decrease it after a deletion.
// keeping it inside the structure saves us from counting all the nodes every time.
// an empty list returns zero, which is different from an invalid list.

int getLengthList(LinkedList list) {
    if (!list) {
        return -1;
    }
    return list->length;
}

// search by key in list

// goes over the nodes and returns the first element that matches the given part.
// the search function receives the stored element first and the search key second.
// these two parameters do not have to be of the same type.

// for example the hash table uses this function to find a pair by its key,
// and a list of jerries can use it to find a jerry by his id.
// returns the original stored element or null if no match was found.

// the equal function and the search function have different jobs.
// the equal function is used when deleting an element from the list.
// the search function can match a full object with just one piece of information.
// for example it can compare the id inside a jerry with the text of an id.

// in a hash table we only need to search the list of the correct cell.
// several keys can reach the same cell, so we still need to check the actual key.
// the search stops as soon as the first matching element is found.
// the returned element still belongs to the list according to its ownership rules.

Element searchByKeyInList(LinkedList list, Element partOfElement) {
    Node* current;
    if (!list || !partOfElement) {
        return NULL;
    }
    for (current = list->head; current; current = current->next) {
        if (list->searchElement(current->data, partOfElement)) {
            return current->data;
        }
    }
    return NULL;
}


// copy list

// creates a separate list with the same functions and adds the elements in order.
// each element is copied according to the copy function of the original list.
// the nodes are always new, but the elements may still point to the same objects.

// we use this operation only with functions that allow both lists to be destroyed
// safely, for example when the lists only borrow the addresses of jerries.
// if an append fails we destroy the new list and the elements it already holds.
// returns the new list or null if the list is invalid or the copy fails.

// the new list starts empty and gets its own head, tail, length and cursor.
// we use append to build it instead of repeating the code for creating nodes.
// this also keeps the elements in the same order as the original list.

// the multi value hash table uses this function only when creating a new key.
// the list it copies at that point is empty, so no actual values are copied.
// a list that holds borrowed jerry addresses can also be copied without creating new jerries.
// if a list owns objects and its copy function only returns their original addresses,
// copying it this way would not be safe because both lists could try to destroy them.

// if we cannot finish the new list we clean only the list that we were building.
// the nodes and connections of the original list are never changed by this function.

LinkedList copyList(LinkedList list) {
    LinkedList newList;
    Node* current;
    if (!list) {
        return NULL;
    }

    newList = createLinkedList(list->copyElement, list->freeElement, list->printElement,
                               list->equalElement, list->searchElement);
    if (!newList) {
        return NULL;
    }
    for (current = list->head; current; current = current->next) {
        if (appendNode(newList, current->data) != success) {
            destroyList(newList);
            return NULL;
        }
    }
    return newList;
}
