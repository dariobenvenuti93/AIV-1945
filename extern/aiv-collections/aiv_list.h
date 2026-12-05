#ifndef LIST_H
#define LIST_H

#include <stdbool.h>

typedef struct aiv_list_node {
    void* data;
    struct aiv_list_node* next;
} aiv_list_node_t;

typedef struct aiv_list {
    aiv_list_node_t* head;
    aiv_list_node_t* tail;
} aiv_list_t;

/// @brief Initialize a list with a NULL head
/// @param list 
void aiv_list_init(aiv_list_t* list);

/// @brief Add an item to the list
/// @param list 
/// @param item 
void aiv_list_add(aiv_list_t* list, void* item);

/// @brief Check if a list is empty
/// @param list 
bool aiv_list_is_empty(aiv_list_t* list);

void aiv_list_destroy(aiv_list_t* list);

#endif // LIST_H