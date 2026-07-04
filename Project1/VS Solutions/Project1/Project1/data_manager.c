#include "data_manager.h"
#include "list_item.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct list_node list_manager[MAX_LIST_SIZE];
struct hash_node hash_manager[MAX_HASH_SIZE];
struct bitmap_node bitmap_manager[MAX_BITMAP_SIZE];

/********************************* Common functions *********************************/

/* Store new list into list_manager */
void store_list_node(struct list* new_list, char* name) {
	for (int i = 0; i < MAX_LIST_SIZE; i++) {
		if (list_manager[i].list == NULL) {
			strcpy(list_manager[i].name, name);
			list_manager[i].list = new_list;
			return;
		}
	}
}

/* Store new hash into hash_manager */
void store_hash_node(struct hash* new_hash, char* name) {
	for (int i = 0; i < MAX_HASH_SIZE; i++) {
		if (hash_manager[i].hash == NULL) {
			strcpy(hash_manager[i].name, name);
			hash_manager[i].hash = new_hash;
			return;
		}
	}
}

/* Store new bitmap into bitmap_manager */
void store_bitmap_node(struct bitmap* new_bitmap, char* name) {
	for (int i = 0; i < MAX_BITMAP_SIZE; i++) {
		if (bitmap_manager[i].bitmap == NULL) {
			strcpy(bitmap_manager[i].name, name);
			bitmap_manager[i].bitmap = new_bitmap;
			return;
		}
	}
}

/* Search list_manager and return index by name */
int find_list_index(char* name) {
	for (int i = 0; i < MAX_LIST_SIZE; i++) {
		if (list_manager[i].list != NULL && strcmp(list_manager[i].name, name) == 0)
			return i;
	}
	return -1;
}

/* Search hash_manager and return index by name */
int find_hash_index(char* name) {
	for (int i = 0; i < MAX_HASH_SIZE; i++) {
		if (hash_manager[i].hash != NULL && strcmp(hash_manager[i].name, name) == 0)
			return i;
	}
	return -1;
}

/* Search bitmap_manager and return index by name */
int find_bitmap_index(char* name) {
	for (int i = 0; i < MAX_BITMAP_SIZE; i++) {
		if (bitmap_manager[i].bitmap != NULL && strcmp(bitmap_manager[i].name, name) == 0)
			return i;
	}
	return -1;
}

/* Search list_manager and return list node by name */
struct list* find_list(char* name) {
	for (int i = 0; i < MAX_LIST_SIZE; i++) {
		if (list_manager[i].list != NULL) {
			if (strcmp(list_manager[i].name, name) == 0)
				return list_manager[i].list;
		}
	}
	return NULL;
}

/* Search hash_manager and return hash node by name */
struct hash* find_hash(char* name) {
	for (int i = 0; i < MAX_HASH_SIZE; i++) {
		if (hash_manager[i].hash != NULL) {
			if (strcmp(hash_manager[i].name, name) == 0)
				return hash_manager[i].hash;
		}
	}
	return NULL;
}

/* Search bitmap_manager and return bitmap node by name */
struct bitmap* find_bitmap(char* name) {
	for (int i = 0; i < MAX_BITMAP_SIZE; i++) {
		if (bitmap_manager[i].bitmap != NULL) {
			if (strcmp(bitmap_manager[i].name, name) == 0)
				return bitmap_manager[i].bitmap;
		}
	}
	return NULL;
}

/* Print out list datas */
void dump_list_data(struct list* list) {
	if (list == NULL) {
		printf("Dumpdata failed: List is NULL\n");
		return;
	}
	for (struct list_elem* e = list_begin(list); e != list_end(list); e = list_next(e)) {
		struct list_item* item = list_entry(e, struct list_item, list_elem);
		printf("%d ", item->data);
	}
	printf("\n");
}

/* Print out hash datas */
void dump_hash_data(struct hash* hash) {
	if (hash == NULL) {
		printf("Dumpdata failed: Hash is NULL\n");
		return;
	}
	struct hash_iterator i;
	hash_first(&i, hash);
	while (hash_next(&i)) {
		struct list_item* item = hash_entry(hash_cur(&i), struct list_item, hash_elem);
		printf("%d ", item->data);
	}
	printf("\n");
}

/* Print out bitmap datas */
void dump_bitmap_data(struct bitmap* bitmap) {
	if (bitmap == NULL) {
		printf("Dumpdata failed: Bitmap is NULL\n");
		return;
	}
	size_t size = bitmap_size(bitmap);
	for (size_t i = 0; i < size; i++)
		printf("%d", bitmap_test(bitmap, i) ? 1 : 0);
	printf("\n");
}

/* Delete list node by index */
void delete_list_node_by_index(int index) {
	if (list_manager[index].list == NULL) return;

	struct list* target_list = list_manager[index].list;
	while (!list_empty(target_list)) {
		struct list_elem* e = list_pop_front(target_list);
		struct list_item* item = list_entry(e, struct list_item, list_elem);
		free(item);
	}
	free(target_list);

	list_manager[index].list = NULL;
	memset(list_manager[index].name, '\0', sizeof(list_manager[index].name));
}

/* Delete hash node by index */
void delete_hash_node_by_index(int index) {
	if (hash_manager[index].hash == NULL) return;

	hash_destroy(hash_manager[index].hash, hash_item_destructor);
	free(hash_manager[index].hash);

	hash_manager[index].hash = NULL;
	memset(hash_manager[index].name, '\0', sizeof(hash_manager[index].name));
}

/* Delete bitmap node by index */
void delete_bitmap_node_by_index(int index) {
	if (bitmap_manager[index].bitmap == NULL) return;

	bitmap_destroy(bitmap_manager[index].bitmap);

	bitmap_manager[index].bitmap = NULL;
	memset(bitmap_manager[index].name, '\0', sizeof(bitmap_manager[index].name));
}

/* Check overlapping names */
bool name_exist(char* name) {
	return (!find_list(name) && !find_hash(name) && !find_bitmap(name));
}

/* Check list array conditions */
bool check_list_array_condition(void) {
	for (int i = 0; i < MAX_LIST_SIZE; i++)
		if (list_manager[i].list == NULL) return true;
	return false;
}

/* Check hash array conditions */
bool check_hash_array_condition(void) {
	for (int i = 0; i < MAX_HASH_SIZE; i++)
		if (hash_manager[i].hash == NULL) return true;
	return false;
}

/* Check bitmap array conditions */
bool check_bitmap_array_condition(void) {
	for (int i = 0; i < MAX_BITMAP_SIZE; i++)
		if (bitmap_manager[i].bitmap == NULL) return true;
	return false;
}

/********************************* List functions *********************************/

/* Retrieve list_elem corresponding to INDEX in LIST */
struct list_elem* list_get_elem(struct list* list, int index) {
	struct list_elem* elem = list_begin(list);
	for (int i = 0; i < index; i++) {
		if (elem == list_end(list)) return NULL;
		elem = list_next(elem);
	}
	return elem;
}