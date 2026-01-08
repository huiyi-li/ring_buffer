#include "ring_buffer.h"
#include <string.h>
#include <stdlib.h>

// 辅助：获取 mask（size - 1）
static inline uint32_t mask(const ring_fifo_t* fifo) {
    return fifo->size - 1;
}

// 初始化：size 必须是 2 的幂
ring_fifo_t* ring_fifo_init(uint32_t size)
{
    if (size == 0 || (size & (size - 1)) != 0) {
        return NULL; // 非 2 的幂或为 0
    }

    ring_fifo_t* fifo = (ring_fifo_t*)r_malloc(sizeof(ring_fifo_t));
    if (!fifo) return NULL;

    fifo->buffer = (uint8_t*)r_malloc(size);
    if (!fifo->buffer) {
        free(fifo);
        return NULL;
    }

    fifo->in = 0;
    fifo->out = 0;
    fifo->size = size;
    return fifo;
}

int ring_fifo_init_static(ring_fifo_t* fifo, uint8_t* buffer, uint32_t size)
{
    if (!fifo || !buffer || size == 0 || (size & (size - 1)) != 0) {
        return -1; // 失败
    }

    fifo->in = 0;
    fifo->out = 0;
    fifo->size = size;
    fifo->buffer = buffer;
    return 0; // 成功
}

void ring_fifo_free(ring_fifo_t* fifo)
{
    if (fifo) {
        free(fifo->buffer);
        free(fifo);
    }
}

int ring_fifo_is_empty(const ring_fifo_t* fifo)
{
    if (!fifo) return 1;
    return (fifo->in == fifo->out);
}

int ring_fifo_is_full(const ring_fifo_t* fifo)
{
    if (!fifo) return 1;
    // 满：再写一个就等于 out（牺牲一个单元）
    return (((fifo->in + 1) & mask(fifo)) == (fifo->out & mask(fifo)));
}

uint32_t ring_fifo_used(const ring_fifo_t* fifo)
{
    if (!fifo) return 0;
    return (fifo->in - fifo->out) & mask(fifo); // uint32_t 自动处理 wrap
}

uint32_t ring_fifo_free_space(const ring_fifo_t* fifo)
{
    if (!fifo) return 0;
    // 最大容量为 size - 1（因牺牲一个单元区分空/满）
    return fifo->size - 1 - ring_fifo_used(fifo);
}

// ========== 单字节 ==========

uint32_t ring_fifo_put_char(ring_fifo_t* fifo, uint8_t data)
{
    if (!fifo) return 0;

#ifdef RING_FIFO_OVERWRITE
    // 覆盖模式：总是写入
    fifo->buffer[fifo->in & mask(fifo)] = data;
    fifo->in++;

    // 如果已满（in - out >= size），则推进 out
    if (fifo->in - fifo->out > fifo->size) {
        fifo->out = fifo->in - fifo->size; // 保持最多 size 字节
    }
    return 1;
#else
    // 非覆盖模式
    if (ring_fifo_is_full(fifo)) return 0;
    fifo->buffer[fifo->in & mask(fifo)] = data;
    fifo->in++;
    return 1;
#endif
}

uint32_t ring_fifo_get_char(ring_fifo_t* fifo, uint8_t* ch)
{
    if (!fifo || !ch || ring_fifo_is_empty(fifo)) return 0;
    *ch = fifo->buffer[fifo->out & mask(fifo)];
    fifo->out++;
    return 1;
}

uint32_t ring_fifo_peek_char(const ring_fifo_t* fifo, uint8_t* ch)
{
    if (!fifo || !ch || ring_fifo_is_empty(fifo)) return 0;
    *ch = fifo->buffer[fifo->out & mask(fifo)];
    return 1;
}

// ========== 多字节 ==========

