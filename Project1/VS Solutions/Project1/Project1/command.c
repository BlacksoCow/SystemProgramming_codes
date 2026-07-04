#include "command.h"
#include "data_manager.h"
#include "list_item.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/********************************* Common functions *********************************/

static void cmd_create(int argc, char** argv) {
	if (argc < 3) {
		printf("Invaild create command\n");
		printf("Usage: create [data structure] [name]\n");
		return;
	}

	char* data_structure = argv[1];
	char* name = argv[2];

	if (strcmp(data_structure, "list") == 0) {
		/* Check command validity */
		if (argc != 3) {
			printf("Invaild create command\n");
			printf("Usage: create list [name]\n");
			return;
		}

		/* Check list array conditions */
		if (!check_list_array_condition()) {
			printf("create failed: List manager array is full\n");
			return;
		}

		/* Check overlapping names */
		if(!name_exist(name)) {
			printf("create failed: Name %s already exists\n", name);
			return;
		}

		/* Create and initialize new list */
		struct list* new_list = (struct list*)malloc(sizeof(struct list));
		if (new_list == NULL) {
			printf("List memory allocation failed\n");
			return;
		}
		list_init(new_list);

		/* Store new hash into list_manager */
		store_list_node(new_list, name);
	}

	else if (strcmp(data_structure, "hashtable") == 0) {
		/* Check command validity */
		if (argc != 3) {
			printf("Invaild create command\n");
			printf("Usage: create hashtable [name]\n");
			return;
		}

		/* Check hash array conditions */
		if (!check_hash_array_condition()) {
			printf("create failed: Hash manager array is full\n");
			return;
		}
			
		/* Check overlapping names */
		if (!name_exist(name)) {
			printf("create failed: Name %s already exists\n", name);
			return;
		}

		/* Create and initialize new hash */
		struct hash* new_hash = (struct hash*)malloc(sizeof(struct hash));
		if (new_hash == NULL) {
			printf("Hash memory allocation failed\n");
			return;
		}
		hash_init(new_hash, hash_hash_function, hash_item_compare, NULL);

		/* Store new hash into hash_manager */
		store_hash_node(new_hash, name);
	}

	else if (strcmp(data_structure, "bitmap") == 0) {
		/* Check command validity */
		if (argc != 4) {
			printf("Invaild create command\n");
			printf("Usage: create bitmap [name] [size]\n");
			return;
		}
		size_t size = (size_t)atoi(argv[3]);

		/* Check bitmap array conditions */
		if (!check_bitmap_array_condition()) {
			printf("create failed: Bitmap manager array is full\n");
			return;
		}

		/* Check overlapping names */
		if (!name_exist(name)) {
			printf("create failed: Name %s already exists\n", name);
			return;
		}

		/* Create and initialize new bitmap */
		struct bitmap* new_bitmap = bitmap_create(size);
		if (new_bitmap == NULL) {
			printf("Memory allocation failed\n");
			return;
		}

		/* Store new bitmap into bitmap_manager */
		store_bitmap_node(new_bitmap, name);
	}

	else {
		printf("Invalid structure\n");
		printf("Vaild structures: list/hashtable/bitmap\n");
	}
}

static void cmd_dumpdata(int argc, char** argv) {
	if (argc != 2) {
		printf("Invaild dumpdata command\n");
		printf("Usage: dumpdata [data structure]\n");
		return;
	}

	char* name = argv[1];

	/* Search for list */
	struct list* target_list = find_list(name);
	if (target_list != NULL) {
		dump_list_data(target_list);
		return;
	}

	/* Search for hash */
	struct hash* target_hash = find_hash(name);
	if (target_hash != NULL) {
		dump_hash_data(target_hash);
		return;
	}

	/* Search for bitmap */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap != NULL) {
		dump_bitmap_data(target_bitmap);
		return;
	}

	/* Data search failed */
	printf("dumpdata failed: Data not found\n");
}

static void cmd_delete(int argc, char** argv) {
	if (argc != 2) {
		printf("Invaild delete command\n");
		printf("Usage: delete [data structure]\n");
		return;
	}

	int index;
	char* name = argv[1];

	/* Delete node based on index and type */
	if ((index = find_list_index(name)) != -1)
		delete_list_node_by_index(index);
	else if ((index = find_hash_index(name)) != -1)
		delete_hash_node_by_index(index);
	else if ((index = find_bitmap_index(name)) != -1)
		delete_bitmap_node_by_index(index);
	else
		printf("delete failed: Current name doesn't exist\n");
}

