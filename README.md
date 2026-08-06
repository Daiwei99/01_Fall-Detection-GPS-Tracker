# 畜牧定位器项目实战总结（优化版）

> 本文以我完成定位器项目后的原始笔记为主，结合课程初始文档和原型文件重新整理。重点不是照抄课程代码，而是记录项目架构、模块实现、真实问题、改进方案和可复用经验。

## 1. 项目概述

该项目用于采集牲畜的定位与运动信息，并将数据上传到服务器，供后续健康状态分析。

定位器侧完成以下工作：

- 通过 DS3553 计步芯片累计运动步数。
- 通过 AT6558R GPS/北斗模块获取时间、经纬度等定位信息。
- 读取 STM32 的 96 位 UID，作为设备唯一标识。
- 将 UID、步数、时间和经纬度封装成 JSON。
- 优先通过 QS-100 NB-IoT 模块上传数据。
- NB-IoT 不可用时，可通过 LLCC68 LoRa 模块把数据发送给网关。
- 上传完成后关闭部分外设，并让 STM32 进入低功耗模式。

网关侧完成以下工作：

- 通过 LoRa 接收定位器数据。
- 通过 W5500 连接局域网中的 TCP 服务器。
- 将定位器数据转发给服务器。

### 1.1 项目数据流

```mermaid
flowchart LR
    Step["DS3553 计步模块"] --> MCU["STM32 定位器"]
    GPS["AT6558R GPS 模块"] --> MCU
    UID["STM32 UID"] --> MCU
    MCU --> JSON["定位数据 JSON"]
    JSON --> NB["QS-100 NB-IoT"]
    JSON --> LORA1["LLCC68 LoRa 发送"]
    LORA1 --> LORA2["网关 LoRa 接收"]
    LORA2 --> W5500["W5500 TCP 客户端"]
    NB --> Server["服务器"]
    W5500 --> Server
```

### 1.2 一次完整工作周期

1. 系统上电或从待机模式唤醒。
2. 恢复 GPS、NB-IoT 等外设供电或工作状态。
3. 获取设备 UID。
4. 读取计步值。
5. 等待一条有效的 GNRMC 定位数据。
6. 解析时间、经纬度和方向。
7. 将 UTC 时间转换为北京时间。
8. 生成 JSON 数据。
9. 优先尝试 NB-IoT 上传，失败后使用 LoRa 发送到网关。
10. 关闭通信连接并释放资源。
11. 配置 RTC 唤醒，系统进入低功耗。

---

## 2. 硬件组成

| 模块       | 型号          | 接口        | 作用                             |
| ---------- | ------------- | ----------- | -------------------------------- |
| 主控       | STM32F103C8T6 | -           | 数据采集、解析、通信与低功耗控制 |
| 计步       | DS3553        | I2C + CS    | 累计牲畜运动步数                 |
| 定位       | AT6558R-5N32  | UART        | 输出 NMEA 定位数据               |
| 蜂窝通信   | QS-100        | UART + WKUP | NB-IoT 联网和服务器上传          |
| 远距离无线 | LLCC68        | SPI + GPIO  | 定位器与 LoRa 网关通信           |
| 网关以太网 | W5500         | SPI         | 网关连接局域网 TCP 服务器        |
| 低功耗唤醒 | STM32 RTC     | RTC/Alarm   | 周期性唤醒定位器                 |

### 2.1 关于 LoRa 通信距离

课程资料中给出了市区约 3 km、郊区约 15 km 的参考值，但这不是固定指标。实际距离会受到以下因素影响：

- 发射功率、频率和扩频因子。
- 天线类型、增益和安装方向。
- 建筑遮挡、地形和电磁干扰。
- 数据速率、带宽、编码率和接收灵敏度。
- 当地无线电法规。

项目验收必须通过实际场地拉距测试，而不能只引用理论距离。

---

## 3. 软件分层

项目代码采用公共层、驱动层、接口层和应用层进行组织。

```mermaid
flowchart TB
    APP["App 应用层\n业务流程、数据聚合、上传和低功耗"]
    INT["Int/Inf 硬件接口层\nDS3553、GPS、QS100、LoRa、W5500"]
    DRV["Drv/HAL 驱动层\nUART、I2C、SPI、RTC、GPIO"]
    COM["Com 公共层\n日志、配置、时间、工具函数"]
    HW["硬件"]

    APP --> INT
    APP --> COM
    INT --> DRV
    INT --> COM
    DRV --> HW
```

### 3.1 各层职责

