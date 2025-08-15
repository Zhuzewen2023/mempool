#include "z2w_mempool_dynamic.h"
#include "z2w_memlog.h"
#include <stddef.h>
#include <stdlib.h>

/*size建议推荐值4096*/
int
mp_create(mp_pool_t* pool, size_t size)
{
    if (NULL == pool || size <= 0) {
        MEM_LOG("mp_create: invalid param\n");
        return -1;
    }
    void* mem = malloc(size);
    if (mem == NULL) {
        MEM_LOG("mp_create: malloc failed\n");
        return -2;
    }

    mp_node_t* node = (mp_node_t*)mem;
    node->last = (uint8_t*)mem + sizeof(mp_node_t);
    node->end = (uint8_t*)mem + size;
    node->next = NULL;

    pool->head = node;
    pool->max = size;
    pool->large = NULL;

    return 0;
}

void
mp_destroy(mp_pool_t* pool)
{
    if (NULL == pool) {
        MEM_LOG("mp_destroy: invalid param\n");
        return;
    }
    mp_large_t* large = pool->large;
    for (;NULL !=large; large = large->next) {
        if (large->data) {
            free(large->data);
        }
    }
    pool->large = NULL;

    mp_node_t* node = pool->head;

    for (;NULL != node;) {
        mp_node_t* temp = node->next;
        free(node);
        node = temp;
    }

    pool->head = NULL;
}

static void*
mp_alloc_block(mp_pool_t* pool, size_t size)
{
    if (NULL == pool || size <= 0) {
        MEM_LOG("mp_alloc_block: invalid param\n");
        return NULL;
    }

    // 1. 分配固定大小的新块（与创建时的max一致）
    size_t block_size = pool->max;
    mp_node_t* node = (mp_node_t*)malloc(block_size);
    if (NULL == node) {
        MEM_LOG("mp_alloc_block: malloc failed\n");
        return NULL;
    }

    // 2. 初始化新块的指针
    node->last = (uint8_t*)node + sizeof(mp_node_t);
    node->end = (uint8_t*)node + block_size;
    node->next = NULL;

    // 3. 将新块插入链表头部（效率更高，O(1)）
    if (NULL == pool->head) {
        pool->head = node;
    } else {
        node->next = pool->head;
        pool->head = node;
    }

    // 4. 检查可用空间是否足够，避免越界
    size_t available = node->end - node->last;
    if (size > available) {
        MEM_LOG("mp_alloc_block: insufficient space (need %zu, have %zu)\n", size, available);
        // 回滚：从链表移除并释放新块
        pool->head = node->next;
        free(node);
        return NULL;
    }

    // 5. 分配内存并更新指针
    void* ptr = node->last;
    node->last += size;
    return ptr;
    
}

static void*
mp_alloc_large(mp_pool_t* pool, size_t size)
{
    if (NULL == pool || size <= 0) {
        MEM_LOG("mp_alloc_large: invalid param\n");
        return NULL;
    }
    void* ptr = malloc(size);
    if (NULL == ptr) {
        MEM_LOG("mp_alloc_large: malloc failed\n");
        return NULL;
    }

    mp_large_t* l = NULL;
    for (l = pool->large; NULL != l; l = l->next) {
        if (NULL == l->data) {
            l->data = ptr;
            return ptr;
        }
    }

    l = mp_alloc_block(pool, sizeof(mp_large_t));
    if (NULL == l) {
        free(ptr);
        return NULL;
    }
    l->data = ptr;
    
    l->next = pool->large;
    pool->large = l;

    return ptr;

}

void*
mp_alloc(mp_pool_t* pool, size_t size)
{
    if (NULL == pool || size <= 0) {
        MEM_LOG("mp_alloc: invalid param\n");
        return NULL;
    }
    if (size > pool->max) {
        /*分配大块*/
        return mp_alloc_large(pool, size);
    }

    mp_node_t* node = pool->head;
    if (NULL == node) {
        return mp_alloc_block(pool, size);
    }
    for (; NULL != node; node = node->next) {
        if (node->end - node->last >= size) {
            void* mem = node->last;
            node->last += size;
            return mem;
        }
    }

    return mp_alloc_block(pool, size);

}

void
mp_free(mp_pool_t* pool, void* mem)
{
    if (NULL == pool || NULL == mem) {
        MEM_LOG("mp_free: invalid param\n");
        return;
    }
    mp_large_t* large = pool->large;
    for (;NULL != large; large = large->next) {
        if (large->data == mem) {
            free(large->data);
            large->data = NULL;
            return;
        }
    }
}

