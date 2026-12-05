#ifndef AIV_VECTOR_H
#define AIV_VECTOR_H

#include <stddef.h>

typedef struct aiv_vector {
    void* items;
    size_t count;
    size_t capacity;
    size_t item_size;
} aiv_vector_t;

/// @brief Create a new vector (prefer `aiv_vector_init`)
/// @return aiv_vector_t 
aiv_vector_t aiv_vector_new();

/// @brief Initialize a vector struct
/// @param v the vector struct to initialize
/// @param item_size size of an element collected in the vector
void aiv_vector_init(aiv_vector_t* v, size_t item_size);

/// @brief Pre-allocate memory for at least new_capacity elements (object pooling)
/// @param vec
/// @param new_capacity
void aiv_vector_reserve(aiv_vector_t* vec, size_t new_capacity);

/// @brief Append an item to a vector
/// @param vec 
/// @param item 
void aiv_vector_add(aiv_vector_t* vec, const void* item);


void* aiv_vector_at(const aiv_vector_t* vec, size_t index);

void aiv_vector_remove_swap(aiv_vector_t* vec, size_t index);
void aiv_vector_clear(aiv_vector_t* vec);

/// @brief Destroy the vector and free memory
/// @param vec 
void aiv_vector_destroy(aiv_vector_t* vec);

void aiv_vector_sort_bubble(aiv_vector_t* vec,  int (*comparator)(void*, void*));

#endif // AIV_VECTOR_H