static void cmd_quit(int argc, char** argv) {
	if (argc != 1) {
		printf("Invaild quit command\n");
		printf("Usage: quit\n");
		return;
	}

	/* Free list_elems and list_items */
	for (int i = 0; i < MAX_LIST_SIZE; i++) {
		if (list_manager[i].list != NULL) {
			struct list* target_list = list_manager[i].list;
			while (!list_empty(target_list)) {
				struct list_elem* e = list_pop_front(target_list);
				struct list_item* item = list_entry(e, struct list_item, list_elem);
				free(item);
			}
			free(target_list);
			list_manager[i].list = NULL;
		}
	}

	/* Free hash_elems and corresponding list_items */
	for (int i = 0; i < MAX_HASH_SIZE; i++) {
		if (hash_manager[i].hash != NULL) {
			hash_destroy(hash_manager[i].hash, hash_item_destructor);
			free(hash_manager[i].hash);
			hash_manager[i].hash = NULL;
		}
	}

	/* Free bitmap elements */
	for (int i = 0; i < MAX_BITMAP_SIZE; i++) {
		if (bitmap_manager[i].bitmap != NULL) {
			struct bitmap* target_bitmap = bitmap_manager[i].bitmap;
			bitmap_destroy(target_bitmap);
			bitmap_manager[i].bitmap = NULL;
		}
	}

	exit(0);
}

/********************************* List functions *********************************/

static void cmd_list_push_front(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid list_push_front command\n");
		printf("Usage: list_push_front [name] [value]\n");
		return;
	}

	char* name = argv[1];
	int value = atoi(argv[2]);

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("push_front failed: List %s not found\n", name);
		return;
	}

	/* Create and insert item */
	struct list_item* new_item = create_list_item(value);
	if (new_item == NULL) {
		printf("Item memory allocation failed\n");
		return;
	}
	list_push_front(target_list, &(new_item->list_elem));
}

static void cmd_list_push_back(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid list_push_back command\n");
		printf("Usage: list_push_back [name] [value]\n");
		return;
	}

	char* name = argv[1];
	int value = atoi(argv[2]);

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("push_back failed: List %s not found\n", name);
		return;
	}

	/* Create and insert item */
	struct list_item* new_item = create_list_item(value);
	if (new_item == NULL) {
		printf("Item memory allocation failed\n");
		return;
	}
	list_push_back(target_list, &(new_item->list_elem));
}

static void cmd_list_front(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_front command\n");
		printf("Usage: list_front [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("front failed: List %s not found\n", name);
		return;
	}

	/* Check list_empty */
	if (list_empty(target_list)) {
		printf("List is empty\n");
		return;
	}

	/* Print out list_front data */
	struct list_elem* front_elem = list_front(target_list);
	struct list_item* front_item = list_entry(front_elem, struct list_item, list_elem);
	printf("%d\n", front_item->data);
}

static void cmd_list_back(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_back command\n");
		printf("Usage: list_back [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("back failed: List %s not found\n", name);
		return;
	}
	
	/* Check list_empty */
	if (list_empty(target_list)) {
		printf("List is empty\n");
		return;
	}

	/* Print out list_back data */
	struct list_elem* back_elem =  list_back(target_list);
	struct list_item* back_item = list_entry(back_elem, struct list_item, list_elem);
	printf("%d\n", back_item->data);
}

static void cmd_list_pop_front(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_pop_front command\n");
		printf("Usage: list_pop_front [name]\n");
		return;
	};

	char* name = argv[1];

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("pop_front failed: List %s not found\n", name);
		return;
	}

	/* Check list_empty */
	if (list_empty(target_list)) {
		printf("List is empty\n");
		return;
	}

	/* Print out front data and free */
	struct list_elem* front_elem = list_pop_front(target_list);
	struct list_item* front_item = list_entry(front_elem, struct list_item, list_elem);
	free(front_item);
}

static void cmd_list_pop_back(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_pop_back command\n");
		printf("Usage: list_pop_back [name]\n");
		return;
	};

	char* name = argv[1];

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("pop_back failed: List %s not found\n", name);
		return;
	}

	/* Check list_empty */
	if (list_empty(target_list)) {
		printf("List is empty\n");
		return;
	}

	/* Print out back data and free*/
	struct list_elem* back_elem = list_pop_back(target_list);
	struct list_item* back_item = list_entry(back_elem, struct list_item, list_elem);
	free(back_item);
}

static void cmd_list_insert(int argc, char** argv) {
	if (argc != 4) {
		printf("Invalid list_insert command\n");
		printf("Usage: list_insert [name] [before_index] [value]\n");
		return;
	}

	char* name = argv[1];
	int before_index = atoi(argv[2]);
	int value = atoi(argv[3]);

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_insert failed: List %s not found\n", name);
		return;
	}

	/* Obtain list_elem based on index */
	struct list_elem* before_elem = list_get_elem(target_list, before_index);
	if (before_elem == NULL) {
		printf("list_insert failed: Index out of bounds\n");
		return;
	}

	/* Create and insert item */
	struct list_item* new_item = create_list_item(value);
	if (new_item == NULL) {
		printf("Item memory allocation failed\n");
		return;
	}
	list_insert(before_elem, &(new_item->list_elem));
}

