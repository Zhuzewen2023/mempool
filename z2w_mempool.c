#include "z2w_mempool.h"
#include "z2w_memlog.h"

#include <stddef.h>

#define MEM_PAGE_SIZE 0x1000 /*4096*/

int
mempool_create(mempool_t* m, int block_size)
{
    if (NULL == m) {
        MEM_LOG("mempool_create: m is NULL\n");
        return -1;
    }

    m->blocksize = block_size;
    m->freecount = MEM_PAGE_SIZE / block_size;

    m->mem = (uint8_t*)malloc(MEM_PAGE_SIZE);
    if (NULL == m->mem) {
        MEM_LOG("mempool_create: malloc failed\n");
        return -2;
    }

    memset(m->mem, 0, MEM_PAGE_SIZE);
    m->free_ptr = m->mem;
    int i = 0;
    uint8_t* ptr = m->mem;
    for (i = 0; i < m->freecount; i++) {
        /*
            * (uint8_t**)ptr = ptr + block_size- 把当前块的起始地址 ptr 
            * 强制转换为 "指向指针的指针"（uint8_t**），这样就可以往这个地址写入一个指针值。
        */
        *(uint8_t**)ptr = ptr + block_size;
        ptr = ptr + block_size;
    }
    *(uint8_t**)ptr = NULL;

    return 0;
}

void 
mempool_destroy(mempool_t* m)
{
    if (NULL == m) {
        return;
    }

    if (NULL != m->mem) {
        free(m->mem);
        m->mem = NULL;
    }
}

void* 
mempool_alloc(mempool_t* m)
{
    if (NULL == m || 0 == m->freecount) {
        return NULL;
    }   

    void *ptr = m->free_ptr;
    m->free_ptr = *(uint8_t**)ptr;
    m->freecount--;

    return ptr;
}

void 
mempool_free(mempool_t* m, void* ptr)
{
    *(uint8_t**)ptr = m->free_ptr;
    m->free_ptr = (uint8_t*)ptr;
    m->freecount++;
}