| 层级    | 应该负责                                             | 不应该负责                      |
| ------- | ---------------------------------------------------- | ------------------------------- |
| Com     | 日志、公共类型、配置、时间和无硬件业务含义的工具函数 | 直接实现具体设备业务            |
| Drv/HAL | UART、I2C、SPI、GPIO、RTC 等底层收发                 | 解析 GPS、拼 AT 指令、生成 JSON |
| Int/Inf | 把具体芯片能力封装成稳定接口                         | 决定整个项目工作流程            |
| App     | 组织定位、计步、上传、降级和低功耗流程               | 到处直接操作寄存器或 HAL 句柄   |

### 3.2 分层带来的实际收益

- `main.c` 只负责系统初始化和调用应用入口，不再堆放大量业务代码。
- 更换 GPS、LoRa 或联网模块时，主要修改接口层。
- 每个模块可以单独测试，出现故障时定位范围更小。
- 公共配置集中管理，IP、端口、缓冲区大小等参数不会散落在各文件中。

### 3.3 命名建议

原项目中同时出现了 `Int_`、`Inf_`、`Com_`、`App_` 等前缀。后续项目应统一规则，例如：

```text
Com_  公共组件
Drv_  MCU 或通用底层驱动
Dev_  具体器件封装
App_  应用业务
```

统一命名比具体使用哪个单词更重要。

---

## 4. 公共层

### 4.1 调试日志

原笔记中补充了带文件名和行号的调试宏。这是一个很实用的改进，因为普通 `printf` 很难定位日志来自哪个模块。

优化后的写法：

```c
#ifndef COM_DEBUG_H
#define COM_DEBUG_H

#include <stdio.h>
#include <string.h>

#define DEBUG_ENABLE 1

static inline const char *Com_FileName(const char *path)
{
    const char *name = path;

    for (const char *p = path; *p != '\0'; ++p) {
        if (*p == '/' || *p == '\\') {
            name = p + 1;
        }
    }
    return name;
}

#if DEBUG_ENABLE
#define LOGI(fmt, ...) \
    printf("[%s:%d] " fmt "\r\n", Com_FileName(__FILE__), __LINE__, ##__VA_ARGS__)
#else
#define LOGI(fmt, ...) ((void)0)
#endif

#endif
```

实战注意：

- 产品发布时统一关闭调试日志，避免影响时序和功耗。
- 中断中不要调用 `printf`。
- 高频路径不要逐字节打印，否则串口输出会成为系统瓶颈。
- 日志应区分 INFO、WARN、ERROR，关键错误应包含状态码。
- 不要打印 SIM 卡号、密钥、令牌等敏感信息。

### 4.2 延时函数

原项目封装了秒、毫秒和微秒延时。秒和毫秒延时可以基于 `HAL_Delay()`，但微秒延时使用空循环时存在以下问题：

- 编译优化级别改变后，循环耗时会变化。
- 中断会打断循环，使实际延时变长。
- 系统主频变化后必须重新校准。
- 代码只能近似延时，不能用于严格通信时序。

更可靠的方式是使用 DWT 周期计数器或硬件定时器。空循环只适合时序要求不严格的短延时。

### 4.3 公共配置

建议把以下内容集中放入配置文件：

- 服务器 IP 和端口。
- NB-IoT 最大重试次数和总超时。
- GPS、AT 响应和 JSON 缓冲区大小。
- LoRa 频率、带宽、扩频因子、编码率和发射功率。
- W5500 的 IP、MAC、网关和子网掩码。
- 采集周期、低功耗周期和调试开关。

配置项最好使用带单位的名称，例如：

```c
#define GPS_FIX_TIMEOUT_MS       120000U
#define NB_COMMAND_TIMEOUT_MS      5000U
#define LOCATION_PERIOD_SEC        3600U
```

---

## 5. DS3553 计步模块

### 5.1 实现流程

1. CubeMX 配置 I2C 和 CS 引脚。
2. 读取芯片 ID，确认硬件连接正常。
3. 读取并修改用户配置寄存器。
4. 关闭不需要的脉冲输出。
5. 设置计步算法。
6. 分别读取低、中、高三个步数寄存器。
7. 合成为 24 位步数。

### 5.2 I2C 地址

DS3553 的 7 位地址为 `0x27`。STM32 HAL 的 I2C API 通常要求传入左移一位后的地址：

```c
#define DS3553_I2C_ADDR (0x27U << 1)
```

调用 `HAL_I2C_Mem_Read()` 和 `HAL_I2C_Mem_Write()` 时都使用同一个设备地址，不需要在应用层分别维护读地址和写地址，读写位由控制器处理。

### 5.3 读取步数