static void cmd_list_insert_ordered(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid list_insert_ordered command\n");
		printf("Usage: list_insert_ordered [name] [value]\n");
		return;
	}

	char* name = argv[1];
	int value = atoi(argv[2]);

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_insert_ordered failed: List %s not found\n", name);
		return;
	}

	/* Create and insert item based on list_less_func function */
	struct list_item* new_item = create_list_item(value);
	if (new_item == NULL) {
		printf("Item memory allocation failed\n");
		return;
	}
	list_insert_ordered(target_list, &(new_item->list_elem), list_item_compare, NULL);
}

static void cmd_list_remove(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid list_remove command\n");
		printf("Usage: list_remove [name] [index]\n");
		return;
	}

	char* name = argv[1];
	int index = atoi(argv[2]);

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_remove failed: List %s not found\n", name);
		return;
	}

	/* Obtain and remove list_elem based on index */
	struct list_elem* elem = list_get_elem(target_list, index);
	if (elem == NULL || elem == list_end(target_list)) {
		printf("list_remove failed: Index out of bounds\n");
		return;
	}
	list_remove(elem);
	struct list_item* item = list_entry(elem, struct list_item, list_elem);
	free(item);
}

static void cmd_list_empty(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_empty command\n");
		printf("Usage: list_empty [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list and print true if empty, false otherwise */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_empty failed: List %s not found\n", name);
		return;
	}
	printf("%s\n", list_empty(target_list) ? "true" : "false");
}

static void cmd_list_size(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_size command\n");
		printf("Usage: list_size [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list and print out size */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_size failed: List %s not found\n", name);
		return;
	}
	printf("%zu\n", list_size(target_list));
}

static void cmd_list_max(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_max command\n");
		printf("Usage: list_max [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_max failed: List %s not found\n", name);
		return;
	}

	/* Check list_empty() */
	if (list_empty(target_list)) {
		printf("list_max failed: List is empty\n");
		return;
	}

	struct list_elem* max_elem = list_max(target_list, list_item_compare, NULL);
	struct list_item* max_item = list_entry(max_elem, struct list_item, list_elem);
	printf("%d\n", max_item->data);
}

static void cmd_list_min(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_min command\n");
		printf("Usage: list_min [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_min failed: List %s not found\n", name);
		return;
	}

	/* Check list_empty() */
	if (list_empty(target_list)) {
		printf("list_min failed: List is empty\n");
		return;
	}

	struct list_elem* min_elem = list_min(target_list, list_item_compare, NULL);
	struct list_item* min_item = list_entry(min_elem, struct list_item, list_elem);
	printf("%d\n", min_item->data);
}

static void cmd_list_reverse(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_reverse command\n");
		printf("Usage: list_reverse [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list and reverse */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_reverse failed: List %s not found\n", name);
		return;
	}
	list_reverse(target_list);
}

static void cmd_list_shuffle(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_shuffle command\n");
		printf("Usage: list_shuffle [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list and shuffle */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_shuffle failed: List %s not found\n", name);
		return;
	}
	list_shuffle(target_list);
}

static void cmd_list_sort(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid list_sort command\n");
		printf("Usage: list_sort [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target list and sort */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_sort failed: List %s not found\n", name);
		return;
	}
	list_sort(target_list, list_item_compare, NULL);
}

static void cmd_list_splice(int argc, char** argv) {
	if (argc != 6) {
		printf("Invalid list_splice command\n");
		printf("Usage: list_splice [dst_list] [dst_before_idx] [src_list] [src_first_idx] [src_last_idx]\n");
		return;
	}

	char* dst_name = argv[1];
	int dst_before_idx = atoi(argv[2]);
	char* src_name = argv[3];
	int src_first_idx = atoi(argv[4]);
	int src_last_idx = atoi(argv[5]);

	/* Check splice range */
	if (src_first_idx >= src_last_idx) {
		printf("list_splice failed: Source last index must be greater than source first index\n");
		return;
	}

	/* Search destination and source list */
	struct list* dst_list = find_list(dst_name);
	if (dst_list == NULL) {
		printf("list_splice failed: List %s not found\n", dst_name);
		return;
	}
	struct list* src_list = find_list(src_name);
	if (src_list == NULL) {
		printf("list_splice failed: List %s not found\n", src_name);
		return;
	}

	/* Check possible range when dst_list and src_list are same */
	if (dst_list == src_list) {
		if (src_first_idx < dst_before_idx && dst_before_idx < src_last_idx) {
			printf("list_splice failed: Destination index inside splice range\n");
			return;
		}
	}

	/* Obtain destinaion and source list_elems */
	struct list_elem* dst_before_elem = list_get_elem(dst_list, dst_before_idx);
	if (dst_before_elem == NULL) {
		printf("list_splice failed: Destination index out of bounds\n");
		return;
	}
	struct list_elem* src_first_elem = list_get_elem(src_list, src_first_idx);
	if (src_first_elem == NULL || src_first_elem == list_end(src_list)) {
		printf("list_splice failed: Source first index out of bounds\n");
		return;
	}
	struct list_elem* src_last_elem = list_get_elem(src_list, src_last_idx);
	if (src_last_elem == NULL) {
		printf("list_splice failed: Source last index out of bounds\n");
		return;
	}
	list_splice(dst_before_elem, src_first_elem, src_last_elem);
}

