#ifndef __LIST_ITEM_H__
#define __LIST_ITEM_H__

#include "list.h"
#include "hash.h"

/* List item (Also used for hashtable) */
struct list_item {
    struct list_elem list_elem; /* List element. */
    struct hash_elem hash_elem; /* Hash element. */
    int data; /* Actual data. */
};

/* Create list item */
struct list_item* create_list_item(int data);

/* list_less_func */
bool list_item_compare(const struct list_elem* a, const struct list_elem* b, void* aux);

/* hash_less_func */
bool hash_item_compare(const struct hash_elem* a, const struct hash_elem* b, void* aux);

/* hash_hash_func */
unsigned hash_hash_function(const struct hash_elem* e, void* aux);

/* hash_action_func */
void hash_item_destructor(struct hash_elem* e, void* aux);
void hash_item_square(struct hash_elem* e, void* aux);
void hash_item_triple(struct hash_elem* e, void* aux);

#endif