```c
uint32_t Dev_DS3553_GetStepCount(void)
{
    uint8_t low = 0;
    uint8_t mid = 0;
    uint8_t high = 0;

    Dev_DS3553_ReadReg(DS3553_REG_STEP_CNT_L, &low);
    Dev_DS3553_ReadReg(DS3553_REG_STEP_CNT_M, &mid);
    Dev_DS3553_ReadReg(DS3553_REG_STEP_CNT_H, &high);

    return ((uint32_t)high << 16)
         | ((uint32_t)mid << 8)
         | (uint32_t)low;
}
```

显式转换为 `uint32_t` 能避免移位时的类型提升问题，也让代码意图更清楚。

### 5.4 项目经验

- 每次 I2C 操作都要检查 HAL 返回值。
- 初始化时读取芯片 ID，可以快速区分软件配置错误和硬件连接错误。
- CS 拉低后的等待时间、写操作完成后的等待时间应以芯片手册为准。
- 连续读取三个计步寄存器时要考虑数据是否可能在读取过程中进位；如果芯片支持连续多字节读取，应优先一次读完。
- 进入低功耗时需要明确计步器是否保持供电，否则步数可能清零。

---

## 6. AT6558R GPS 模块

### 6.1 模块特点

AT6558R 通过 UART 输出 NMEA 数据，支持 GPS、北斗等多种卫星系统。项目主要使用 GNRMC 数据获取：

- 定位是否有效。
- UTC 时间和日期。
- 纬度和南北方向。
- 经度和东西方向。
- 速度和航向。

示例：

```text
$GNRMC,070822.000,A,4006.81888,N,11621.89413,E,0.81,359.02,020624,,,A,V*02
```

### 6.2 发送 PCAS 配置命令

命令格式为：

```text
$命令内容*校验和\r\n

```

校验和是 `$` 与 `*` 之间所有字符逐字节异或的结果。

```c
static bool GPS_SendCommand(const char *body)
{
    uint8_t checksum = 0;
    char command[64];

    for (size_t i = 0; body[i] != '\0'; ++i) {
        checksum ^= (uint8_t)body[i];
    }

    int n = snprintf(command, sizeof(command),
                     "$%s*%02X\r\n", body, checksum);
    if (n <= 0 || (size_t)n >= sizeof(command)) {
        return false;
    }

    return HAL_UART_Transmit(&huart2,
                             (uint8_t *)command,
                             (uint16_t)n,
                             1000) == HAL_OK;
}

```

原始代码中曾使用 `%#x`，它可能生成 `0x2e` 形式，不符合常见 NMEA 命令格式。应使用 `%02X`，固定输出两位大写十六进制。

### 6.3 UART 接收

课程中使用 `HAL_UARTEx_ReceiveToIdle()` 接收变长数据。它适合学习和验证，但产品实现更推荐：

- DMA + Receive To Idle 中断方式持续接收。
- 使用环形缓冲区保存 UART 字节流。
- 按 `\r\n` 提取完整 NMEA 语句。
- 只在完整语句上进行校验和与字段解析。

不要依赖“一次 ReceiveToIdle 必然得到一整组 NMEA 数据”。UART 是字节流，一条语句可能被拆成多次接收，多条语句也可能一次到达。

#### 6.3.1 安全拼接

所有拼接操作必须检查剩余容量：

```c
static bool BufferAppend(uint8_t *dst,
                         size_t capacity,
                         size_t *used,
                         const uint8_t *src,
                         size_t length)
{
    if (dst == NULL || used == NULL || src == NULL) {
        return false;
    }
    if (*used > capacity || length > capacity - *used) {
        return false;
    }

    memcpy(dst + *used, src, length);
    *used += length;

    if (*used < capacity) {
        dst[*used] = '\0';
    }
    return true;
}

```

课程初始代码中存在一个明显风险：`gps_full_buff` 按 512 字节定义，却按 1024 字节清零。这会发生越界写。数组定义、清零长度和最大接收长度必须使用同一个容量宏。

### 6.4 RMC 数据解析

解析前必须完成以下检查：

1. 找到 `$GNRMC` 起始位置。
2. 确认语句以 `\r\n` 结束。
3. 校验 `*XX` 异或校验和。
4. 检查 RMC 状态字段是否为 `A`。
5. 检查 `sscanf()` 或字段拆分的返回数量。
6. 检查经纬度范围。

不应直接对可能为 `NULL` 的 `strstr()` 返回值调用 `sscanf()`。

### 6.5 经纬度转换

NMEA 经纬度格式不是普通小数角度：

```text
纬度 ddmm.mmmm
经度 dddmm.mmmm

```

转换公式：

```c
static double NmeaToDegree(double value)
{
    int degree = (int)(value / 100.0);
    double minute = value - degree * 100.0;
    return degree + minute / 60.0;
}

```

方向也必须处理：

