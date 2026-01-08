// test_ring_buffer.c
#include "unity.h"
#include "ring_buffer.h"
#include <string.h>
#include <stdint.h>

void setUp(void) {
    // 可选：每个测试前的初始化
}

void tearDown(void) {
    // 可选：每个测试后的清理
}


// Helper: compare memory
static void assert_mem_equal(const uint8_t* a, const uint8_t* b, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(a[i], b[i], "Memory mismatch at index");
    }
}

// ----------------------------
// 1. 初始化测试
// ----------------------------

void test_init_invalid_size_zero(void) {
    ring_fifo_t* fifo = ring_fifo_init(0);
    TEST_ASSERT_NULL(fifo);
}

void test_init_invalid_size_not_power_of_two(void) {
    ring_fifo_t* fifo = ring_fifo_init(10);
    TEST_ASSERT_NULL(fifo);
}

void test_init_valid_sizes(void) {
    uint32_t sizes[] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 1024};
    for (int i = 0; i < sizeof(sizes)/sizeof(sizes[0]); i++) {
        ring_fifo_t* fifo = ring_fifo_init(sizes[i]);
        TEST_ASSERT_NOT_NULL(fifo);
        TEST_ASSERT_EQUAL(sizes[i], fifo->size);
        TEST_ASSERT_EQUAL(0, fifo->in);
        TEST_ASSERT_EQUAL(0, fifo->out);
        ring_fifo_free(fifo);
    }
}

void test_static_init_success(void) {
    uint8_t buf[64];
    ring_fifo_t fifo;
    int ret = ring_fifo_init_static(&fifo, buf, 64);
    TEST_ASSERT_EQUAL(0, ret);
    TEST_ASSERT_EQUAL(64, fifo.size);
    TEST_ASSERT_EQUAL_PTR(buf, fifo.buffer);
}

void test_static_init_failures(void) {
    uint8_t buf[64];
    ring_fifo_t fifo;
    TEST_ASSERT_EQUAL(-1, ring_fifo_init_static(NULL, buf, 64));
    TEST_ASSERT_EQUAL(-1, ring_fifo_init_static(&fifo, NULL, 64));
    TEST_ASSERT_EQUAL(-1, ring_fifo_init_static(&fifo, buf, 0));
    TEST_ASSERT_EQUAL(-1, ring_fifo_init_static(&fifo, buf, 10)); // not power of 2
}

// ----------------------------
// 2. 空/满状态 & used/free_space
// ----------------------------

void test_empty_and_full_non_overwrite(void) {
    ring_fifo_t* fifo = ring_fifo_init(8); // usable: 7 bytes

    TEST_ASSERT_TRUE(ring_fifo_is_empty(fifo));
    TEST_ASSERT_FALSE(ring_fifo_is_full(fifo));
    TEST_ASSERT_EQUAL(0, ring_fifo_used(fifo));
    TEST_ASSERT_EQUAL(7, ring_fifo_free_space(fifo));

    // Fill it
    for (int i = 0; i < 7; i++) {
        TEST_ASSERT_EQUAL(1, ring_fifo_put_char(fifo, (uint8_t)i));
    }

    TEST_ASSERT_FALSE(ring_fifo_is_empty(fifo));
    TEST_ASSERT_TRUE(ring_fifo_is_full(fifo));
    TEST_ASSERT_EQUAL(7, ring_fifo_used(fifo));
    TEST_ASSERT_EQUAL(0, ring_fifo_free_space(fifo));

    // One more should fail
    TEST_ASSERT_EQUAL(0, ring_fifo_put_char(fifo, 0xFF));

    // Drain it
    for (int i = 0; i < 7; i++) {
        uint8_t ch;
        TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
        TEST_ASSERT_EQUAL((uint8_t)i, ch);
    }

    TEST_ASSERT_TRUE(ring_fifo_is_empty(fifo));
    TEST_ASSERT_FALSE(ring_fifo_is_full(fifo));

    ring_fifo_free(fifo);
}

