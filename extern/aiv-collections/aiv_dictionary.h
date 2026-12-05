#ifndef DICT_H
#define DICT_H

#include <stdint.h>
#include <stddef.h> //per avere size_t disponibile ovunque

typedef struct aiv_dictionary {
    void** hashmap;
    size_t hashmap_size;
} aiv_dictionary_t;

typedef struct aiv_dictionary_node {
    void* key;
    size_t key_size;    
    void* value;
    struct aiv_dictionary_node* next;
} aiv_dictionary_node_t;

void aiv_dictionary_init(aiv_dictionary_t* dict);
void aiv_dictionary_put(aiv_dictionary_t* dict, void* key, size_t key_size, void* data);

#endif // DICT_H