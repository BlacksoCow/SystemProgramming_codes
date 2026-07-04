/* <Heap layout>
   [ Class roots: NCLASS x 4B ][ Padding 4B ][ Prologue 8B ][ ...Blocks... ][ Epilogue 4B ]

   <Block layout>
   Allocated:  [ Header 4B ][ Payload ][ Footer 4B ]
   Free:       [ Header 4B ][ Predecessor 4B ][ Successor 4B ][ ... ][ Footer 4B ]

   Header/Footer hold Block size | Allocated bit. Boundary tags let us coalesce with the previous block in O(1).
   In a free block we store the predecessor/successor of its size-class list NOT as 8-byte pointers, but as
   4-byte OFFSETS from the heap base. An offset of 0 means no node. This keeps the minimum free block at 16 bytes
   even on a 64-bit computer. The class list roots are kept inside the heap in a fixed position. */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>
#include "mm.h"
#include "memlib.h"

team_t team = {
	/* Student ID */
	"20221629",
	/* Full name  */
	"Kwanwoo Han",
	/* Email */
	"kwnawoo75@naver.com",
};

#define WORD 4				/* Word size */
#define DOUBLE_WORD	8		/* Double word size = alignment */
#define CHUNK (1 << 12)		/* Default heap growth in bytes */
#define MIN_BLOCK 16		/* Minimum block size creatable*/
#define NUM_CLASS 20		/* Number of size classes */
#define BIG_ALLOC 96		/* Limit exceeding request size */

static char* heap_base;		/* Base for conversion between offset and address */
static char* class_roots;	/* Starting pointer of the root offsets set in the heap */
static char* prologue;		/* Prologue block payload pointer */

/* Round a request up to the nearest multiple of 8 */
static size_t align8(size_t size) {
	return (size + (DOUBLE_WORD - 1)) & ~((size_t)0x7);
}

/* Combine a block size and its allocated bit into one word */
static unsigned int pack(size_t size, int allocated) {
	return (unsigned int)(size | (allocated ? 1 : 0));
}

/* Read a word at address p */
static unsigned int read_word(void* p) {
	return *(unsigned int*)p;
}

/* Write a word at address p */
static void write_word(void* p, unsigned int value) {
	*(unsigned int*)p = value;
}

/* Return the size out of a header or footer word. */
static size_t get_size(void* header_or_footer) {
	return read_word(header_or_footer) & ~((size_t)0x7);
}

/* Return the allocated bit out of a header or footer word. */
static int is_allocated(void* header_or_footer) {
	return read_word(header_or_footer) & 0x1;
}

/* Return the pointer of the header block of bp */
static char* get_header(void* bp) {
	return (char*)bp - WORD;
}

/* Return the pointer of the footer block of bp */
static char* get_footer(void* bp) {
	return (char*)bp + get_size(get_header(bp)) - DOUBLE_WORD;
}

/* Return the pointer of the next block of bp */
static char* next_block(void* bp) {
	return (char*)bp + get_size((char*)bp - WORD);
}

/* Return the pointer of the previous block of bp */
static char* prev_block(void* bp) {
	return (char*)bp - get_size((char*)bp - DOUBLE_WORD);
}

/* Address of the predecessor slot */
static char* pred_slot(void* bp) {
	return (char*)bp;
}

/* Address of the successor slot */
static char* succ_slot(void* bp) {
	return (char*)bp + WORD;
}

/* Convert between a real address and its offset from the heap base */
static unsigned int address_to_offset(void* bp) {
	return bp != NULL ? (unsigned int)((char*)bp - heap_base) : 0;
}

/* Convert between its offset and a real address from the heap base */
static void* offset_to_address(unsigned int offset) {
	return offset != 0 ? (void*)(heap_base + offset) : NULL;
}

/* Read the predecessor and successor of a free block */
static void* get_pred(void* bp) {
	return offset_to_address(read_word(pred_slot(bp)));
}

/* Write the predecessor and successor of a free block */
static void set_pred(void* bp, void* node) {
	write_word(pred_slot(bp), address_to_offset(node));
}

/* Read the predecessor and successor of a free block */
static void* get_succ(void* bp) {
	return offset_to_address(read_word(succ_slot(bp)));
}

/* Write the predecessor and successor of a free block */
static void set_succ(void* bp, void* node) {
	write_word(succ_slot(bp), address_to_offset(node));
}

/* Address of the root link for a given size class. */
static char* root_of_class(int class_index) {
	return class_roots + class_index * WORD;
}

/* Read the class head pointer */
static void* get_class_head(int class_index) {
	return offset_to_address(read_word(root_of_class(class_index)));
}

/* Write the class head pointer */
static void set_class_head(int class_index, void* node) {
	write_word(root_of_class(class_index), address_to_offset(node));
}

