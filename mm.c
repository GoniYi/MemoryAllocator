#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/*
 * BEFORE GETTING STARTED:
 *
 * Familiarize yourself with the functions and constants/variables
 * in the following included files.
 * This will make the project a LOT easier as you go!!
 *
 * The diagram in Section 4.1 (Specification) of the handout will help you
 * understand the constants in mm.h
 * Section 4.2 (Support Routines) of the handout has information about
 * the functions in mminline.h and memlib.h
 */
#include "./memlib.h"
#include "./mm.h"
#include "./mminline.h"

block_t *prologue;
block_t *epilogue;
// min size to call with mem_sbrk
long ALLO_SIZE = 1024;

// rounds up to the nearest multiple of WORD_SIZE
static inline long align(long size) {
    return (((size) + (WORD_SIZE - 1)) & ~(WORD_SIZE - 1));
}

/*
 *                             _       _ _
 *     _ __ ___  _ __ ___     (_)_ __ (_) |_
 *    | '_ ` _ \| '_ ` _ \    | | '_ \| | __|
 *    | | | | | | | | | | |   | | | | | | |_
 *    |_| |_| |_|_| |_| |_|___|_|_| |_|_|\__|
 *                       |_____|
 *
 * initializes the dynamic storage allocator (allocate initial heap space)
 * arguments: none
 * returns: 0, if successful
 *         -1, if an error occurs
 */
int mm_init(void) {
    // set the pointer for prologue
    prologue = mem_sbrk(TAGS_SIZE);
    if ((void *)-1 == prologue) {
        // if mem_sbrk errors, return -1;
        return -1;
    }
    block_set_size_and_allocated(prologue, TAGS_SIZE, 1);
    // starts cyclic chain by making a pointer for a prologue
    epilogue = block_next(prologue);
    block_set_size_and_allocated(epilogue, TAGS_SIZE, 1);
    // set flist_first to NULL so traces don't act up
    flist_first = NULL;
    return 0;
}

/*
*this function will help me get a long that is atleast MINBLOCKSIZE
 and multiple WORD_SIZE
 *arguments: current_size, the size of the block that is passed in
 *returns: a long that is the adjusted based on the passed in size
*/
long resize(long current_size) {
    long result;
    if (current_size % ALIGNMENT != 0) {
        // gets the multiple
        result = align(current_size);
    } else {
        result = current_size;
    }
    // add the size of the tags to account for the adjustment number
    result += TAGS_SIZE;
    if (result < MINBLOCKSIZE) {
        result = MINBLOCKSIZE;
    }
    return result;
}

/**
 *  * | '_ ` _ \| '_ ` _ \    | '_ ` _ \ / _` | | |/ _ \ / __| helper
 *    | | | | | | | | | | |   | | | | | | (_| | | | (_) | (__
 *    |_| |_| |_|_| |_| |_|___|_| |_| |_|\__,_|_|_|\___/ \___|
 *                       |_____|
 * function that will help split blocks into an allocated or free block
 * arguments: free -> size of the free block, allocate -> size of the alloaced
 * block, block -> the block that is being split returns: NULL
 */
void malloc_helper(long free, long allocate, block_t *block) {
    // have to set the size of the block first then
    // allocate the necessary
    if (free > MINBLOCKSIZE) {
        block_set_size(block, allocate);
        block_t *left_over_memory = block_next(block);
        block_set_size_and_allocated(left_over_memory, free, 0);
        insert_free_block(left_over_memory);
    }
    // return NULL;
}

/*     _ __ ___  _ __ ___      _ __ ___   __ _| | | ___   ___
 *    | '_ ` _ \| '_ ` _ \    | '_ ` _ \ / _` | | |/ _ \ / __|
 *    | | | | | | | | | | |   | | | | | | (_| | | | (_) | (__
 *    |_| |_| |_|_| |_| |_|___|_| |_| |_|\__,_|_|_|\___/ \___|
 *                       |_____|
 *
 * allocates a block of memory and returns a pointer to that block's payload
 * arguments: size: the desired payload size for the block
 * returns: a pointer to the newly-allocated block's payload (whose size
 *          is a multiple of ALIGNMENT), or NULL if an error occurred
 */
