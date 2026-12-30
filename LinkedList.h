// this file defines the public interface of our generic linked list.
// the list keeps elements one after the other in the order they were added.
// it does not need to know the actual type of the objects it holds.
// instead it receives functions that know how to work with these objects.

// the user of the list decides what kind of elements it holds and how their
// memory is managed. the list itself takes care of its nodes and their connections.
// this allows us to use the same module for different parts of our project.

// in our daycare the main list holds all the jerries in the order they arrived.
// this list owns the jerries and destroys them when they are removed.
// the hash table uses lists to hold the key value pairs of each cell.
// the multi value hash table uses lists to group jerries by their characteristics.
// these last lists only keep the addresses of the jerries and do not destroy them.

// the internal structure of the list and its nodes are hidden in the source file.
// other modules can only use the public functions declared here.
// this keeps them independent of the way the list is implemented.

#ifndef LINKEDLIST_H
#define LINKEDLIST_H
#include "Defs.h"


// linked list type

// this type is a pointer to the internal structure of the list.
// the user can keep this pointer and pass it to the public functions.
// there is no direct access to the nodes or the internal fields.
// we use the same type no matter what kind of elements the list holds.

typedef struct LinkedList_s* LinkedList;


// create linked list

// creates an empty list and saves the five functions given by the user.
// all five functions must be provided because the list uses them to work
// with generic elements without knowing their actual types.

// the copy function receives an element and returns the element to store.
// it can allocate a new copy or simply return the original address.
// the free function decides how to release the stored element when needed.
// these two functions must work together to avoid memory leaks and double free.

// the print function prints one element in the format needed by the user.
// the equal function compares a stored element with an element to remove.
// the search function compares a stored element with a search key.
// the search key can have a different type from the elements in the list.
// both comparison functions return true for a match and false otherwise.
// the equal function receives the stored element first and the element to remove second.

// for example we can store jerries and search for one using only his id.
// we can also store key value pairs and search for a pair using its key.
// we do not need to change the list to support either of these cases.

// the list starts without any elements and its length is zero.
// returns the new list, or null if a function is missing or allocation fails.

LinkedList createLinkedList(CopyFunction copyElement, FreeFunction freeElement, PrintFunction printElement,
                            EqualFunction equalElement, EqualFunction searchElement);


// destroy list

// releases every node in the list and then releases the list itself.
// each stored element is passed to the free function of the list.
// whether this actually destroys the object depends on the function we gave it.

// in the main list of our daycare this destroys the jerries themselves.
// in the lists of the characteristic table it only releases the list nodes.
// this way we can destroy several structures without freeing a jerry twice.

// after this call the list pointer must no longer be used.
// returns failure if the list is null and success otherwise.

status destroyList(LinkedList list);


// append node

// adds a new element at the end of the list and keeps the original order.
// the list uses its copy function to prepare the element that will be stored.
// the list knows where its last node is, so it does not need to search for it.
// adding the node takes constant time, not including the work of the copy function.

// if the list owns its elements, a successful append may transfer ownership
// of the original object or give the list ownership of a new copy.
// this depends on the copy and free functions given during creation.

// if allocating the node or copying the element fails, no node is added.
// the list does not call its free function on the input element in this case.
// the caller is still responsible for any object it owns.

// returns failure if a pointer is null.
// returns memoryproblem if allocation or copying fails.
// returns success if the element was added.

status appendNode(LinkedList list, Element element);


// delete node

// searches for the first stored element that matches the given element.
// the comparison is done with the equal function of the list.
// if more than one element matches, only the first one is removed.

// the list disconnects the matching node and updates its internal information.
// it then calls its free function on the stored element and releases the node.
// the order of the remaining elements does not change.

// in the main list we use this operation to destroy a jerry after removing
// his references from the two hash tables. in a list that does not own its
// elements, deleting a node does not destroy the object it points to.
// the search can require a full pass over the list.

// returns failure if a pointer is null or no matching element exists.
// returns success if a node was removed.

status deleteNode(LinkedList list, Element element);


// display list

// prints the stored elements from the first node to the last node.
// the list uses the print function provided by the user for every element.
// the list does not decide the format of the information being printed.

// in our daycare this allows us to print jerries in their arrival order,
// or print the jerries of a characteristic in the order they received it.
// if printing one element fails, the list still tries to print the others.

// returns failure if the list is null or any printing operation fails.
// returns success otherwise, including when the list is empty.

status displayList(LinkedList list);


// get data by index

// returns the stored element at the given position in the list.
// the first position is one and the last position is the length of the list.
// unlike an array, a linked list normally has to walk through its nodes.

// to make repeated reading faster, our list remembers the last position it read.
// when we read the elements from first to last, each next call can continue
// from the saved position instead of starting from the beginning.
// a full pass in this order takes linear time rather than quadratic time.
// reading an arbitrary index can still require a walk through the list.
// reading the last element is done directly using the last node of the list.

// this is useful when the daycare searches for the saddest jerry or goes
// over the jerries that share a specific characteristic.
// the user can do this through the public interface without accessing nodes.

// the returned element is the one already stored, not a new copy.
// looking up an element does not give the caller new ownership of it.
// do not free it while the list still uses it.
// its lifetime depends on the free function and the owner of the actual object.
// returns null if the list is null or the index is outside the valid range.

Element getDataByIndex(LinkedList list, int index);


// get length list

// returns the current number of stored elements.
// the list keeps its length updated whenever a node is added or removed.
// we can get this number in constant time without going over the nodes.
// an empty list has length zero.
// returns minus one if the list is null.

int getLengthList(LinkedList list);


// search by key in list

// searches for the first stored element that matches the given search key.
// the search function receives the stored element first and the search key second.
// the two parameters do not have to represent objects of the same type.

// this is different from the equal function used to remove an element.
// for example the hash table can search a list of pairs using only a key,
// while another list can search for a jerry using only his id.
// the list itself does not need to understand either of these types.

// the search starts at the first node and stops at the first match.
// if there is no match it checks all the elements in the list.
// the returned element is the stored object and not a new copy.
// returns null if a pointer is null or nothing matches the search key.

Element searchByKeyInList(LinkedList list, Element partOfElement);


// copy list

// creates a new list with the same five functions as the original list.
// the new list has its own nodes and keeps the elements in the same order.
// each element is prepared using the copy function of the original list.
// this means that copying a list does not always copy the objects themselves.

// the way the elements are copied must agree with the way they are freed.
// if the copy function creates independent objects, each list can own its copies.
// if the copy function returns the same addresses and the free function does not
// destroy the objects, both lists can safely point to those objects while alive.

// we must not copy a nonempty list that owns objects and copies only addresses.
// both lists would then try to destroy the same objects when they are freed.
// the function cannot detect this case because it does not know the objects
// or the ownership rules of the functions it received.
// the caller is responsible for using this operation only with suitable lists.

// in our system the multi value hash table uses this function when storing
// a list as a value inside the regular hash table.
// the multi value table only copies a newly created empty list at this step.
// the lists later hold borrowed jerry addresses, so they never own the jerries.

// if an allocation or copy fails, the new list and the elements it already
// stored are cleaned up using its own free function.
// with suitable copy and free functions the original list stays unchanged.
// returns the new list, or null if the input is null or creation fails.

LinkedList copyList(LinkedList list);


#endif // end of the include guard.