/* Map a block size to a class index that classes cover */
static int class_index_for(size_t size) {
	int index = 0;
	size_t bound = MIN_BLOCK;
	while (index < NUM_CLASS - 1 && size > bound)
		bound <<= 1, index++;
	return index;
}

/* Insert bp into list */
static void list_insert(void* bp, size_t size) {
	int class_index = class_index_for(size);
	void* old_head = get_class_head(class_index);
	set_pred(bp, NULL);
	set_succ(bp, old_head);
	if (old_head != NULL)
		set_pred(old_head, bp);
	set_class_head(class_index, bp);
}

/* Remove bp from the list */
static void list_remove(void* bp) {
	int class_index = class_index_for(get_size(get_header(bp)));
	void* pred = get_pred(bp);
	void* succ = get_succ(bp);
	if (pred != NULL)
		set_succ(pred, succ);
	else
		set_class_head(class_index, succ);
	if (succ != NULL)
		set_pred(succ, pred);
}

/* Merge bp with any free neighbours, insert the result, and return it */
static void* coalesce(void* bp) {
	int prev_alloc = is_allocated(get_footer(prev_block(bp)));
	int next_alloc = is_allocated(get_header(next_block(bp)));
	size_t size = get_size(get_header(bp));
	if (prev_alloc && next_alloc) {
		/* Nothing to merge */
	}
	else if (prev_alloc && !next_alloc) {
		/* Merge with the next block */
		list_remove(next_block(bp));
		size += get_size(get_header(next_block(bp)));
		write_word(get_header(bp), pack(size, 0));
		write_word(get_footer(bp), pack(size, 0));
	}
	else if (!prev_alloc && next_alloc) {
		/* Merge with the previous block */
		list_remove(prev_block(bp));
		size += get_size(get_header(prev_block(bp)));
		bp = prev_block(bp);
		write_word(get_header(bp), pack(size, 0));
		write_word(get_footer(bp), pack(size, 0));
	}
	else {
		/* Merge with both neighbours */
		list_remove(prev_block(bp));
		list_remove(next_block(bp));
		size += get_size(get_header(prev_block(bp)));
		size += get_size(get_header(next_block(bp)));
		bp = prev_block(bp);
		write_word(get_header(bp), pack(size, 0));
		write_word(get_footer(bp), pack(size, 0));
	}
	list_insert(bp, size);
	return bp;
}

/* Extend the current heap */
static void* extend_heap(size_t bytes) {
	/* Keep the heap 8byte aligned and never grow by less than a block */
	size_t size = align8(bytes);
	size = size >= MIN_BLOCK ? size : MIN_BLOCK;

	char* bp = mem_sbrk((int)size);
	if ((long)bp == -1) return NULL;

	/* Old epilogue becomes the new free block's header */
	write_word(get_header(bp), pack(size, 0));
	write_word(get_footer(bp), pack(size, 0));
	write_word(get_header(next_block(bp)), pack(0, 1));
	return coalesce(bp);
}

/* Return the pointer of the block found by best fit policy in segregated list */
static void* find_fit(size_t asize) {
	void* best = NULL;
	size_t best_size = (size_t)-1;

	for (int class_index = class_index_for(asize); class_index < NUM_CLASS; class_index++) {
		for (void* bp = get_class_head(class_index); bp != NULL; bp = get_succ(bp)) {
			size_t bsize = get_size(get_header(bp));
			if (bsize >= asize) {
				if (bsize == asize) return bp;
				if (bsize < best_size)
					best_size = bsize, best = bp;
			}
		}
		if (best != NULL) return best;
	}
	return best;
}

/* Pop bp from the free list, allocate asize into the heap */
static void* place(void* bp, size_t asize) {
	size_t total = get_size(get_header(bp));
	size_t leftover = total - asize;
	list_remove(bp);
	if (leftover >= MIN_BLOCK) {
		if (asize >= BIG_ALLOC) {
			/* Leftover (free) goes in front, allocation at the back */
			write_word(get_header(bp), pack(leftover, 0));
			write_word(get_footer(bp), pack(leftover, 0));
			list_insert(bp, leftover);

			bp = next_block(bp);
			write_word(get_header(bp), pack(asize, 1));
			write_word(get_footer(bp), pack(asize, 1));
		}
		else {
			/* Allocation in front, leftover (free) at the back */
			write_word(get_header(bp), pack(asize, 1));
			write_word(get_footer(bp), pack(asize, 1));

			void* rest = next_block(bp);
			write_word(get_header(rest), pack(leftover, 0));
			write_word(get_footer(rest), pack(leftover, 0));
			list_insert(rest, leftover);
		}
	}
	else {
		write_word(get_header(bp), pack(total, 1));
		write_word(get_footer(bp), pack(total, 1));
	}
	return bp;
}

/* Adjust the request size into an aligned block size. */
static size_t adjust_size(size_t request) {
	size_t asize = align8(request + DOUBLE_WORD);
	asize = asize >= MIN_BLOCK ? asize : MIN_BLOCK;
	return asize;
}