static void cmd_list_swap(int argc, char** argv) {
	if (argc != 4) {
		printf("Invalid list_swap command\n");
		printf("Usage: list_swap [name] [index1] [index2]\n");
		return;
	}

	char* name = argv[1];
	int first_idx = atoi(argv[2]);
	int second_idx = atoi(argv[3]);

	/* Search target list */
	struct list* target_list = find_list(name);
	if (target_list == NULL) {
		printf("list_swap failed: List %s not found\n", name);
		return;
	}

	/* Obtain interior list_elem and swap */
	struct list_elem* first_elem = list_get_elem(target_list, first_idx);
	if (first_elem == NULL || first_elem == list_end(target_list)) {
		printf("list_swap failed: First element is not an interior\n");
		return;
	}
	struct list_elem* second_elem = list_get_elem(target_list, second_idx);
	if (second_elem == NULL || second_elem == list_end(target_list)) {
		printf("list_swap failed: Second element is not an interior\n");
		return;
	}
	list_swap(first_elem, second_elem);
}

static void cmd_list_unique(int argc, char** argv) {
	if (argc < 2 || argc > 3) {
		printf("Invalid list_unique command\n");
		printf("Usage: list_unique [target_list_name] [duplicate_list_name]\n");
		return;
	}

	char* target_name = argv[1];
	char* duplicate_name = (argc == 3) ? argv[2] : NULL;

	/* Search target list */
	struct list* target_list = find_list(target_name);
	if (target_list == NULL) {
		printf("list_unique failed: List %s not found\n", target_name);
		return;
	}

	/* Case when duplicate list is NULL */
	if (argc == 2) {
		struct list temp_duplicate_list;
		list_init(&temp_duplicate_list);
		list_unique(target_list, &temp_duplicate_list, list_item_compare, NULL);

		/* Free temp_duplicate_list elements */
		while (!list_empty(&temp_duplicate_list)) {
			struct list_elem* temp_elem = list_pop_front(&temp_duplicate_list);
			struct list_item* temp_item = list_entry(temp_elem, struct list_item, list_elem);
			free(temp_item);
		}
	}

	/* Case when duplicate list is not NULL */
	else if (argc == 3) {
		/* Search duplicate list */
		struct list* duplicate_list = find_list(duplicate_name);
		if (duplicate_list == NULL) {
			printf("list_unique failed: List %s not found\n", duplicate_name);
			return;
		}
		list_unique(target_list, duplicate_list, list_item_compare, NULL);
	}

	/* Otherwise invalid command */
	else
		printf("Invaild command: Too many arguments\n");
}

/********************************* Hashtable functions *********************************/

static void cmd_hash_insert(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid hash_insert command\n");
		printf("Usage: hash_insert [name] [value]\n");
		return;
	}

	char* name = argv[1];
	int value = atoi(argv[2]);

	/* Search target hash */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_insert failed: Hashtable %s not found\n", name);
		return;
	}

	/* Create new list_item and insert or free if overlapping data exist */
	struct list_item* new_item = create_list_item(value);
	if (new_item == NULL) {
		printf("Item memory allocation failed\n");
		return;
	}
	struct hash_elem* old = hash_insert(target_hash, &(new_item->hash_elem));
	if (old != NULL) free(new_item);
}

static void cmd_hash_apply(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid hash_apply command\n");
		printf("Usage: hash_apply [name] [function]\n");
		return;
	}

	char* name = argv[1];
	char* function_name = argv[2];
	
	/* Search target hash */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_apply failed: Hashtable %s not found\n", name);
		return;
	}

	/* Apply input function to hash elements */
	if (strcmp(function_name, "square") == 0)
		hash_apply(target_hash, hash_item_square);
	else if (strcmp(function_name, "triple") == 0)
		hash_apply(target_hash, hash_item_triple);
	else {
		printf("Invalid function %s\n", function_name);
		printf("Valid functions: square/triple\n");
		return;
	}

	/* Force rehash after data modification */
	// hash_force_reorder(target_hash);
}