void *mm_malloc(long size) {
    // TODO
    // if the is 0, we dont malloc
    if (size == 0) {
        return NULL;
    }

    // get the pointer to the first block in the free list
    block_t *block = flist_first;
    long total_size = resize(size);
    if (block != NULL) {
        // we need to use the "do" here so that the code can run first before
        // the condition is checked
        do {
            // if the block we are at is large enough to malloc
            long b_size = block_size(block);
            if (b_size >= total_size) {
                // free block is too small to get split
                if ((b_size == total_size) ||
                    ((b_size - total_size) < MINBLOCKSIZE)) {
                    pull_free_block(block);
                    block_set_allocated(block, 1);
                    return block->payload;
                } else {
                    // we can split the block into two blocks
                    block_set_size_and_allocated(block, b_size - total_size, 0);
                    block_t *next_block = block_next(block);
                    block_set_size_and_allocated(next_block, total_size, 1);
                    return next_block->payload;
                    /**
                     * maybe i can use a helper for this
                     */
                }
                // if the block is also large enough to be split
            }
            // get the next block
            block = block_flink(block);
        } while (block != flist_first);
    }
    // get the pointer of the previous block before epilogue so we can coalesce
    block_t *prev_block = block_prev(epilogue);
    long prev_block_size = block_size(prev_block);

    // we need to check if the total size of the block is larger than the
    // smallest amount we allow the heap to move by (given by ALLO_SIZE)
    if (ALLO_SIZE < total_size) {
        if ((void *)-1 == mem_sbrk(total_size)) {
            return NULL;
        }
        block_t *prev_epilogue = epilogue;
        block_set_size_and_allocated(prev_epilogue, total_size, 1);

        block_set_size_and_allocated(block_next(prev_epilogue), TAGS_SIZE, 1);
        epilogue = block_next(prev_epilogue);
        return prev_epilogue->payload;
    } else {
        if ((void *)-1 == mem_sbrk(ALLO_SIZE)) {
            return NULL;
        }
        // coalesce -> checking if the block before epilogue is free
        if (block_allocated(prev_block) == 0) {
            pull_free_block(prev_block);
            block_set_size_and_allocated(prev_block,
                                         prev_block_size + ALLO_SIZE, 1);
            block_set_size_and_allocated(block_next(prev_block), TAGS_SIZE, 1);
            epilogue = block_next(prev_block);

            // splits the block if it is big enough to be split
            malloc_helper(prev_block_size, total_size + ALLO_SIZE - total_size,
                          prev_block);
            return prev_block->payload;
        } else {
            // newly allocated block gets set to the epilogue
            block_t *prev_epilogue = epilogue;
            block_set_size_and_allocated(prev_epilogue, ALLO_SIZE, 1);
            if ((block_size(prev_epilogue) - total_size) > MINBLOCKSIZE) {
                malloc_helper(ALLO_SIZE - total_size, total_size,
                              prev_epilogue);

                block_t *new_free_block = block_next(prev_epilogue);
                block_set_size_and_allocated(block_next(new_free_block),
                                             TAGS_SIZE, 1);
                epilogue = block_next(new_free_block);
            }

            // when the block cannot be split
            else {
                block_set_size_and_allocated(block_next(prev_epilogue),
                                             TAGS_SIZE, 1);
                epilogue = block_next(prev_epilogue);
            }
            return prev_epilogue->payload;
        }
    }
    // return NULL;
}

/*                              __
 *     _ __ ___  _ __ ___      / _|_ __ ___  ___
 *    | '_ ` _ \| '_ ` _ \    | |_| '__/ _ \/ _ \
 *    | | | | | | | | | | |   |  _| | |  __/  __/
 *    |_| |_| |_|_| |_| |_|___|_| |_|  \___|\___|
 *                       |_____|
 *
 * frees a block of memory, enabling it to be reused later
 * arguments: ptr: pointer to the block's payload
 * returns: nothing
 */
void mm_free(void *ptr) {
    // TODO
    if (ptr == NULL) {
        return;
    }
    block_t *block_to_free = payload_to_block(ptr);
    if (block_to_free == NULL) {
        return;
    }
    // this is where i will coalesce blocks that are adjecent to the prt
    // gets the adjacent blocks
    block_t *next_block = block_next(block_to_free);
    block_t *prev_block = block_prev(block_to_free);

    // if both are not allocated
    if ((block_allocated(next_block) == 0) &&
        (block_allocated(prev_block) == 0)) {
        // get the free block
        pull_free_block(next_block);
        // now we can set the new size of the free block
        block_set_size_and_allocated(prev_block,
                                     block_size(block_to_free) +
                                         block_size(next_block) +
                                         block_size(prev_block),
                                     0);
    }
    // if only the previous block is not allocated for
    else if (block_allocated(prev_block) == 0) {
        block_set_size_and_allocated(
            prev_block, block_size(block_to_free) + block_size(prev_block), 0);
    }
    // if only the next block is not allocated for
    else if (block_allocated(next_block) == 0) {
        pull_free_block(next_block);
        block_set_size_and_allocated(
            block_to_free, block_size(block_to_free) + block_size(next_block),
            0);
        // put the block into the free list
        insert_free_block(block_to_free);
    } else {
        // else we put the freed block into the free list
        block_set_allocated(block_to_free, 0);
        insert_free_block(block_to_free);
    }
    // return NULL;
}

