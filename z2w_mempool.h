#ifndef __Z2W_MEMPOOL_H__
#define __Z2W_MEMPOOL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef struct mempool_s
{
    int blocksize;
    int freecount;
    uint8_t *free_ptr;
    uint8_t *mem;
} mempool_t;

int
mempool_create(mempool_t* m, int block_size);

void 
mempool_destroy(mempool_t* m);

void* 
mempool_alloc(mempool_t* m);

void 
mempool_free(mempool_t* m, void* ptr);

#ifdef __cplusplus
}
#endif

#endif