- `N`、`E` 为正数。
- `S`、`W` 为负数。

只保存方向字符但不修正经纬度正负号，会给后端计算和地图显示增加出错风险。

### 6.6 UTC 转北京时间

GPS 输出 UTC 时间，北京时间为 UTC+8。原项目使用 `mktime()` 和 `localtime()` 完成日期跨天处理，思路是正确的，但要注意：

- `mktime()` 会把输入解释为“本地时间”，其行为受 C 库时区配置影响。
- 如果系统没有完整时区支持，应使用明确的 UTC 时间转换函数或自行进行日历进位。
- `struct tm` 使用前必须清零，并设置 `tm_isdst = 0`。
- STM32 读取 RTC 时间后通常还要读取日期，以正确解锁影子寄存器。

### 6.7 GPS 模块低功耗

项目通过 GPS 电源使能引脚控制模块供电：

- 进入低功耗：关闭 GPS 供电或使能。
- 退出低功耗：恢复供电，等待模块稳定后再收取数据。

冷启动、温启动和热启动的首次定位时间不同。完全断电虽然功耗低，但可能显著增加重新定位时间，实际项目需要在功耗和定位速度之间取舍。

---

## 7. 设备 UID 与 JSON 数据

### 7.1 UID

STM32F1 提供三个 32 位 UID 字。项目将它们格式化为 24 个十六进制字符：

```c
snprintf((char *)upload.uuid,
         sizeof(upload.uuid),
         "%08lX%08lX%08lX",
         HAL_GetUIDw2(),
         HAL_GetUIDw1(),
         HAL_GetUIDw0());

```

实战建议：

- 保留完整 96 位 UID，不要随意截断成 24 位二进制值。
- 明确 UID 字节顺序，设备端和服务端保持一致。
- UID 是设备标识，不应直接当作身份认证密钥。

### 7.2 数据结构

```c
typedef struct {
    char uuid[25];
    double longitude;
    double latitude;
    char datetime[20];
    uint32_t step_count;
    uint8_t payload[512];
    uint16_t payload_length;
} LocationUpload;

```

建议统一字段名和含义，避免同一项目中混用 `step`、`step_cnt`、`stepCount`。

### 7.3 cJSON

基本流程：

1. 创建 JSON 对象。
2. 添加字段。
3. 生成无格式字符串。
4. 检查长度后复制或直接发送。
5. 释放 JSON 字符串。
6. 删除 JSON 对象。

必须检查：

- `cJSON_CreateObject()` 是否返回 `NULL`。
- `cJSON_PrintUnformatted()` 是否返回 `NULL`。
- JSON 长度是否超过上传缓冲区。
- 复制后是否需要补 `\0`。
- 所有失败路径是否释放已申请的内存。

如果系统长期运行且频繁生成 JSON，应评估动态内存碎片。可以使用 `cJSON_PrintPreallocated()` 写入固定缓冲区，减少堆申请。

---

## 8. QS-100 NB-IoT 模块

### 8.1 通信流程

QS-100 通过 UART 接收 AT 指令。一次上传的主要状态为：

```mermaid
stateDiagram-v2
    [*] --> Wakeup
    Wakeup --> Reset
    Reset --> CheckNetwork
    CheckNetwork --> CreateSocket: 已附着网络
    CheckNetwork --> Failed: 超时/未附着
    CreateSocket --> ConnectServer
    ConnectServer --> SendData
    SendData --> WaitAck
    WaitAck --> CloseSocket: 成功
    WaitAck --> Retry: 失败/超时
    Retry --> SendData
    CloseSocket --> LowPower
    Failed --> LowPower
```

主要步骤：

1. 唤醒模块。
2. 软复位并等待启动信息。
3. 查询移动网络附着状态。
4. 创建 TCP Socket。
5. 连接服务器 IP 和端口。
6. 将业务数据编码为十六进制字符串。
7. 发送数据并确认模组发送结果。
8. 关闭 Socket。
9. 进入低功耗。

### 8.2 AT 响应不是一次到达

这是本项目很重要的实战经验：模组响应可能被拆成多次 UART 接收，因此必须持续拼接，直到出现：

- 预期成功标志。
- 明确错误标志。
- 总超时。
- 缓冲区满。

不能只依赖单次接收，也不能使用没有退出条件的 `while (1)`。

### 8.3 建议封装通用 AT 事务

原始实现为每条命令复制一整套“发送、清缓冲、循环接收、查找 OK/ERROR”的代码，重复多、容易产生不一致。应抽象为：

