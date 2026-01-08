#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t in;      // 写入位置（单调递增）
    uint32_t out;     // 读取位置（单调递增）
    uint32_t size;    // 缓冲区大小（必须是 2 的幂）
    uint8_t* buffer;  // 数据缓冲区
} ring_fifo_t;

#ifndef r_malloc
#define r_malloc malloc
#endif

#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif

// === 配置选项 ===
// #define RING_FIFO_OVERWRITE   // 取消注释以启用覆盖模式

// === 函数声明 ===
ring_fifo_t* ring_fifo_init(uint32_t size);        // size 必须是 2 的幂
// 静态初始化：用户传入结构体和缓冲区
int ring_fifo_init_static(ring_fifo_t* fifo, uint8_t* buffer, uint32_t size);

void         ring_fifo_free(ring_fifo_t* fifo);

int          ring_fifo_is_empty(const ring_fifo_t* fifo);
int          ring_fifo_is_full(const ring_fifo_t* fifo);   // 仅在非覆盖模式有意义

uint32_t     ring_fifo_used(const ring_fifo_t* fifo);      // 已用字节数
uint32_t     ring_fifo_free_space(const ring_fifo_t* fifo); // 剩余空间（非覆盖模式下最大可写）

// 单字节操作
uint32_t     ring_fifo_put_char(ring_fifo_t* fifo, uint8_t data);
uint32_t     ring_fifo_get_char(ring_fifo_t* fifo, uint8_t* ch);
uint32_t     ring_fifo_peek_char(const ring_fifo_t* fifo, uint8_t* ch);

// 多字节操作
uint32_t     ring_fifo_put(ring_fifo_t* fifo, const uint8_t* data, uint32_t len);
uint32_t     ring_fifo_get(ring_fifo_t* fifo, uint8_t* buf, uint32_t len);
uint32_t     ring_fifo_peek(const ring_fifo_t* fifo, uint8_t* buf, uint32_t len);

// ====== DMA 辅助接口 ======
// 获取可写入的连续内存段（用于 DMA 接收等）
void* ring_fifo_dma_get_write_ptr(ring_fifo_t* fifo, uint32_t* len);

// 通知：已通过 DMA 写入了 'written' 字节
void ring_fifo_dma_write_complete(ring_fifo_t* fifo, uint32_t written);

// 获取可读取的连续内存段（用于 DMA 发送等）
void* ring_fifo_dma_get_read_ptr(ring_fifo_t* fifo, uint32_t* len);

// 通知：已通过 DMA 读取了 'read' 字节
void ring_fifo_dma_read_complete(ring_fifo_t* fifo, uint32_t read);

#ifdef __cplusplus
}
#endif

#endif // RING_BUFFER_H
