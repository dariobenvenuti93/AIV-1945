#include "aiv_vector.h"
#include <stdio.h>
#include "aiv_list.h"
#include "aiv_dictionary.h"

int compare_int(void* a, void* b) {
    int v1 = *(int*)a;
    int v2 = *(int*)b;
    if (v1 < v2) return -1;
    else if (v1 == v2) return 0;
    else return 1;
}

void list_example() {
    puts("\n === LIST EXAMPLES === ");

    int n1 = 1;
    int n2 = 2;
    int n3 = 3;

    aiv_list_t list;

    aiv_list_init(&list);
    aiv_list_add(&list, &n1);
    aiv_list_add(&list, &n2);
    aiv_list_add(&list, &n3);

    aiv_list_node_t* current = list.head;
    while(current) {
        printf("%d\n", *(int*)current->data);
        current = current->next;
    }

    aiv_list_destroy(&list);
    puts("Canary list destroy!");
}



void dict_example() {
    puts("\n === DICT EXAMPLES === ");

    int key1 = 1;
    int val1 = 10;

    int key2 = 2;
    int val2 = 20;

    aiv_dictionary_t dict;
    aiv_dictionary_init(&dict);
    aiv_dictionary_put(&dict, &key1, sizeof(key1), &val1);
    aiv_dictionary_put(&dict, &key2, sizeof(key2), &val2);

    key2 = 4;
    aiv_dictionary_get(&key2, sizeof(key2));

    puts("Canary dict destroy!");
}

int main() {

    //aiv_vector_t vec = aiv_vector_new();

    aiv_vector_t vec;
    aiv_vector_init(&vec, sizeof(int));

    int n1 = 1;
    int n2 = 2;
    aiv_vector_add(&vec, &n1);
    aiv_vector_add(&vec, &n2);

    n1 = 10;
    n2 = 20;

    //printf("n1: %d\n", *(int*)vec.items[0]);
    //printf("n2: %d\n", *(int*)vec.items[1]);

    printf("n1: %d\n", *(int*)aiv_vector_at(&vec, 0));
    printf("n2: %d\n", *(int*)aiv_vector_at(&vec, 1));

    printf("cap: %zu\n", vec.capacity);

    int n3 = 3;
    int n4 = 4;
    int n5 = 5;

    aiv_vector_add(&vec, &n5);
    aiv_vector_add(&vec, &n3);
    aiv_vector_add(&vec, &n4);
    
    printf("cap: %zu\n", vec.capacity);

    printf("Original:\n");
    for(int i=0; i < vec.count; ++i) {
        printf("%d\n", *(int*)aiv_vector_at(&vec, i));
    }

    aiv_vector_sort_bubble(&vec, compare_int);

    printf("Sorted:\n");
    for(int i=0; i < vec.count; ++i) {
        printf("%d\n", *(int*)aiv_vector_at(&vec, i));
    }

    aiv_vector_destroy(&vec);


    list_example();

    dict_example();

    return 0;
}