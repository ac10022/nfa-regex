#ifndef LIST_H
#define LIST_H

#include <stdlib.h>
#include <string.h>

#define INITIAL_LIST_CAPACITY 16

/*
 * WHAT IS THIS?
 * This is a small library to create and manage dynamic lists, based on Tsoding's dynamic arrays (https://youtu.be/95M6V3mZgrI).
 * We abstract the actual header metadata by hiding it in contiguous memory right before the actual array.
 */

typedef struct {
    size_t count;
    size_t capacity;
} ListHeader;

// Frees the list
#define list_free(list) \
    do { \
        if (list) { \
            free((ListHeader*)(list) - 1); \
        } \
    } while (0)

// Clears the list (i.e. sets the count to 0) in O(1)
#define list_clear(list) \
    do { \
        if (list) { \
            ((ListHeader*)(list) - 1)->count = 0; \
        } \
    } while (0)

// Returns the number of elements in the list in O(1)
#define list_count(list)        ((list) ? ((ListHeader*)(list) - 1)->count : 0)   

// Returns the current max capacity of the list in O(1)
#define list_capacity(list)     ((list) ? ((ListHeader*)(list) - 1)->capacity : 0)

// Returns the element of the list at the given index in O(1)
#define list_get(list, index)   (list)[(index)]     

// Adds an item to the end of the list in O(1)
#define list_add(list, item) \
    do { \
        ListHeader *header = NULL; \
        if ((list) == NULL) { \
            header = (ListHeader*)malloc(sizeof(ListHeader) + sizeof(*(list)) * INITIAL_LIST_CAPACITY); \
            header->capacity = INITIAL_LIST_CAPACITY; \
            header->count = 0; \
            (list) = (void*)(header + 1); \
        } \
        else { \
            header = (ListHeader*)(list) - 1; \
        } \
        if (header->count >= header->capacity) { \
            size_t new_capacity = header->capacity * 2; \
            size_t new_size = sizeof(ListHeader) + (sizeof(*(list)) * new_capacity); \
            ListHeader* new_header = (ListHeader*)realloc(header, new_size); \
            new_header->capacity = new_capacity; \
            header = new_header; \
            (list) = (void*)(header + 1); \
        } \
        (list)[header->count++] = (item); \
    } while (0)

// Removes and returns the last item in O(1)
#define list_pop(list)     (((list) && ((ListHeader*)(list) - 1)->count > 0) ? (list)[--((ListHeader*)(list) - 1)->count] : (typeof(*(list))){0})

// Returns the last item in O(1)
#define list_peek(list)     (((list) && ((ListHeader*)(list) - 1)->count > 0) ? (list)[((ListHeader*)(list) - 1)->count - 1] : (typeof(*(list))){0})

// Inserts an item at index, shifting others to the right in O(n)
#define list_insert_at(list, index, item) \
    do { \
        ListHeader *header = NULL; \
        if ((list) == NULL) { \
            header = (ListHeader*)malloc(sizeof(ListHeader) + sizeof(*(list)) * INITIAL_LIST_CAPACITY); \
            header->capacity = INITIAL_LIST_CAPACITY; \
            header->count = 0; \
            (list) = (void*)(header + 1); \
        } \
        else { \
            header = (ListHeader*)(list) - 1; \
        } \
        if (header->count >= header->capacity) { \
            size_t new_capacity = header->capacity * 2; \
            size_t new_size = sizeof(ListHeader) + (sizeof(*(list)) * new_capacity); \
            ListHeader* new_header = (ListHeader*)realloc(header, new_size); \
            new_header->capacity = new_capacity; \
            header = new_header; \
            (list) = (void*)(header + 1); \
        } \
        /* shift all elements after the given index to the right and insert */ \
        if ((index) < header->count) { \
            memmove(&(list)[(index) + 1], &(list)[(index)], sizeof(*(list)) * (header->count - (index))); \
        } \
        (list)[(index)] = (item); \
        header->count++; \
    } while (0)

#define list_from_string_literal(list, str) \
    do { \
        if (!(str)) break; \
        size_t len = strlen(str); \
        size_t current_count = list_count(list); \
        /* modify capacity so we can copy in the whole string at once */ \
        while (list_capacity(list) < (current_count + len)) { \
            list_add(list, (str)[0]); \
            ((ListHeader*)(list) - 1)->count--; \
        } \
        memcpy(&(list)[current_count], (str), len); \
        ((ListHeader*)(list) - 1)->count += len; \
    } while (0)

#define list_copy(from, to) \
    do { \
        if (!(from)) { \
            (to) = NULL; \
        } else { \
            list_clear(to); \
            for (size_t i = 0; i < list_count(from); i++) { \
                list_add(to, list_get(from, i)); \
            } \
        } \
    } while (0)

#endif // LIST_H