static void cmd_hash_delete(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid hash_delete command\n");
		printf("Usage: hash_delete [name] [value]\n");
		return;
	}

	char* name = argv[1];
	int value = atoi(argv[2]);

	/* Search target hash */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_delete failed: Hashtable %s not found\n", name);
		return;
	}
	
	/* Create temporary item and delete if exists */
	struct list_item temp_item = { .data = value };
	struct hash_elem* target_elem = hash_delete(target_hash, &(temp_item.hash_elem));
	if (target_elem != NULL) {
		struct list_item* target_item = hash_entry(target_elem, struct list_item, hash_elem);
		free(target_item);
	}
}

static void cmd_hash_empty(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid hash_empty command\n");
		printf("Usage: hash_empty [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target hash and print true if empty, false otherwise */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_empty failed: Hashtable %s not found\n", name);
		return;
	}
	printf("%s\n", hash_empty(target_hash) ? "true" : "false");
}

static void cmd_hash_size(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid hash_size command\n");
		printf("Usage: hash_size [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target hash and print out size */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_size failed: Hashtable %s not found\n", name);
		return;
	}
	printf("%zu\n", hash_size(target_hash));
}

static void cmd_hash_clear(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid hash_clear command\n");
		printf("Usage: hash_clear [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target hash and clear */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_clear failed: Hashtable %s not found\n", name);
		return;
	}
	hash_clear(target_hash, hash_item_destructor);
}

static void cmd_hash_find(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid hash_find command\n");
		printf("Usage: hash_find [name] [value]\n");
		return;
	}

	char* name = argv[1];
	int value = atoi(argv[2]);

	/* Search target hash and print out size */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_find failed: Hashtable %s not found\n", name);
		return;
	}

	struct list_item temp_item = { .data = value };
	struct hash_elem* target_elem = hash_find(target_hash, &(temp_item.hash_elem));
	if (target_elem != NULL) {
		struct list_item* target_item = hash_entry(target_elem, struct list_item, hash_elem);
		printf("%d\n", target_item->data);
	}
}

static void cmd_hash_replace(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid hash_replace command\n");
		printf("Usage: hash_replace [name] [value]\n");
		return;
	}

	char* name = argv[1];
	int value = atoi(argv[2]);

	/* Search target hash */
	struct hash* target_hash = find_hash(name);
	if (target_hash == NULL) {
		printf("hash_replace failed: Hashtable %s not found\n", name);
		return;
	}

	/* Create new list_item and replace the old overlapping dataw */
	struct list_item* new_item = create_list_item(value);
	if (new_item == NULL) {
		printf("Item memory allocation failed\n");
		return;
	}
	struct hash_elem* old = hash_replace(target_hash, &(new_item->hash_elem));
	if (old != NULL) {
		struct list_item* old_item = hash_entry(old, struct list_item, hash_elem);
		free(old_item);
	}
}

/********************************* Bitmap functions *********************************/

static void cmd_bitmap_mark(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid bitmap_mark command\n");
		printf("Usage: bitmap_mark [name] [index]\n");
		return;
	}

	char* name = argv[1];
	size_t bit_idx = (size_t)atoi(argv[2]);

	/* Search target bitmap */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_mark failed: Bitmap %s not found\n", name);
		return;
	}

	/* Check index range and mark */
	if (bit_idx >= bitmap_size(target_bitmap)) {
		printf("Index %zu is out of bounds for bitmap %s\n", bit_idx, name);
		return;
	}
	bitmap_mark(target_bitmap, bit_idx);
}

