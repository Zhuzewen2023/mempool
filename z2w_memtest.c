#include "z2w_mempool.h"
#include "z2w_memlog.h"
#include "z2w_mempool_dynamic.h"

#include "z2w_mempool_dynamic.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

// 测试宏：简化断言并输出结果
#define TEST_ASSERT(condition, msg) \
    do { \
        if (condition) { \
            printf("[OK] %s\n", msg); \
        } else { \
            printf("[FAIL] %s\n", msg); \
            assert(condition); \
        } \
    } while(0)

// 测试1：基本创建与销毁
void test_create_destroy() {
    mp_pool_t pool;
    int ret = mp_create(&pool, 4096);
    TEST_ASSERT(ret == 0, "内存池创建成功");
    TEST_ASSERT(pool.head != NULL, "初始化节点不为空");
    TEST_ASSERT(pool.max == 4096, "max值正确设置");
    TEST_ASSERT(pool.large == NULL, "大块链表初始为空");

    mp_destroy(&pool);
    TEST_ASSERT(pool.head == NULL, "销毁后head为空");
    TEST_ASSERT(pool.large == NULL, "销毁后大块链表为空");
}

// 测试2：小块内存分配与写入
void test_small_alloc() {
    mp_pool_t pool;
    mp_create(&pool, 4096);

    // 分配多个小块内存
    void* p1 = mp_alloc(&pool, 64);
    TEST_ASSERT(p1 != NULL, "分配64字节小块内存成功");
    memset(p1, 0xAA, 64);  // 写入测试

    void* p2 = mp_alloc(&pool, 128);
    TEST_ASSERT(p2 != NULL, "分配128字节小块内存成功");
    memset(p2, 0xBB, 128);

    // 验证同一节点内的地址连续性
    mp_node_t* node = pool.head;
    size_t used = node->last - (uint8_t*)node - sizeof(mp_node_t);
    TEST_ASSERT(used == 64 + 128, "节点内已用内存计算正确");

    mp_destroy(&pool);
}

// 测试3：大块内存分配与释放
void test_large_alloc_free() {
    mp_pool_t pool;
    mp_create(&pool, 4096);

    // 分配超过max的大块内存
    void* large1 = mp_alloc(&pool, 5000);
    TEST_ASSERT(large1 != NULL, "分配5000字节大块内存成功");
    memset(large1, 0xCC, 5000);

    // 验证大块链表非空
    TEST_ASSERT(pool.large != NULL, "大块链表记录有效");
    TEST_ASSERT(pool.large->data == large1, "大块节点数据指针正确");

    // 释放大块内存
    mp_free(&pool, large1);
    TEST_ASSERT(pool.large->data == NULL, "大块内存释放后标记为空");

    // 复用已释放的大块节点
    void* large2 = mp_alloc(&pool, 6000);
    TEST_ASSERT(large2 != NULL, "复用大块节点成功");
    TEST_ASSERT(pool.large->data == large2, "大块节点复用正确");

    mp_destroy(&pool);
}

// 测试4：多节点分配（现有节点空间不足时创建新节点）
void test_multi_node_alloc() {
    mp_pool_t pool;
    mp_create(&pool, 256);  // 使用小尺寸块便于测试节点创建

    // 第一次分配：使用初始节点
    void* p1 = mp_alloc(&pool, 100);
    TEST_ASSERT(p1 != NULL, "第一次分配成功");

    // 第二次分配：初始节点剩余空间不足，创建新节点
    // 初始节点可用空间：256 - sizeof(mp_node_t) ≈ 256 - 16 = 240
    // 第一次用了100，剩余140；第二次分配150，需创建新节点
    void* p2 = mp_alloc(&pool, 150);
    TEST_ASSERT(p2 != NULL, "第二次分配（新节点）成功");

    // 验证节点数量为2
    int node_count = 0;
    mp_node_t* node = pool.head;
    while (node != NULL) {
        node_count++;
        node = node->next;
    }
    TEST_ASSERT(node_count == 2, "节点数量正确（2个）");

    mp_destroy(&pool);
}

// 测试5：异常参数处理
void test_invalid_params() {
    mp_pool_t pool;
    mp_create(&pool, 4096);

    // 无效参数测试
    void* p = mp_alloc(NULL, 100);
    TEST_ASSERT(p == NULL, "传入NULL pool返回空");

    p = mp_alloc(&pool, 0);
    TEST_ASSERT(p == NULL, "分配0字节返回空");

    p = mp_alloc(&pool, 1000000000);  // 超大内存（超过malloc能力）
    TEST_ASSERT(p != NULL, "分配超大内存成功");

    mp_free(NULL, NULL);  // 无崩溃即通过
    mp_free(&pool, (void*)0x123456);  // 释放无效指针无崩溃

    mp_destroy(NULL);  // 无崩溃即通过

    mp_destroy(&pool);
}

// 测试6：内存池容量测试（验证不越界）
void test_pool_capacity() {
    const size_t block_size = 128;
    mp_pool_t pool;
    mp_create(&pool, block_size);

    // 计算单个节点最大可分配空间：block_size - sizeof(mp_node_t)
    size_t max_small = block_size - sizeof(mp_node_t);
    void* p = mp_alloc(&pool, max_small);
    TEST_ASSERT(p != NULL, "分配节点最大容量成功");

    // 尝试分配超过节点容量的内存（应失败）
    void* p_fail = mp_alloc(&pool, max_small + 1);
    TEST_ASSERT(p_fail == NULL, "分配超过节点容量失败");

    mp_destroy(&pool);
}

int main() {
    printf("=== 动态内存池测试开始 ===\n");

    test_create_destroy();
    test_small_alloc();
    test_large_alloc_free();
    test_multi_node_alloc();
    test_invalid_params();
    test_pool_capacity();

    printf("=== 所有测试通过 ===\n");
    return 0;
}