/*
 *                                            _ _
 *     _ __ ___  _ __ ___      _ __ ___  __ _| | | ___   ___
 *    | '_ ` _ \| '_ ` _ \    | '__/ _ \/ _` | | |/ _ \ / __|
 *    | | | | | | | | | | |   | | |  __/ (_| | | | (_) | (__
 *    |_| |_| |_|_| |_| |_|___|_|  \___|\__,_|_|_|\___/ \___|
 *                       |_____|
 *
 * reallocates a memory block to update it with a new given size
 * arguments: ptr: a pointer to the memory block's payload
 *            size: the desired new payload size
 * returns: a pointer to the new memory block's payload
 */
void *mm_realloc(void *ptr, long size) {
    // TODO
    // if size == 0 free the pointer and return NUll
    if (size == 0) {
        mm_free(ptr);
        return NULL;
    }
    // if null call mallac
    if (ptr == NULL) {
        return mm_malloc(size);
    }

    // get a new size that is at least MINBLOCKSIZE
    long new_size = resize(size);

    // gets a pointer to the previous block that the pointer is in
    block_t *prev_block = payload_to_block(ptr);
    long prev_block_size = block_size(prev_block);

    // if the previous size is the same as the new size, then return the pointer
    // we dont need to reallocate any other space

    // coalescing adjecent blocks that are the correct size
    if (prev_block_size < new_size) {
        block_t *front_block = block_next(prev_block);
        block_t *back_block = block_prev(prev_block);
        long prev_total_size =
            block_size(back_block) + prev_block_size + block_size(front_block);
        long back_block_size = block_size(back_block) + prev_block_size;
        long total_size = prev_block_size + block_size(front_block);

        if (((block_allocated(front_block) == 0) &&
             (block_allocated(back_block) == 0)) &&
            (prev_total_size > new_size)) {
            pull_free_block(back_block);
            pull_free_block(front_block);
            block_set_size_and_allocated(back_block, prev_total_size, 1);
            memmove(back_block->payload, ptr, prev_block_size);
            malloc_helper(prev_total_size - new_size, new_size, back_block);

            // we can return the payload for the block previous to the current
            // one
            return back_block->payload;
        } else if ((block_allocated(back_block) == 0) &&
                   (back_block_size > new_size)) {
            pull_free_block(back_block);
            block_set_size_and_allocated(back_block, back_block_size, 1);
            // mm_free()
            // memcpy(back_block->payload[0], prev_block_size);?
            memmove(back_block->payload, ptr, prev_block_size);
            malloc_helper(back_block_size - new_size, new_size, back_block);

            return back_block->payload;
        } else if ((block_allocated(front_block) == 0) &&
                   (total_size > new_size)) {
            // coalesce smaller blocks into the larger block here
            pull_free_block(front_block);
            block_set_size_and_allocated(prev_block, total_size, 1);

            // split the blocks only if it is larger than the smallest
            // amount part of compaction; we do this so we dont have really
            // small, unusuable blocks of memory
            malloc_helper(total_size - new_size, new_size, prev_block);

            return prev_block->payload;
        } else {
            // can't coalesce, so use malloc to get memory block of desired size
            // make a new payload that has the new size
            void *res_payload = mm_malloc(new_size);
            memmove(res_payload, ptr, prev_block_size);
            mm_free(ptr);
            return res_payload;
        }
    }

    // use previous allocated block since the size is too large
    else {
        if ((block_size(prev_block) - new_size) <= MINBLOCKSIZE) {
            // if the block is too small, return the pointer
            return ptr;
        } else {
            // if the block is large enough we can split it and return the
            // pointer
            malloc_helper(prev_block_size - new_size, new_size, prev_block);
            return ptr;
        }
        return ptr;
    }
    // return ptr
    // return NULL;
}