```c
typedef enum {
    AT_RESULT_OK,
    AT_RESULT_ERROR,
    AT_RESULT_TIMEOUT,
    AT_RESULT_OVERFLOW,
    AT_RESULT_IO_ERROR
} AtResult;

AtResult AT_Execute(const char *command,
                    const char *success_token,
                    const char *error_token,
                    uint32_t total_timeout_ms,
                    char *response,
                    size_t response_capacity);

```

每个业务函数只负责：

- 生成命令。
- 指定成功与失败关键字。
- 解析响应字段。
- 返回明确状态码。

### 8.4 必须补齐的保护

- 拼接前检查 `iot_full_buff` 剩余空间。
- 设置一条命令的总超时，而不是每次接收都重新获得完整超时时间。
- 解析 `+NSOCR:` 前检查指针不为 `NULL`、字段长度合法。
- `snprintf()` 替代无边界的 `sprintf()`。
- 重试使用退避延时，避免在无网络时连续轰炸模组。
- 区分命令响应与异步 URC，例如掉线、网络状态变化和服务端下行消息。
- 所有失败路径尝试关闭已创建的 Socket。

### 8.5 TCP 与 UDP 的正确理解

原笔记中用“UDP 快但不安全，TCP 慢但安全”进行区分，便于入门，但实际项目应理解为：

- TCP 提供面向连接、可靠、有序的字节流传输，但不等于数据经过加密。
- UDP 提供无连接的数据报传输，不保证送达、顺序和去重。
- TCP 的“可靠”只保证传输层，不代表服务器业务已经处理数据。
- 如果需要安全通信，还要使用 TLS、鉴权和防重放机制。

### 8.6 发送确认

模组返回 `OK` 通常只说明 AT 指令被接受或数据交给了协议栈，不一定说明服务端业务已保存成功。

更完整的业务确认应包含：

- 设备 ID。
- 消息序号。
- 采集时间。
- 服务端 ACK。
- 重传与去重策略。

---

## 9. LLCC68 LoRa 模块

### 9.1 驱动移植

项目使用 LLCC68 官方/第三方驱动，并补齐以下平台接口：

- SPI 初始化、反初始化和读写。
- CS 控制。
- RESET 控制。
- BUSY 引脚读取。
- 毫秒延时。
- 调试输出。
- 收发完成、CRC 错误和超时回调。

平台适配层的价值是让上层驱动不直接依赖具体 HAL 实现。

### 9.2 SPI 读写

一次事务的 CS 必须完整包围命令发送和数据接收：

```c
uint8_t LoRa_SpiWriteRead(uint8_t *tx,
                          uint32_t tx_len,
                          uint8_t *rx,
                          uint32_t rx_len)
{
    HAL_GPIO_WritePin(LoRa_CS_GPIO_Port, LoRa_CS_Pin, GPIO_PIN_RESET);

    HAL_StatusTypeDef status = HAL_OK;
    if (tx_len > 0) {
        status = HAL_SPI_Transmit(&hspi1, tx, tx_len, 1000);
    }
    if (status == HAL_OK && rx_len > 0) {
        status = HAL_SPI_Receive(&hspi1, rx, rx_len, 1000);
    }

    HAL_GPIO_WritePin(LoRa_CS_GPIO_Port, LoRa_CS_Pin, GPIO_PIN_SET);
    return status == HAL_OK ? 0U : 1U;
}

```

### 9.3 收发模式

- 发送前切换 RF 前端到 TX 模式。
- 配置 TX 相关中断并清除旧状态。
- 发送完成或失败后重新进入 RX 模式。
- 接收时处理 RX_DONE、CRC_ERR 和 TIMEOUT。

### 9.4 分片问题

原项目在 JSON 大于 255 字节时直接按 255 字节分片发送，但没有添加分片头。接收端无法可靠判断：

- 这是谁的数据。
- 一共有多少片。
- 当前是第几片。
- 是否丢片、乱序或重复。
- 多个设备同时发送时片段属于哪个设备。

建议为每片增加协议头：

```c
typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint8_t version;
    uint32_t device_id;
    uint16_t message_id;
    uint8_t fragment_index;
    uint8_t fragment_count;
    uint8_t payload_length;
    uint16_t crc16;
} LoRaFrameHeader;

```

网关只有在收到完整分片并校验通过后，才向服务器转发完整消息。

还应避免直接修改 `upload_data.dataLen` 作为循环剩余长度，否则发送结束后原始消息长度丢失。应使用独立的 `remaining` 和 `offset` 变量。

### 9.5 LoRa 可靠性

LoRa 物理层不自动保证业务数据可靠送达。项目中至少需要考虑：

- CRC 校验。
- 消息序号。
- ACK 与超时重传。
- 最大重试次数。
- 重复消息去重。
- 频段、发射功率和空中占用时间限制。
- 多设备冲突和退避。