static void cmd_bitmap_all(int argc, char** argv) {
	if (argc != 4) {
		printf("Invalid bitmap_all command\n");
		printf("Usage: bitmap_all [name] [start_index] [cnt]\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);

	/* Search target bitmap and print out bitmap_all() result */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_all failed: Bitmap %s not found\n", name);
		return;
	}
	printf("%s\n", bitmap_all(target_bitmap, start_idx, cnt) ? "true" : "false");
}

static void cmd_bitmap_any(int argc, char** argv) {
	if (argc != 4) {
		printf("Invalid bitmap_any command\n");
		printf("Usage: bitmap_any [name] [start_index] [cnt]\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);

	/* Search target bitmap and print out bitmap_any() result */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_any failed: Bitmap %s not found\n", name);
		return;
	}
	printf("%s\n", bitmap_any(target_bitmap, start_idx, cnt) ? "true" : "false");
}

static void cmd_bitmap_contains(int argc, char** argv) {
	if (argc != 5) {
		printf("Invalid bitmap_contains command\n");
		printf("Usage: bitmap_contains [name] [start_index] [cnt] [boolean_value]\n");
		return;
	}

	/* Check valid boolean value */
	if (!(strcmp(argv[4], "true") == 0 || strcmp(argv[4], "false") == 0)) {
		printf("bitmap_contains failed: Invalid boolean value\n");
		printf("Boolean value: true/false\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);
	bool value = strcmp(argv[4], "true") == 0 ? true : false;

	/* Search target bitmap and print out bitmap_contains() result */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_contains failed: Bitmap %s not found\n", name);
		return;
	}
	printf("%s\n", bitmap_contains(target_bitmap, start_idx, cnt, value) ? "true" : "false");
}

static void cmd_bitmap_count(int argc, char** argv) {
	if (argc != 5) {
		printf("Invalid bitmap_count command\n");
		printf("Usage: bitmap_count [name] [start_index] [cnt] [boolean_value]\n");
		return;
	}

	/* Check valid boolean value */
	if (!(strcmp(argv[4], "true") == 0 || strcmp(argv[4], "false") == 0)) {
		printf("bitmap_count failed: Invalid boolean value\n");
		printf("Boolean value: true/false\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);
	bool value = strcmp(argv[4], "true") == 0 ? true : false;

	/* Search target bitmap and print out bitmap_count() result */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_count failed: Bitmap %s not found\n", name);
		return;
	}
	size_t value_cnt = bitmap_count(target_bitmap, start_idx, cnt, value);
	printf("%zu\n", value_cnt);
}

static void cmd_bitmap_dump(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid bitmap_dump command\n");
		printf("Usage: bitmap_dump [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target bitmap and dump */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_dump failed: Bitmap %s not found\n", name);
		return;
	}
	bitmap_dump(target_bitmap);
}

static void cmd_bitmap_expand(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid bitmap_expand command\n");
		printf("Usage: bitmap_expand [name] [cnt]\n");
		return;
	}

	char* name = argv[1];
	size_t size = (size_t)atoi(argv[2]);

	/* Search target bitmap */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_expand failed: Bitmap %s not found\n", name);
		return;
	}

	/* Find original bitmap index */
	int idx = find_bitmap_index(name);
	if (idx == -1) {
		printf("bitmap_expand failed: bitmap_manager search failure\n");
		return;
	}

	/* Create expanded new_bitmap and replace the old bitmap */
	struct bitmap* new_bitmap = bitmap_expand(target_bitmap, size);
	if (new_bitmap == NULL) {
		printf("bitmap_expand failed: Expansion failure\n");
		return;
	}
	bitmap_manager[idx].bitmap = new_bitmap;
}

static void cmd_bitmap_set_all(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid bitmap_set_all command\n");
		printf("Usage: bitmap_set_all [name] [boolean_value]\n");
		return;
	}

	/* Check valid boolean value */
	if (!(strcmp(argv[2], "true") == 0 || strcmp(argv[2], "false") == 0)) {
		printf("bitmap_set_all failed: Invalid boolean value\n");
		printf("Boolean value: true/false\n");
		return;
	}

	char* name = argv[1];
	bool value = strcmp(argv[2], "true") == 0 ? true : false;

	/* Search target bitmap  and set all to values */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_set_all failed: Bitmap %s not found\n", name);
		return;
	}
	bitmap_set_all(target_bitmap, value);
}

static void cmd_bitmap_flip(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid bitmap_flip command\n");
		printf("Usage: bitmap_flip [name] [index]\n");
		return;
	}

	char* name = argv[1];
	size_t idx = (size_t)atoi(argv[2]);

	/* Search target bitmap and flip corresponding bit to idx */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_flip failed: Bitmap %s not found\n", name);
		return;
	}
	bitmap_flip(target_bitmap, idx);
}

static void cmd_bitmap_none(int argc, char** argv) {
	if (argc != 4) {
		printf("Invalid bitmap_none command\n");
		printf("Usage: bitmap_none [name] [start_index] [cnt]\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);

	/* Search target bitmap print out bitmap_none() result */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_none failed: Bitmap %s not found\n", name);
		return;
	}
	printf("%s\n", bitmap_none(target_bitmap, start_idx, cnt) ? "true" : "false");
}

static void cmd_bitmap_reset(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid bitmap_reset command\n");
		printf("Usage: bitmap_reset [name] [index]\n");
		return;
	}

	char* name = argv[1];
	size_t idx = (size_t)atoi(argv[2]);

	/* Search target bitmap and reset bit corresponding to idx */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_reset failed: Bitmap %s not found\n", name);
		return;
	}
	bitmap_reset(target_bitmap, idx);
}

