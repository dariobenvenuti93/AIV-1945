#include "aiv_dictionary.h"
#include <stdlib.h>
#include <string.h>

// Bernstein classic hash
static size_t djb33x_hash(void *key, size_t keylen) {
    size_t hash = 5381;
    size_t i;

    unsigned char *key_as_num = (unsigned char *)key;

    for (i = 0; i < keylen; i++) {
        hash = ((hash << 5) + hash) ^ key_as_num[i];
    }
    return hash;
}


void aiv_dictionary_init(aiv_dictionary_t* dict) {
    dict->hashmap_size = 10;
    dict->hashmap = calloc(dict->hashmap_size, sizeof(void*));
}

void aiv_dictionary_put(aiv_dictionary_t* dict, void* key, size_t key_size, void* data) {
    size_t hash = djb33x_hash(key, key_size);
    size_t hash_index = hash % dict->hashmap_size;

    // Scenario 1: hash(key) not present
    if (!dict->hashmap[hash_index]) {
        aiv_dictionary_node_t* node = malloc(sizeof(aiv_dictionary_node_t));
        node->value = data;
        //node->key = key;
        node->key = malloc(key_size); // fix per evitare buffer overflow
        memcpy(node->key, key, key_size);
        node->key_size = key_size;
        node->next = NULL;

        dict->hashmap[hash_index] = node;
    } else { // Scenario 2: hash(key) present
        aiv_dictionary_node_t* node = dict->hashmap[hash_index];
        aiv_dictionary_node_t* last = NULL;

        // key already exists (update value)
        while(node) {
            last = node;

            if (node->key_size == key_size && !memcmp(node->key, key, key_size)) {
                node->value = data;
                return;
            }
            node = node->next;
        }

        // key not exists (to be added)
        aiv_dictionary_node_t* new_node = malloc(sizeof(aiv_dictionary_node_t));
        new_node->value = data;
        //node->key = key;
        new_node->key = malloc(key_size);
        memcpy(new_node->key, key, key_size);
        
        new_node->key_size = key_size;
        new_node->next = NULL;

        last->next = new_node;
    }

}