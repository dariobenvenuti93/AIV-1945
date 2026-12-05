#include "aiv_vector.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

aiv_vector_t aiv_vector_new() {
    aiv_vector_t v;
    v.count = 0;
    v.items = NULL;
    return v;
}

void aiv_vector_init(aiv_vector_t* v, size_t item_size) {
    v->count = 0;
    v->items = NULL;
    v->capacity = 0;
    v->item_size = item_size;
}

void aiv_vector_reserve(aiv_vector_t* vec, size_t new_capacity) {
    if (new_capacity <= vec->capacity || vec->item_size == 0) {
        return;
    }
    void* new_items = realloc(vec->items, new_capacity * vec->item_size);
    if (!new_items) {
        return; /* Se fallisce, vec->items resta integro senza leak */
    }

    vec->items = new_items;
    vec->capacity = new_capacity;
}

void aiv_vector_add(aiv_vector_t* vec, const void* item) {
    if (vec->count == vec->capacity) {
        size_t new_capacity = vec->capacity == 0 ? 8 : vec->capacity * 2;
        void* new_items = realloc(vec->items, new_capacity * vec->item_size);
        if (!new_items) {
            return; /* Se fallisce, vec->items resta intatto */
        }
        vec->items = new_items;
        vec->capacity = new_capacity;
    }
    
    size_t index = vec->count;
    vec->count++;
    //vec->items = realloc(vec->items, vec->count * sizeof(void*));
    //NOTE: We should check for NULL (error on memory allocation)
    //vec->items[index] = item;

    // vec->items = realloc(vec->items, vec->count * vec->item_size);
    
    uint8_t *destin = (uint8_t *)vec->items + index * vec->item_size;
    
    memcpy(destin, item, vec->item_size);
}

void* aiv_vector_at(const aiv_vector_t* vec, size_t index) {
    return (uint8_t *)vec->items + index * vec->item_size;
}

///@brief Invece di spostare tutti gli elementi a sinistra (O(n)), facciamo una sola memcpy (O(1))
void aiv_vector_remove_swap(aiv_vector_t* vec, size_t index) {
    if (index >= vec->count) {
        return; /* Protezione da indici fuori limite */
    }

    size_t last_index = vec->count - 1;

    /* Se non stiamo già rimuovendo l'ultimo elemento, copiamo l'ultimo al posto di index */
    if (index != last_index) {
        /*Castando a uint8_t* (che pesa esattamente 1 byte), moltiplicare index * vec->item_size porta al byte esatto dell'elemento desiderato*/
        uint8_t* dst = (uint8_t*)vec->items + index * vec->item_size;
        uint8_t* src = (uint8_t*)vec->items + last_index * vec->item_size;
        memcpy(dst, src, vec->item_size);
    }

    vec->count--;
}

void aiv_vector_clear(aiv_vector_t* vec) {
    vec->count = 0;
}

void aiv_vector_sort_bubble(aiv_vector_t* vec, int (*comparator)(void*, void*)) {
    void* temp = malloc(vec->item_size);

    for(size_t i = 0; i < vec->count; ++i) {

        for(size_t j = i + 1; j < vec->count; ++j) {
            uint8_t* items = (uint8_t*)vec->items;
            void* item_i = items + vec->item_size * i;
            void* item_j = items + vec->item_size * j;
            
            int comp = comparator(item_i, item_j);
            if (comp > 0) { 
                memcpy(temp, item_i, vec->item_size);
                memcpy(item_i, item_j, vec->item_size);
                memcpy(item_j, temp, vec->item_size);
            }
        }
    }
    free(temp);
}

void aiv_vector_destroy(aiv_vector_t* vec) {
    free(vec->items);
    vec->items = NULL;
    vec->count = 0;
    vec->item_size = 0;
    vec->capacity = 0;
}