/* Initialize heap */
int mm_init(void) {
	size_t roots_bytes = (size_t)NUM_CLASS * WORD;
	/* [Class_roots] [Prologue_header] [Prologue_footer] [Epilogue_header] */
	char* p = mem_sbrk((int)(roots_bytes + 4 * WORD));
	if ((long)p == -1) return -1;

	heap_base = (char*)mem_heap_lo();
	class_roots = p;
	for (int i = 0; i < NUM_CLASS; i++)
		write_word(root_of_class(i), 0);

	p += roots_bytes;
	write_word(p + 0 * WORD, 0); /* Alignment padding */
	write_word(p + 1 * WORD, pack(DOUBLE_WORD, 1)); /* Prologue header */
	write_word(p + 2 * WORD, pack(DOUBLE_WORD, 1)); /* Prologue footer */
	write_word(p + 3 * WORD, pack(0, 1)); /* Epilogue header */
	prologue = p + 2 * WORD;

	if (extend_heap(CHUNK) == NULL) return -1;
	return 0;
}

/* Allocate memory into heap, extend when insufficeint space left */
void* mm_malloc(size_t size) {
	if (size == 0) return NULL;

	size_t asize = adjust_size(size);
	void* bp = find_fit(asize);
	if (bp != NULL) return place(bp, asize);

	bp = extend_heap(asize > CHUNK ? asize : CHUNK);
	if (bp == NULL) return NULL;
	return place(bp, asize);
}

/* Free allocated memory from heap */
void mm_free(void* ptr){
	if (ptr == NULL) return;
	size_t size = get_size(get_header(ptr));
	write_word(get_header(ptr), pack(size, 0));
	write_word(get_footer(ptr), pack(size, 0));
	coalesce(ptr);
}

/* Rellocate the block with requested size, attempt to avoid allocation
   by considering 3 cases that can bypass allocation and copy */
void* mm_realloc(void* ptr, size_t size) {
	if (ptr == NULL) return mm_malloc(size);
	if (size == 0) {
		mm_free(ptr);
		return NULL;
	}

	size_t old_size = get_size(get_header(ptr));
	size_t asize = adjust_size(size);

	/* Case 1: Shinking, split off the tail if size is greater than MIN_BLOCK */
	if (asize <= old_size) {
		if (old_size - asize >= MIN_BLOCK) {
			write_word(get_header(ptr), pack(asize, 1));
			write_word(get_footer(ptr), pack(asize, 1));

			void* tail = next_block(ptr);
			write_word(get_header(tail), pack(old_size - asize, 0));
			write_word(get_footer(tail), pack(old_size - asize, 0));
			coalesce(tail);
		}
		return ptr;
	}

	/* Peek at the following block */
	void* next = next_block(ptr);
	int next_alloc = is_allocated(get_header(next));
	size_t next_size = get_size(get_header(next));

	/* Case 2: Maintaining, the next block is free and big enough to handle the request size. */
	if (!next_alloc && next_size > 0 && old_size + next_size >= asize) {
		list_remove(next);
		size_t combined = old_size + next_size;

		if (combined - asize >= MIN_BLOCK) {
			write_word(get_header(ptr), pack(asize, 1));
			write_word(get_footer(ptr), pack(asize, 1));

			void* rest = next_block(ptr);
			write_word(get_header(rest), pack(combined - asize, 0));
			write_word(get_footer(rest), pack(combined - asize, 0));
			list_insert(rest, combined - asize);
		}
		else {
			write_word(get_header(ptr), pack(combined, 1));
			write_word(get_footer(ptr), pack(combined, 1));
		}
		return ptr;
	}

	/* Case 3: Expanding, ptr is just before epilogue */
	if (next_size == 0) {
		size_t shortfall = asize - old_size;
		if (extend_heap(shortfall > MIN_BLOCK ? shortfall : MIN_BLOCK) == NULL) return NULL;

		void* grown = next_block(ptr);
		list_remove(grown);
		size_t combined = old_size + get_size(get_header(grown));

		if (combined - asize >= MIN_BLOCK) {
			write_word(get_header(ptr), pack(asize, 1));
			write_word(get_footer(ptr), pack(asize, 1));

			void* rest = next_block(ptr);
			write_word(get_header(rest), pack(combined - asize, 0));
			write_word(get_footer(rest), pack(combined - asize, 0));
			list_insert(rest, combined - asize);
		}
		else {
			write_word(get_header(ptr), pack(combined, 1));
			write_word(get_footer(ptr), pack(combined, 1));
		}
		return ptr;
	}

	/* Case 4: No choice but to allocate and copy */
	void* newptr = mm_malloc(size);
	if (newptr == NULL) return NULL;

	size_t copy = old_size - DOUBLE_WORD;
	copy = copy >= size ? copy : size;
	memcpy(newptr, ptr, copy);
	mm_free(ptr);
	return newptr;
}