#ifndef __Z2W_MEMPOOL_DYNAMIC_H__
#define __Z2W_MEMPOOL_DYNAMIC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

typedef struct mp_node_s
{
    uint8_t* last;
    uint8_t* end;
    struct mp_node_s* next;
} mp_node_t;

typedef struct mp_large_s
{
    struct mp_large_s* next;
    void* data;
} mp_large_t;

typedef struct mp_pool_s
{
    size_t max; /*大于max就是大块，小于max就是小块*/
    mp_node_t* head;
    mp_large_t* large;
} mp_pool_t;

int
mp_create(mp_pool_t* pool, size_t size);

void
mp_destroy(mp_pool_t* pool);

void*
mp_alloc(mp_pool_t* pool, size_t size);

void
mp_free(mp_pool_t* pool, void* mem);


#ifdef __cplusplus
}
#endif

#endif