static void cmd_bitmap_scan(int argc, char** argv) {
	if (argc != 5) {
		printf("Invalid bitmap_scan command\n");
		printf("Usage: bitmap_scan [name] [start_index] [cnt] [boolean_value]\n");
		return;
	}

	/* Check valid boolean value */
	if (!(strcmp(argv[4], "true") == 0 || strcmp(argv[4], "false") == 0)) {
		printf("bitmap_scan failed: Invalid boolean value\n");
		printf("Boolean value: true/false\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);
	bool value = strcmp(argv[4], "true") == 0 ? true : false;

	/* Search target bitmap and scan */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_scan failed: Bitmap %s not found\n", name);
		return;
	}
	size_t idx = bitmap_scan(target_bitmap, start_idx, cnt, value);
	printf("%zu\n", idx);
}

static void cmd_bitmap_scan_and_flip(int argc, char** argv) {
	if (argc != 5) {
		printf("Invalid bitmap_scan_and_flip command\n");
		printf("Usage: bitmap_scan_and_flip [name] [start_index] [cnt] [boolean_value]\n");
		return;
	}

	/* Check valid boolean value */
	if (!(strcmp(argv[4], "true") == 0 || strcmp(argv[4], "false") == 0)) {
		printf("bitmap_scan_and_flip failed: Invalid boolean value\n");
		printf("Boolean value: true/false\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);
	bool value = strcmp(argv[4], "true") == 0 ? true : false;

	/* Search target bitmap and scan_flip */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_scan_and_flip failed: Bitmap %s not found\n", name);
		return;
	}
	size_t idx = bitmap_scan_and_flip(target_bitmap, start_idx, cnt, value);
	printf("%zu\n", idx);
}

static void cmd_bitmap_set(int argc, char** argv) {
	if (argc != 4) {
		printf("Invalid bitmap_set command\n");
		printf("Usage: bitmap_set [name] [index] [boolean_value]\n");
		return;
	}

	/* Check valid boolean value */
	if (!(strcmp(argv[3], "true") == 0 || strcmp(argv[3], "false") == 0)) {
		printf("bitmap_set failed: Invalid boolean value\n");
		printf("Boolean value: true/false\n");
		return;
	}

	char* name = argv[1];
	size_t idx = (size_t)atoi(argv[2]);
	bool value = strcmp(argv[3], "true") == 0 ? true : false;

	/* Search target bitmap and set value */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_set failed: Bitmap %s not found\n", name);
		return;
	}
	bitmap_set(target_bitmap, idx, value);
}

static void cmd_bitmap_set_multiple(int argc, char** argv) {
	if (argc != 5) {
		printf("Invalid bitmap_set_multiple command\n");
		printf("Usage: bitmap_set_multiple [name] [start_index] [cnt] [boolean_value]\n");
		return;
	}

	/* Check valid boolean value */
	if (!(strcmp(argv[4], "true") == 0 || strcmp(argv[4], "false") == 0)) {
		printf("bitmap_set_multiple failed: Invalid boolean value\n");
		printf("Boolean value: true/false\n");
		return;
	}

	char* name = argv[1];
	size_t start_idx = (size_t)atoi(argv[2]);
	size_t cnt = (size_t)atoi(argv[3]);
	bool value = strcmp(argv[4], "true") == 0 ? true : false;

	/* Search target bitmap and set multiple values */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_set_multiple failed: Bitmap %s not found\n", name);
		return;
	}
	bitmap_set_multiple(target_bitmap, start_idx, cnt, value);
}

static void cmd_bitmap_size(int argc, char** argv) {
	if (argc != 2) {
		printf("Invalid bitmap_size command\n");
		printf("Usage: bitmap_size [name]\n");
		return;
	}

	char* name = argv[1];

	/* Search target bitmap and print out size */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_size failed: Bitmap %s not found\n", name);
		return;
	}
	size_t size = bitmap_size(target_bitmap);
	printf("%zu\n", size);
}

static void cmd_bitmap_test(int argc, char** argv) {
	if (argc != 3) {
		printf("Invalid bitmap_test command\n");
		printf("Usage: bitmap_test [name] [index]\n");
		return;
	}

	char* name = argv[1];
	size_t idx = (size_t)atoi(argv[2]);

	/* Search target bitmap and print out test result */
	struct bitmap* target_bitmap = find_bitmap(name);
	if (target_bitmap == NULL) {
		printf("bitmap_test failed: Bitmap %s not found\n", name);
		return;
	}
	printf("%s\n", bitmap_test(target_bitmap, idx) ? "true" : "false");
}

/* Command table */
struct command command_table[] = {
	/* Mutual commands */
	{ "create", cmd_create }, // create list/hashtable/bitmap list0/hash1/bitmap2
	{ "dumpdata", cmd_dumpdata }, // dumpdata list0/hash1/bitmap2
	{ "delete", cmd_delete} , // delete list0/hash1/bitmap2
	{ "quit", cmd_quit }, // quit

