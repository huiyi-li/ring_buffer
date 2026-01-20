# Ring Buffer Library

一个高效、线程安全的环形缓冲区(Ring Buffer)实现，使用C语言编写，支持多种操作模式和DMA接口。

## 目录

- [特性](#特性)
- [系统要求](#系统要求)
- [构建与安装](#构建与安装)
- [快速开始](#快速开始)
- [API文档](#api文档)
- [测试](#测试)
- [使用示例](#使用示例)
- [许可证](#许可证)

## 特性

- **高效实现**：使用位运算实现环形缓冲区，大小必须是2的幂
- **两种操作模式**：
  - 非覆盖模式：缓冲区满时拒绝写入
  - 覆盖模式：缓冲区满时自动覆盖最旧的数据
- **灵活的初始化方式**：支持动态分配和静态初始化
- **丰富的API**：支持单字节和多字节操作，包括查看(peek)功能
- **DMA支持**：提供DMA辅助接口，适用于嵌入式系统
- **线程安全**：计数器溢出安全设计，支持长时间运行
- **全面测试**：使用Unity测试框架，覆盖各种边界情况

## 系统要求

- C编译器，支持C99标准
- CMake 3.16或更高版本
- CTest（用于运行测试）

## 构建与安装

### 克隆仓库

```bash
git clone <repository-url>
cd ringbuffer
```

### 构建项目

```bash
# 创建构建目录
mkdir build
cd build

# 配置项目
cmake ..

# 构建
cmake --build .
```

### 运行测试

```bash
# 使用CTest运行所有测试
ctest --verbose

# 或者直接运行测试可执行文件
./ringbuffer_tests
```

### 安装

```bash
# 安装到系统目录（需要管理员权限）
cmake --install .

# 或安装到指定目录
cmake --install . --prefix /path/to/install
```

安装后，可以通过CMake的`find_package`来使用这个库：

```cmake
find_package(ringbuffer REQUIRED)
target_link_libraries(your_target ringbuffer::ringbuffer)
```

## 快速开始

### 基本使用

```c
#include "ring_buffer.h"
#include <stdio.h>

int main() {
    // 初始化一个大小为256的环形缓冲区
    ring_fifo_t* fifo = ring_fifo_init(256);
    if (!fifo) {
        printf("初始化失败\n");
        return -1;
    }

    // 写入数据
    const char* msg = "Hello, Ring Buffer!";
    ring_fifo_put(fifo, (const uint8_t*)msg, strlen(msg));

    // 读取数据
    uint8_t buffer[256];
    uint32_t len = ring_fifo_get(fifo, buffer, sizeof(buffer));

    // 输出读取的数据
    buffer[len] = '\0';
    printf("读取的数据: %s\n", buffer);

    // 清理资源
    ring_fifo_free(fifo);
    return 0;
}
```

### 静态初始化

```c
#include "ring_buffer.h"

// 定义缓冲区
#define BUFFER_SIZE 128
uint8_t buffer_data[BUFFER_SIZE];
ring_fifo_t fifo;

int main() {
    // 静态初始化
    if (ring_fifo_init_static(&fifo, buffer_data, BUFFER_SIZE) != 0) {
        // 初始化失败
        return -1;
    }

    // 使用fifo...

    // 注意：静态初始化不需要调用ring_fifo_free
    return 0;
}
```

## API文档

### 初始化与清理

#### `ring_fifo_init`
```c
ring_fifo_t* ring_fifo_init(uint32_t size);
```
动态初始化一个环形缓冲区。

**参数：**
- `size`: 缓冲区大小，必须是2的幂

**返回值：**
- 成功：返回指向`ring_fifo_t`结构的指针
- 失败：返回NULL（size无效或内存分配失败）

**示例：**
```c
ring_fifo_t* fifo = ring_fifo_init(1024);  // 创建1024字节的缓冲区
```

#### `ring_fifo_init_static`
```c
int ring_fifo_init_static(ring_fifo_t* fifo, uint8_t* buffer, uint32_t size);
```
使用用户提供的缓冲区静态初始化环形缓冲区。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `buffer`: 用户提供的缓冲区
- `size`: 缓冲区大小，必须是2的幂

**返回值：**
- 成功：返回0
- 失败：返回-1（参数无效）

**示例：**
```c
uint8_t buffer[256];
ring_fifo_t fifo;
if (ring_fifo_init_static(&fifo, buffer, 256) == 0) {
    // 初始化成功
}
```

#### `ring_fifo_free`
```c
void ring_fifo_free(ring_fifo_t* fifo);
```
释放动态初始化的环形缓冲区及其资源。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针

**注意：** 静态初始化的缓冲区不需要调用此函数。

### 状态查询

#### `ring_fifo_is_empty`
```c
int ring_fifo_is_empty(const ring_fifo_t* fifo);
```
检查缓冲区是否为空。

**返回值：**
- 1：缓冲区为空
- 0：缓冲区不为空

#### `ring_fifo_is_full`
```c
int ring_fifo_is_full(const ring_fifo_t* fifo);
```
检查缓冲区是否已满（仅在非覆盖模式下有意义）。

**返回值：**
- 1：缓冲区已满
- 0：缓冲区未满

#### `ring_fifo_used`
```c
uint32_t ring_fifo_used(const ring_fifo_t* fifo);
```
获取缓冲区中已使用的字节数。

**返回值：**
- 已使用的字节数

#### `ring_fifo_free_space`
```c
uint32_t ring_fifo_free_space(const ring_fifo_t* fifo);
```
获取缓冲区中剩余可用空间（非覆盖模式下最大可写字节数）。

**返回值：**
- 剩余可用字节数

### 单字节操作

#### `ring_fifo_put_char`
```c
uint32_t ring_fifo_put_char(ring_fifo_t* fifo, uint8_t data);
```
向缓冲区写入一个字节。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `data`: 要写入的数据

**返回值：**
- 成功：返回1
- 失败：返回0（缓冲区已满，仅在非覆盖模式下）

#### `ring_fifo_get_char`
```c
uint32_t ring_fifo_get_char(ring_fifo_t* fifo, uint8_t* ch);
```
从缓冲区读取一个字节。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `ch`: 指向用于存储读取数据的指针

**返回值：**
- 成功：返回1
- 失败：返回0（缓冲区为空）

#### `ring_fifo_peek_char`
```c
uint32_t ring_fifo_peek_char(const ring_fifo_t* fifo, uint8_t* ch);
```
查看缓冲区中的一个字节，但不移动读指针。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `ch`: 指向用于存储查看数据的指针

**返回值：**
- 成功：返回1
- 失败：返回0（缓冲区为空）

### 多字节操作

#### `ring_fifo_put`
```c
uint32_t ring_fifo_put(ring_fifo_t* fifo, const uint8_t* data, uint32_t len);
```
向缓冲区写入多个字节。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `data`: 指向要写入的数据的指针
- `len`: 要写入的字节数

**返回值：**
- 实际写入的字节数（在非覆盖模式下可能小于请求的len）

#### `ring_fifo_get`
```c
uint32_t ring_fifo_get(ring_fifo_t* fifo, uint8_t* buf, uint32_t len);
```
从缓冲区读取多个字节。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `buf`: 指向用于存储读取数据的缓冲区
- `len`: 请求读取的字节数

**返回值：**
- 实际读取的字节数（可能小于请求的len）

#### `ring_fifo_peek`
```c
uint32_t ring_fifo_peek(const ring_fifo_t* fifo, uint8_t* buf, uint32_t len);
```
查看缓冲区中的多个字节，但不移动读指针。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `buf`: 指向用于存储查看数据的缓冲区
- `len`: 请求查看的字节数

**返回值：**
- 实际查看的字节数（可能小于请求的len）

### DMA辅助接口

#### `ring_fifo_dma_get_write_ptr`
```c
void* ring_fifo_dma_get_write_ptr(ring_fifo_t* fifo, uint32_t* len);
```
获取可写入的连续内存段指针，用于DMA接收等场景。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `len`: 指向用于存储可写入长度的指针

**返回值：**
- 成功：返回指向可写入内存的指针
- 失败：返回NULL

#### `ring_fifo_dma_write_complete`
```c
void ring_fifo_dma_write_complete(ring_fifo_t* fifo, uint32_t written);
```
通知环形缓冲区已完成DMA写入。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `written`: 实际写入的字节数

#### `ring_fifo_dma_get_read_ptr`
```c
void* ring_fifo_dma_get_read_ptr(ring_fifo_t* fifo, uint32_t* len);
```
获取可读取的连续内存段指针，用于DMA发送等场景。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `len`: 指向用于存储可读取长度的指针

**返回值：**
- 成功：返回指向可读取内存的指针
- 失败：返回NULL

#### `ring_fifo_dma_read_complete`
```c
void ring_fifo_dma_read_complete(ring_fifo_t* fifo, uint32_t read);
```
通知环形缓冲区已完成DMA读取。

**参数：**
- `fifo`: 指向`ring_fifo_t`结构的指针
- `read`: 实际读取的字节数

## 测试

项目使用Unity测试框架进行单元测试。测试文件位于`test/test_ring_buffer.c`。

### 运行测试

```bash
# 构建测试
cd build
cmake --build .

# 运行所有测试
ctest --verbose

# 或者直接运行测试可执行文件
./ringbuffer_tests
```

### 测试覆盖

测试覆盖以下场景：

1. **初始化测试**
   - 无效大小（0或非2的幂）
   - 有效大小（1, 2, 4, 8, ...）
   - 静态初始化成功和失败情况

2. **状态查询测试**
   - 空/满状态检查
   - 已用/剩余空间计算

3. **单字节操作测试**
   - 写入/读取单个字节
   - 查看单个字节

4. **多字节操作测试**
   - 写入/读取多个字节
   - 环绕情况处理
   - 缓冲区满时的截断处理
   - 查看多个字节

5. **覆盖模式测试**
   - 覆盖模式下的填充和覆盖行为
   - 覆盖模式下的单字节操作

6. **DMA接口测试**
   - DMA写入和读取
   - DMA环绕情况处理

7. **溢出安全测试**
   - 计数器溢出时的行为

### 启用覆盖模式测试

要测试覆盖模式，需要在编译时定义`RING_FIFO_OVERWRITE`宏：

```bash
# 在CMake配置时添加编译选项
cmake -DRING_FIFO_OVERWRITE=ON ..
```

## 使用示例

### 示例1：基本数据流

```c
#include "ring_buffer.h"
#include <stdio.h>
#include <string.h>

void example_basic_flow() {
    // 初始化缓冲区
    ring_fifo_t* fifo = ring_fifo_init(256);

    // 写入数据
    const char* data = "This is a test message";
    ring_fifo_put(fifo, (const uint8_t*)data, strlen(data));

    // 读取数据
    uint8_t buffer[256];
    uint32_t len = ring_fifo_get(fifo, buffer, sizeof(buffer));
    buffer[len] = '\0';

    printf("读取: %s\n", buffer);

    // 清理
    ring_fifo_free(fifo);
}
```

### 示例2：生产者-消费者模型

```c
#include "ring_buffer.h"
#include <stdio.h>
#include <pthread.h>

ring_fifo_t* fifo;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void* producer(void* arg) {
    const char* msg = "Producer data";
    for (int i = 0; i < 10; i++) {
        pthread_mutex_lock(&mutex);
        ring_fifo_put(fifo, (const uint8_t*)msg, strlen(msg));
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void* consumer(void* arg) {
    uint8_t buffer[256];
    while (1) {
        pthread_mutex_lock(&mutex);
        uint32_t len = ring_fifo_get(fifo, buffer, sizeof(buffer));
        pthread_mutex_unlock(&mutex);

        if (len > 0) {
            buffer[len] = '\0';
            printf("消费者: %s\n", buffer);
        }
    }
    return NULL;
}

void example_producer_consumer() {
    fifo = ring_fifo_init(1024);

    pthread_t prod, cons;
    pthread_create(&prod, NULL, producer, NULL);
    pthread_create(&cons, NULL, consumer, NULL);

    pthread_join(prod, NULL);
    pthread_cancel(cons);

    ring_fifo_free(fifo);
}
```

### 示例3：DMA接收数据

```c
#include "ring_buffer.h"
#include <string.h>

// 假设这是DMA接收完成回调
void dma_rx_callback(uint8_t* data, uint32_t len) {
    static ring_fifo_t* rx_fifo = NULL;

    // 首次调用时初始化
    if (!rx_fifo) {
        rx_fifo = ring_fifo_init(2048);
    }

    // 获取写入指针
    uint32_t write_len;
    uint8_t* write_ptr = ring_fifo_dma_get_write_ptr(rx_fifo, &write_len);

    // 确保有足够空间
    if (write_len >= len) {
        memcpy(write_ptr, data, len);
        ring_fifo_dma_write_complete(rx_fifo, len);
    }
}

// 处理接收到的数据
void process_received_data() {
    static ring_fifo_t* rx_fifo = NULL;
    if (!rx_fifo) return;

    uint8_t buffer[256];
    uint32_t len = ring_fifo_get(rx_fifo, buffer, sizeof(buffer));

    if (len > 0) {
        // 处理接收到的数据
        process_data(buffer, len);
    }
}
```

## 许可证

本项目采用Apache 2.0许可证。详见LICENSE文件。