---

## 10. W5500 网关模块

### 10.1 初始化

主要步骤：

1. 硬件复位 W5500。
2. 注册 SPI、CS 和临界区回调。
3. 配置 MAC、IP、网关和子网掩码。
4. 创建 TCP Socket。
5. 连接服务器。
6. 转发 LoRa 数据。

### 10.2 Socket 状态机

```text
SOCK_CLOSED      -> 创建 Socket
SOCK_INIT        -> connect 服务器
SOCK_ESTABLISHED -> 允许发送数据
SOCK_CLOSE_WAIT  -> close 后重新连接

```

这比“每次发送都无条件创建、连接、关闭”更适合持续运行的网关。

### 10.3 项目中需要补强的地方

- 创建和连接循环需要总超时，不能永久阻塞。
- `send()` 返回值可能小于请求长度，需要循环发送剩余数据。
- 必须处理负数错误码。
- 服务器断开后要关闭 Socket 并重新进入连接状态机。
- 静态 IP 必须避免局域网地址冲突。
- MAC 地址不能在多台设备上重复。
- 实际产品最好支持 DHCP、DNS、心跳和重连。

安全发送示意：

```c
static bool W5500_SendAll(uint8_t sn,
                          const uint8_t *data,
                          uint16_t length)
{
    uint16_t offset = 0;

    while (offset < length) {
        int32_t sent = send(sn,
                            (uint8_t *)data + offset,
                            length - offset);
        if (sent <= 0) {
            return false;
        }
        offset += (uint16_t)sent;
    }
    return true;
}

```

---

## 11. 低功耗设计

项目在发送一次数据后让 GPS、NB-IoT 和 STM32 进入低功耗，计步模块继续累计步数。

### 11.1 进入低功耗的顺序

1. 确认数据发送流程结束。
2. 关闭 Socket 或保存可恢复状态。
3. 让 GPS 进入低功耗或断电。
4. 让 QS-100 进入低功耗。
5. 清理 UART、SPI 等可能影响功耗的外设状态。
6. 配置 RTC 唤醒源。
7. 清除待机和唤醒标志。
8. STM32 最后进入 Standby。

### 11.2 Standby 的关键特性

STM32 从 Standby 唤醒后通常相当于重新复位启动，而不是从 `HAL_PWR_EnterSTANDBYMode()` 下一行继续执行。因此：

- 初始化流程必须支持每次唤醒后重新执行。
- 需要保留的数据应放入备份寄存器、外部存储器或持续供电器件。
- 应读取复位/待机标志，区分冷启动和低功耗唤醒。

### 11.3 RTC 设置问题

原始实现直接执行：

```c
alarm.AlarmTime.Seconds = rtc_time.Seconds + 20;

```

当当前秒数大于 39 时，结果会超过 59，闹钟时间无效或行为异常。更可靠的方案：

- 使用 RTC Wakeup Timer 设置相对唤醒时间。
- 或先把当前日期时间转换成时间戳，完成进位后再配置完整闹钟日期和时间。

此外，调用 `HAL_RTC_GetTime()` 后应按 HAL 要求读取日期，避免 RTC 影子寄存器保持锁定。

### 11.4 功耗验证

低功耗不能只通过日志判断，应实际测量：

- 正常工作电流。
- GPS 搜星期间电流。
- NB-IoT 附网和发送峰值电流。
- LoRa 发射电流。
- Standby 电流。
- 一个完整采集周期的平均电流。

还要检查调试器、LED、串口芯片、上拉电阻和外设漏电是否影响测量。

---

## 12. 后端/页面原型

课程讲解 BMPR 文件中包含一个基础登录页面原型，含账号、密码、注册和登录按钮。这部分只能说明系统预留了用户入口，尚未体现定位数据展示、设备管理或告警功能。

后续平台至少需要：

- 用户登录和权限控制。
- 设备列表与在线状态。
- 地图位置展示。
- 历史轨迹。
- 步数趋势和异常告警。
- 数据上报时间与电量信息。
- 设备绑定和解绑。

原型中的 `admin/admin` 只能用于界面占位，不能作为正式默认账号密码。

---

## 13. 本次代码复盘中发现的问题

