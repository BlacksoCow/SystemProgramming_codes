#include "list_item.h"
#include <stdlib.h>

/* Create list item */
struct list_item* create_list_item(int data) {
    struct list_item* item = (struct list_item*)malloc(sizeof(struct list_item));
    if (item != NULL) {
        item->data = data;
        item->list_elem.prev = NULL;
        item->list_elem.next = NULL;
    }
    return item;
}

/* list_less_func function */
bool list_item_compare(const struct list_elem* a, const struct list_elem* b, void* aux) {
    struct list_item* aitem = list_entry(a, struct list_item, list_elem);
    struct list_item* bitem = list_entry(b, struct list_item, list_elem);
    return aitem->data < bitem->data;
}

/* hash_less_func function */
bool hash_item_compare(const struct hash_elem* a, const struct hash_elem* b, void* aux) {
    struct list_item* aitem = hash_entry(a, struct list_item, hash_elem);
    struct list_item* bitem = hash_entry(b, struct list_item, hash_elem);
    return aitem->data < bitem->data;
}

/* hash_hash_func function */
unsigned hash_hash_function(const struct hash_elem* e, void* aux) {
    struct list_item* item = hash_entry(e, struct list_item, hash_elem);
    return hash_int(item->data);
}

/* hash_action_func function */
void hash_item_destructor(struct hash_elem* e, void* aux) {
    struct list_item* item = hash_entry(e, struct list_item, hash_elem);
    free(item);
}

/* hash_action_func function */
void hash_item_square(struct hash_elem* e, void* aux) {
    struct list_item* item = hash_entry(e, struct list_item, hash_elem);
    item->data *= item->data;
}

/* hash_action_func function */
void hash_item_triple(struct hash_elem* e, void* aux) {
    struct list_item* item = hash_entry(e, struct list_item, hash_elem);
    item->data *= item->data * item->data;
}