	/* List commands */
	{ "list_push_back", cmd_list_push_back }, // list_push_back list0 2
	{ "list_push_front", cmd_list_push_front }, // list_push_front list0 2
	{ "list_front", cmd_list_front }, // list_front list0
	{ "list_back", cmd_list_back }, // list_back list0
	{ "list_pop_back", cmd_list_pop_back }, // list_pop_back list0
	{ "list_pop_front", cmd_list_pop_front }, // list_pop_front list0
	{ "list_insert", cmd_list_insert }, // list_insert list0 1 2
	{ "list_insert_ordered", cmd_list_insert_ordered }, // list_insert_ordered list0 5
	{ "list_empty", cmd_list_empty }, // list_empty list0
	{ "list_size", cmd_list_size }, // list_size list0
	{ "list_max", cmd_list_max }, // list_max list0
	{ "list_min", cmd_list_min }, // list_min list0
	{ "list_remove", cmd_list_remove }, // list_remove list0 2
	{ "list_reverse", cmd_list_reverse }, // list_reverse list0
	{ "list_shuffle", cmd_list_shuffle }, // list_shuffle list1
	{ "list_sort", cmd_list_sort }, // list_sort list0
	{ "list_splice", cmd_list_splice }, // list_splice list0 2 list1 1 4
	{ "list_swap", cmd_list_swap }, // list_swap list0 4 2
	{ "list_unique", cmd_list_unique }, // list_unique list0 list1 + list_unique list1

	/* Hashtable commands */
	{ "hash_insert", cmd_hash_insert }, // hash_insert hash0 1
	{ "hash_apply", cmd_hash_apply }, // hash_apply hash0 square + hash_apply hash0 triple
	{ "hash_delete", cmd_hash_delete }, // hash_delete hash0 10
	{ "hash_empty", cmd_hash_empty }, // hash_empty hash0
	{ "hash_size", cmd_hash_size }, // hash_size hash0
	{ "hash_clear", cmd_hash_clear }, // hash_clear hash0
	{ "hash_find", cmd_hash_find }, // hash_find hash0 10000
	{ "hash_replace", cmd_hash_replace }, // hash_replace hash0 100

	/* Bitmap commands */
	{ "bitmap_mark", cmd_bitmap_mark }, // bitmap_mark bm0 5
	{ "bitmap_all", cmd_bitmap_all }, // bitmap_all bm0 7 3
	{ "bitmap_any", cmd_bitmap_any }, // bitmap_any bm0 7 3
	{ "bitmap_contains", cmd_bitmap_contains }, // bm,9 7 3 true/false
	{ "bitmap_count", cmd_bitmap_count }, // bitmap_count bm0 2 10 true/false
	{ "bitmap_dump", cmd_bitmap_dump }, // bitmap_dump bm0
	{ "bitmap_expand", cmd_bitmap_expand }, // bitmap_expand bm0 4
	{ "bitmap_set_all", cmd_bitmap_set_all }, // bitmap_set_all bm0 true/false
	{ "bitmap_flip", cmd_bitmap_flip }, // bitmap_flip bm0 9
	{ "bitmap_none", cmd_bitmap_none }, // bitmap_none bm0 1 4
	{ "bitmap_reset", cmd_bitmap_reset }, // bitmap_reset bm0 5
	{ "bitmap_scan", cmd_bitmap_scan }, // bitmap_scan bm0 0 5 true/false
	{ "bitmap_scan_and_flip", cmd_bitmap_scan_and_flip }, // bitmap_scan_and_filp bm0 0 5 true/false
	{ "bitmap_set", cmd_bitmap_set }, // bitmap_set bm0 0 true/false
	{ "bitmap_set_multiple", cmd_bitmap_set_multiple }, // bitmap_set_multiple bm0 2 9 true/false
	{ "bitmap_size", cmd_bitmap_size }, // bitmap_size bm7
	{ "bitmap_test", cmd_bitmap_test } // bitmap_test bm0 6
};

void execute_command(char* command_name) {
	int argc = 0;
	const int argv_size = 20;
	char* argv[argv_size];
	memset(argv, 0, sizeof(char*) * argv_size);

	/* Split the command with respect to the restrictor */
	char* token = strtok(command_name, " \n");
	while (token != NULL && argc < argv_size) {
		argv[argc++] = token;
		token = strtok(NULL, " \n");
	}

	/* Do nothing when command is empty */
	if (argv == 0) return;

	/* Search the command and execute if exists */
	size_t table_size = sizeof(command_table) / sizeof(struct command);
	for (size_t i = 0; i < table_size; i++) {
		if (strcmp(argv[0], command_table[i].name) == 0) {
			command_table[i].func(argc, argv);
			return;
		}
	}

	/* Otherwise print out error */
	printf("Unknown command: %s\n", argv[0]);
}