| 问题                                            | 风险                       | 优化方向                       |
| ----------------------------------------------- | -------------------------- | ------------------------------ |
| GPS 完整缓冲区定义 512 字节，却按 1024 字节清零 | 内存越界、随机崩溃         | 容量统一使用一个宏             |
| GPS、QS100 响应拼接没有边界检查                 | 覆盖相邻内存               | 每次复制前检查剩余容量         |
| 多处 `while (1)` 等待模块响应                   | 模块异常时系统永久卡死     | 增加总超时和错误恢复           |
| `strstr()` 返回值未判空                         | 空指针访问                 | 判空后再解析                   |
| `sscanf()` 返回数量未检查                       | 使用未初始化字段           | 验证返回字段数                 |
| NMEA 命令使用 `%#x`                             | 校验和格式可能错误         | 使用 `%02X`                    |
| 未验证 NMEA 校验和                              | 可能使用损坏定位数据       | 解析前校验 `*XX`               |
| 经纬度未根据 S/W 取负值                         | 地图坐标错误               | 统一转为带符号十进制度         |
| RTC 秒数直接加周期                              | 超过 59 后闹钟错误         | 使用 Wakeup Timer 或规范化时间 |
| `mktime/localtime` 时区含义不明确               | 重复加 8 小时或日期错误    | 明确使用 UTC 转换策略          |
| cJSON 输出复制前未检查容量                      | JSON 缓冲区越界            | 使用预分配输出或长度检查       |
| LoRa 分片没有消息头                             | 无法处理丢片、乱序和多设备 | 设计分片协议和 CRC             |
| LoRa 发送时直接修改 `dataLen`                   | 原消息长度丢失             | 使用独立 offset/remaining      |
| LoRa 接收后写 `pData[*Size] = 0`                | 满缓冲区时越界             | 传入容量并预留终止符           |
| QS100 Socket 编号按固定下标解析                 | 响应变化时解析错误         | 用 `sscanf` 并检查返回值       |
| 大量 AT 逻辑复制粘贴                            | 修复容易遗漏、维护困难     | 抽象通用 AT 事务层             |
| W5500 `send()` 返回值未完整处理                 | 数据只发送一部分           | 循环发送并处理错误码           |
| 调试日志用于高频和中断路径                      | 阻塞系统、改变时序         | 日志分级、异步输出             |
| 微秒延时依赖空循环                              | 优化级别或中断导致误差     | 使用 DWT 或定时器              |
| 裸机串行流程耦合度高                            | 一个模块卡住拖死全系统     | 状态机或 FreeRTOS 并发改造     |

---

## 14. 开发流程总结

从本项目可以提炼出一套通用嵌入式项目流程。

### 14.1 需求拆分

- 明确设备输入、输出、采样周期、上传周期和功耗目标。
- 区分必须完成和可降级功能。
- 明确通信失败、定位失败和低电量时的行为。

### 14.2 硬件验证

- 先验证电源、时钟和引脚。
- 再验证 I2C、UART、SPI 等基础通信。
- 每个外设先读取芯片 ID 或最小状态信息。

### 14.3 单模块驱动

- DS3553：读 ID、配置寄存器、读取步数。
- GPS：发送配置、接收 NMEA、解析 RMC。
- QS100：AT 指令、附网、Socket 和上传。
- LoRa：移植接口、收发模式和数据帧。
- W5500：回调注册、网络参数和 Socket 状态机。

### 14.4 业务集成

- 先形成统一上传结构体。
- 再完成 JSON 编码。
- 先测试主通信链路，再测试降级链路。
- 最后加入低功耗，避免低功耗问题干扰前期功能调试。

### 14.5 故障注入

项目不能只测“正常路径”，还要主动制造异常：

- GPS 天线断开或室内无信号。
- SIM 卡异常、无网络和服务器不可达。
- LoRa 丢包、CRC 错误和接收超时。
- 网线拔出、IP 冲突和服务器主动断开。
- 缓冲区接近满载。
- 低功耗唤醒跨分钟、跨小时和跨天。

---

## 15. 下一版使用 FreeRTOS 的改造思路

原项目采用裸机串行执行。任何一步没有超时或未返回，后面的定位、上传和低功耗都会被阻塞。下一版可使用 FreeRTOS 将模块解耦。

```mermaid
flowchart LR
    Timer["周期唤醒/RTC"] --> Manager["采集管理任务"]
    Manager --> StepTask["计步任务"]
    Manager --> GpsTask["GPS 任务"]
    StepTask --> Queue["定位数据队列"]
    GpsTask --> Queue
    Queue --> EncodeTask["数据聚合/JSON 任务"]
    EncodeTask --> CommTask["通信状态机任务"]
    CommTask --> NB["NB-IoT"]
    CommTask --> LoRa["LoRa 备用链路"]
    CommTask --> PowerTask["低功耗管理任务"]
```

建议：

- GPS UART 使用 DMA + Idle 中断，ISR 只通知 GPS 任务。
- QS100 只有一个通信任务拥有 UART3，其他任务通过队列提交 AT 请求。
- 采集结果通过队列传给数据聚合任务，避免多个模块共同修改全局结构体。
- 通信任务内部使用状态机和超时，不要创建大量细碎任务。
- 低功耗管理任务等待采集、上传等事件全部完成后再休眠。
- 日志使用专用低优先级任务异步输出。
- 为每个任务监控栈高水位和心跳。

