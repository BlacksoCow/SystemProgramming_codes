#ifndef __DATA_MANAGER_H__
#define __DATA_MANAGER_H__

#include "list.h"
#include "hash.h"
#include "bitmap.h"

#define NAME_LENGTH 21
#define MAX_LIST_SIZE 21
#define MAX_HASH_SIZE 21
#define MAX_BITMAP_SIZE 21

/* Actual nodes for management */
struct list_node {
	char name[NAME_LENGTH];
	struct list* list;
};

struct hash_node {
	char name[NAME_LENGTH];
	struct hash* hash;
};

struct bitmap_node {
	char name[NAME_LENGTH];
	struct bitmap* bitmap;
};

/* Common functions */

/* Manage created structures with array */
extern struct list_node list_manager[];
extern struct hash_node hash_manager[];
extern struct bitmap_node bitmap_manager[];

/* Store node at manager */
void store_list_node(struct list* new_list, char* name);
void store_hash_node(struct hash* new_hash, char* name);
void store_bitmap_node(struct bitmap* new_bitmap, char* name);

/* Search index and node */
int find_list_index(char* name);
int find_hash_index(char* name);
int find_bitmap_index(char* name);
struct list* find_list(char* name);
struct hash* find_hash(char* name);
struct bitmap* find_bitmap(char* name);

/* Print node information */
void dump_list_data(struct list* list);
void dump_hash_data(struct hash* hash);
void dump_bitmap_data(struct bitmap* bitmap);

/* Delete node */
void delete_list_node_by_index(int index);
void delete_hash_node_by_index(int index);
void delete_bitmap_node_by_index(int index);

/* Check manager array condition */
bool name_exist(char* name);
bool check_list_array_condition(void);
bool check_hash_array_condition(void);
bool check_bitmap_array_condition(void);


/* List functions */

/* Retrieve list_elem corresponding to INDEX in LIST */
struct list_elem* list_get_elem(struct list* list, int index);

#endif