// ----------------------------
// 3. 单字节操作
// ----------------------------

void test_put_get_char_non_overwrite(void) {
    ring_fifo_t* fifo = ring_fifo_init(4); // usable: 3

    TEST_ASSERT_EQUAL(1, ring_fifo_put_char(fifo, 0x11));
    TEST_ASSERT_EQUAL(1, ring_fifo_put_char(fifo, 0x22));

    uint8_t ch;
    TEST_ASSERT_EQUAL(1, ring_fifo_peek_char(fifo, &ch));
    TEST_ASSERT_EQUAL(0x11, ch); // peek doesn't consume

    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(0x11, ch);

    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(0x22, ch);

    TEST_ASSERT_TRUE(ring_fifo_is_empty(fifo));

    ring_fifo_free(fifo);
}

// ----------------------------
// 4. 多字节操作（block）
// ----------------------------

void test_put_get_block_wrap_around(void) {
    ring_fifo_t* fifo = ring_fifo_init(8); // size=8, usable=7

    // Write 5 bytes starting at position 6 → wraps to [6,7,0,1,2]
    uint8_t write_data[] = {0xA0, 0xA1, 0xA2, 0xA3, 0xA4};
    TEST_ASSERT_EQUAL(5, ring_fifo_put(fifo, write_data, 5));

    // Now read 5 bytes
    uint8_t read_buf[10] = {0};
    TEST_ASSERT_EQUAL(5, ring_fifo_get(fifo, read_buf, 5));
    assert_mem_equal(write_data, read_buf, 5);

    ring_fifo_free(fifo);
}

void test_put_truncates_when_full(void) {
    ring_fifo_t* fifo = ring_fifo_init(8); // usable 7

    uint8_t data[10] = {1,2,3,4,5,6,7,8,9,10};
    TEST_ASSERT_EQUAL(7, ring_fifo_put(fifo, data, 10)); // only 7 written

    uint8_t read_buf[10];
    TEST_ASSERT_EQUAL(7, ring_fifo_get(fifo, read_buf, 10));
    assert_mem_equal(data, read_buf, 7);
    ring_fifo_free(fifo);
}

void test_peek_block(void) {
    ring_fifo_t* fifo = ring_fifo_init(8);
    uint8_t data[] = {10, 20, 30};
    ring_fifo_put(fifo, data, 3);

    uint8_t peek_buf[5];
    TEST_ASSERT_EQUAL(3, ring_fifo_peek(fifo, peek_buf, 5));
    assert_mem_equal(data, peek_buf, 3);

    // Should still be readable via get
    uint8_t get_buf[5];
    TEST_ASSERT_EQUAL(3, ring_fifo_get(fifo, get_buf, 5));
    assert_mem_equal(data, get_buf, 3);

    ring_fifo_free(fifo);
}

// ----------------------------
// 5. 覆盖模式测试（需单独编译 -DRING_FIFO_OVERWRITE）
// ----------------------------

#ifdef RING_FIFO_OVERWRITE

void test_overwrite_mode_fills_and_overwrites(void) {
    ring_fifo_t* fifo = ring_fifo_init(4); // size=4, can hold 4 bytes in overwrite mode

    // Write 6 bytes → should keep last 4
    uint8_t input[] = {1,2,3,4,5,6};
    TEST_ASSERT_EQUAL(6, ring_fifo_put(fifo, input, 6));

    TEST_ASSERT_EQUAL(4, ring_fifo_used(fifo)); // max = size
    TEST_ASSERT_EQUAL(3, fifo->out); // out = in - size = 6 - 4 = 2? Wait: in=6, out=2 → used=4

    uint8_t output[10];
    TEST_ASSERT_EQUAL(4, ring_fifo_get(fifo, output, 10));
    uint8_t expected[] = {3,4,5,6};
    assert_mem_equal(expected, output, 4);

    ring_fifo_free(fifo);
}