uint32_t ring_fifo_put(ring_fifo_t* fifo, const uint8_t* data, uint32_t len)
{
    if (!fifo || !data || len == 0) return 0;

#ifdef RING_FIFO_OVERWRITE
    uint32_t written = 0;
    while (written < len) {
        fifo->buffer[fifo->in & mask(fifo)] = data[written];
        fifo->in++;
        written++;

        // 维护最多 fifo->size 字节（覆盖最旧）
        if (fifo->in - fifo->out > fifo->size) {
            fifo->out = fifo->in - fifo->size;
        }
    }
    return written;
#else
    // 非覆盖模式：先计算可写长度
    uint32_t space = ring_fifo_free_space(fifo);
    if (space == 0) return 0;
    len = min(len, space);

    uint32_t over_len = min(len, fifo->size - (fifo->in & mask(fifo)));
    memcpy(fifo->buffer + (fifo->in & mask(fifo)), data, over_len);
    memcpy(fifo->buffer, data + over_len, len - over_len);
    fifo->in += len;
    return len;
#endif
}

uint32_t ring_fifo_get(ring_fifo_t* fifo, uint8_t* buf, uint32_t len)
{
    if (!fifo || !buf || len == 0 || ring_fifo_is_empty(fifo)) return 0;
    uint32_t used = ring_fifo_used(fifo);
    len = min(len, used);

    uint32_t over_len = min(len, fifo->size - (fifo->out & mask(fifo)));
    memcpy(buf, fifo->buffer + (fifo->out & mask(fifo)), over_len);
    memcpy(buf + over_len, fifo->buffer, len - over_len);
    fifo->out += len;
    return len;
}

uint32_t ring_fifo_peek(const ring_fifo_t* fifo, uint8_t* buf, uint32_t len)
{
    if (!fifo || !buf || len == 0 || ring_fifo_is_empty(fifo)) return 0;
    uint32_t used = ring_fifo_used(fifo);
    len = min(len, used);

    uint32_t over_len = min(len, fifo->size - (fifo->out & mask(fifo)));
    memcpy(buf, fifo->buffer + (fifo->out & mask(fifo)), over_len);
    memcpy(buf + over_len, fifo->buffer, len - over_len);
    return len;
}

void* ring_fifo_dma_get_write_ptr(ring_fifo_t* fifo, uint32_t* len)
{
    if (!fifo || !len) {
        if (len) *len = 0;
        return NULL;
    }

    uint32_t write_pos = fifo->in & mask(fifo);
    uint32_t space_to_end = fifo->size - write_pos;

#ifdef RING_FIFO_OVERWRITE
    // 覆盖模式：允许写满整个 buffer，所以第一段最多到末尾
    *len = space_to_end; // 即使后面还有空间（头部），也不返回
#else
    // 非覆盖模式：计算实际可用空间，但不超过到末尾的长度
    uint32_t free_total = ring_fifo_free_space(fifo);
    *len = (free_total < space_to_end) ? free_total : space_to_end;
#endif

    if (*len == 0) {
        return NULL;
    }
    return fifo->buffer + write_pos;
}

void* ring_fifo_dma_get_read_ptr(ring_fifo_t* fifo, uint32_t* len)
{
    if (!fifo || !len) {
        if (len) *len = 0;
        return NULL;
    }

    uint32_t used = ring_fifo_used(fifo);
    if (used == 0) {
        *len = 0;
        return NULL;
    }

    uint32_t read_pos = fifo->out & mask(fifo);
    uint32_t space_to_end = fifo->size - read_pos;

    // 最多只能读到末尾，即使后面还有数据（在头部）
    *len = (used < space_to_end) ? used : space_to_end;

    return fifo->buffer + read_pos;
}

void ring_fifo_dma_write_complete(ring_fifo_t* fifo, uint32_t written)
{
    if (!fifo || written == 0) return;

#ifdef RING_FIFO_OVERWRITE
    fifo->in += written;
    // 确保不超出 size 范围（防止 out 被甩太远）
    if (fifo->in - fifo->out > fifo->size) {
        fifo->out = fifo->in - fifo->size;
    }
#else
    // 非覆盖模式：需确保 written <= free_space（由用户保证）
    fifo->in += written;
#endif
}

void ring_fifo_dma_read_complete(ring_fifo_t* fifo, uint32_t read)
{
    if (!fifo || read == 0) return;
    // 用户需保证 read <= used
    fifo->out += read;
}
