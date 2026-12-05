#include "aiv_list.h"
#include <stddef.h>
#include <stdlib.h>

void aiv_list_init(aiv_list_t* list) {
    list->head = NULL;
    list->tail = NULL;
}


void aiv_list_add(aiv_list_t* list, void* item) {
    aiv_list_node_t* node = malloc(sizeof(aiv_list_node_t));
    node->data = item;
    node->next = NULL;

    if (aiv_list_is_empty(list)) {
        list->head = node;
        list->tail = node;
    } else {
        list->tail->next = node;
        list->tail = node;
    }
}

bool aiv_list_is_empty(aiv_list_t* list) {
    return list->head == NULL;
}

void aiv_list_destroy(aiv_list_t* list) {
    aiv_list_node_t* current = list->head;
    while(current) {
        aiv_list_node_t* next = current->next;
        current->data = NULL;
        current->next = NULL;
        free(current);
        current = next;
    }
    list->head = NULL;
    list->tail = NULL;
}