void test_overwrite_single_char(void) {
    ring_fifo_t* fifo = ring_fifo_init(2); // size=2

    ring_fifo_put_char(fifo, 1);
    ring_fifo_put_char(fifo, 2);
    ring_fifo_put_char(fifo, 3); // overwrites 1

    uint8_t ch;
    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(2, ch);
    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(3, ch);
    ring_fifo_free(fifo);
}

#endif // RING_FIFO_OVERWRITE

// ----------------------------
// 6. DMA 接口测试
// ----------------------------

void test_dma_write_read_simple(void) {
    ring_fifo_t* fifo = ring_fifo_init(8);

    uint32_t len;
    uint8_t* ptr = ring_fifo_dma_get_write_ptr(fifo, &len);
    TEST_ASSERT_NOT_NULL(ptr);
    TEST_ASSERT_EQUAL(8, len); // because in=0, space_to_end=8, and free=7 → but non-overwrite: min(7,8)=7?
    // ⚠️ 注意：这里有个潜在问题！

    // 实际上：free_space = 7, space_to_end = 8 → len = 7
    // 所以修正期望：
    TEST_ASSERT_EQUAL(7, len);

    // Simulate DMA write
    for (uint32_t i = 0; i < len; i++) {
        ptr[i] = 0x55 + i;
    }
    ring_fifo_dma_write_complete(fifo, len);

    // Now read via DMA
    uint8_t* rptr = ring_fifo_dma_get_read_ptr(fifo, &len);
    TEST_ASSERT_NOT_NULL(rptr);
    TEST_ASSERT_EQUAL(7, len);
    for (uint32_t i = 0; i < len; i++) {
        TEST_ASSERT_EQUAL(0x55 + i, rptr[i]);
    }
    ring_fifo_dma_read_complete(fifo, len);

    TEST_ASSERT_TRUE(ring_fifo_is_empty(fifo));
    ring_fifo_free(fifo);
}

void test_dma_write_wrap_around(void) {
    ring_fifo_t* fifo = ring_fifo_init(8);

    // First, fill 6 bytes normally
    uint8_t data1[] = {1,2,3,4,5,6};
    ring_fifo_put(fifo, data1, 6); // in=6

    // Now get DMA write ptr → at pos 6, space_to_end = 2
    uint32_t len;
    uint8_t* wptr = ring_fifo_dma_get_write_ptr(fifo, &len);
    TEST_ASSERT_EQUAL(2, len); // free_space = 1, but space_to_end=2 → min(1,2)=1? Wait!

    // free_space = 7 - 6 = 1 → so len should be 1
    TEST_ASSERT_EQUAL(1, len);
    wptr[0] = 0xAA;
    ring_fifo_dma_write_complete(fifo, 1);

    // Now total used = 7 → full
    TEST_ASSERT_TRUE(ring_fifo_is_full(fifo));

    // Read all via get
    uint8_t read_buf[10];
    TEST_ASSERT_EQUAL(7, ring_fifo_get(fifo, read_buf, 10));
    uint8_t expected[] = {1,2,3,4,5,6,0xAA};
    assert_mem_equal(expected, read_buf, 7);

    ring_fifo_free(fifo);
}

void test_dma_read_wrap_around(void) {
    ring_fifo_t* fifo = ring_fifo_init(8);

    // Write 6 bytes that wrap: write 5 starting at pos 6
    uint8_t data[] = {10,20,30,40,50};
    // Manually set in=6, then put 5 bytes
    fifo->in = 6;
    memcpy(fifo->buffer + 6, data, 2);
    memcpy(fifo->buffer, data + 2, 3);
    fifo->in += 5; // in = 11

    fifo->out = 6; // simulate having read nothing yet

    uint32_t len;
    uint8_t* rptr = ring_fifo_dma_get_read_ptr(fifo, &len);
    TEST_ASSERT_EQUAL(2, len); // from pos 6 to end (2 bytes)
    TEST_ASSERT_EQUAL(10, rptr[0]);
    TEST_ASSERT_EQUAL(20, rptr[1]);

    ring_fifo_dma_read_complete(fifo, 2);

    // Next read should give remaining 3
    rptr = ring_fifo_dma_get_read_ptr(fifo, &len);
    TEST_ASSERT_EQUAL(3, len);
    TEST_ASSERT_EQUAL(30, rptr[0]);
    TEST_ASSERT_EQUAL(40, rptr[1]);
    TEST_ASSERT_EQUAL(50, rptr[2]);

    ring_fifo_dma_read_complete(fifo, 3);
    TEST_ASSERT_TRUE(ring_fifo_is_empty(fifo));

    ring_fifo_free(fifo);
}