FreeRTOS 的价值不是让单核真正并行，而是让独立模块在等待硬件和网络时进入阻塞，CPU 可以继续处理其他任务，同时避免一个模块永久卡住整个系统。

---

## 16. 项目测试清单

### 16.1 计步模块

- [ ] 能稳定读取 DS3553 芯片 ID。
- [ ] 静止状态不会快速误计步。
- [ ] 不同运动强度下步数增长合理。
- [ ] 低功耗期间步数是否继续累计已确认。
- [ ] 三字节步数读取不存在进位不一致。

### 16.2 GPS

- [ ] PCAS 命令校验和正确。
- [ ] 能处理一条语句被拆成多次接收。
- [ ] 能处理一次接收包含多条语句。
- [ ] 无效定位 `V` 不会上报旧坐标。
- [ ] NMEA 校验失败的数据会被丢弃。
- [ ] N/S/E/W 方向转换正确。
- [ ] UTC+8 跨日、跨月、跨年正确。
- [ ] 无卫星时能够超时退出，而不是永久等待。

### 16.3 NB-IoT

- [ ] 无 SIM、无网络和弱信号均有明确状态码。
- [ ] 每条 AT 指令存在总超时。
- [ ] 响应缓冲区不会越界。
- [ ] 命令响应和异步 URC 可以区分。
- [ ] Socket 失败后会释放资源。
- [ ] 服务器 ACK 和重复消息去重逻辑已验证。

### 16.4 LoRa

- [ ] 定位器和网关的频率、带宽、扩频因子等参数一致。
- [ ] CRC 错误不会上传损坏数据。
- [ ] 分片可以处理乱序、丢失和重复。
- [ ] 多台设备同时发送不会混包。
- [ ] 实际场地完成距离和丢包率测试。

### 16.5 W5500

- [ ] IP、网关、掩码和 MAC 合法且不冲突。
- [ ] 网线断开后能够重连。
- [ ] 服务器关闭后能够恢复。
- [ ] 大数据能够处理部分发送。
- [ ] Socket 不会因错误路径泄漏。

### 16.6 低功耗

- [ ] Standby 唤醒原因可识别。
- [ ] RTC 跨分钟、跨小时、跨天唤醒正常。
- [ ] 外设唤醒时序正确。
- [ ] 实测休眠电流达到目标。
- [ ] 长时间循环唤醒和休眠不会死机。

---

## 17. 项目收获

这个项目覆盖了嵌入式开发中非常典型的一条完整链路：

- I2C 寄存器设备驱动。
- UART 变长数据接收和文本协议解析。
- NMEA 校验、经纬度和时间转换。
- AT 指令状态机和蜂窝网络通信。
- JSON 数据封装和内存管理。
- SPI 无线芯片驱动移植。
- LoRa 分片与网关转发。
- W5500 TCP Socket 编程。
- STM32 RTC 和低功耗模式。
- 从裸机串行流程向 RTOS 解耦架构演进。

我认为项目中最重要的收获不是记住某个芯片的 API，而是形成以下习惯：

1. 所有外部通信都必须有超时。
2. 所有缓冲区操作都必须检查容量。
3. 所有解析都必须验证输入和返回值。
4. 每个模块应有清晰的输入、输出和错误状态。
5. 正常路径完成后，还要测试断网、无信号、丢包和低功耗等异常路径。
6. 功能可以运行只是第一步，长期稳定、可恢复和可维护才是项目真正完成的标准。

---

## 18. 原始学习记录对应关系

| 原记录 | 主要内容                                         |
| ------ | ------------------------------------------------ |
| Day 1  | 公共延时、应用入口、DS3553 初始化与计步读取      |
| Day 2  | 调试日志、AT6558R、NMEA/PCAS、GPS 数据接收与解析 |
| Day 3  | UTC 时间、UID、cJSON、QS100 复位与附网           |
| Day 4  | QS100 Socket、数据发送、低功耗与业务整合         |
| Day 5  | LLCC68 LoRa 驱动移植、接口适配与接收             |
| Day 6  | W5500、TCP 客户端、网关转发与架构复盘            |

---

## 资料来源

- `定位器检测项目总结.md`：个人项目实战记录，作为本次优化的主稿。
- `尚硅谷嵌入式项目之畜牧定位器2.0.0.docx`：项目需求、硬件和课程初始实现。
- `定位器项目-课程内容讲解.bmpr`：登录页面原型。