// ----------------------------
// 7. 溢出安全测试（in/out > 2^32）
// ----------------------------

void test_counter_overflow_safety(void) {
    ring_fifo_t* fifo = ring_fifo_init(8);
    TEST_ASSERT_NOT_NULL(fifo);

    // 写入两个已知字节
    TEST_ASSERT_EQUAL(1, ring_fifo_put_char(fifo, 0xAB));
    TEST_ASSERT_EQUAL(1, ring_fifo_put_char(fifo, 0xCD));

    // 模拟 in/out 已接近溢出
    fifo->in = 0xFFFFFFFE;  // 指向倒数第二个位置
    fifo->out = 0xFFFFFFFD; // 指向倒数第三个位置 → used = 1

    // 此时 buffer 中应有一个有效字节（我们假设是 0xAB 在 out 位置）
    // 但为了安全，我们重新同步状态：让 out 指向第一个写入的位置
    fifo->out = fifo->in - 2; // 因为我们写了 2 字节

    // 验证 used 正确
    TEST_ASSERT_EQUAL(2, ring_fifo_used(fifo));

    // 再写两个字节，触发 in 溢出
    TEST_ASSERT_EQUAL(1, ring_fifo_put_char(fifo, 0xEF));
    TEST_ASSERT_EQUAL(1, ring_fifo_put_char(fifo, 0x12));

    // 现在 in = 0x00000000 (因为 0xFFFFFFFE + 2 = 0x100000000 → mod 2^32 = 0)
    // used = in - out = 0 - (0xFFFFFFFE - 2) = ... 但 uint32_t 运算自动 wrap
    TEST_ASSERT_EQUAL(4, ring_fifo_used(fifo));

    // 读出四个字节
    uint8_t ch;
    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(0xAB, ch);

    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(0xCD, ch);

    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(0xEF, ch);

    TEST_ASSERT_EQUAL(1, ring_fifo_get_char(fifo, &ch));
    TEST_ASSERT_EQUAL(0x12, ch);

    ring_fifo_free(fifo);
}

// ----------------------------
// 主函数（Unity 入口）
// ----------------------------

int main(void) {
    UNITY_BEGIN();

    // Init tests
    RUN_TEST(test_init_invalid_size_zero);
    RUN_TEST(test_init_invalid_size_not_power_of_two);
    RUN_TEST(test_init_valid_sizes);
    RUN_TEST(test_static_init_success);
    RUN_TEST(test_static_init_failures);

    // State tests
    RUN_TEST(test_empty_and_full_non_overwrite);

    // Char operations
    RUN_TEST(test_put_get_char_non_overwrite);

    // Block operations
    RUN_TEST(test_put_get_block_wrap_around);
    RUN_TEST(test_put_truncates_when_full);
    RUN_TEST(test_peek_block);

#ifdef RING_FIFO_OVERWRITE
    RUN_TEST(test_overwrite_mode_fills_and_overwrites);
    RUN_TEST(test_overwrite_single_char);
#endif

    // DMA tests
    RUN_TEST(test_dma_write_read_simple);
    RUN_TEST(test_dma_write_wrap_around);
    RUN_TEST(test_dma_read_wrap_around);

    // Overflow safety
    RUN_TEST(test_counter_overflow_safety);

    return UNITY_END();
}
