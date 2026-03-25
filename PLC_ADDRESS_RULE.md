# PLC 通信地址规则说明

本仓库中的 PLC 设备通信地址统一使用 6 字节格式。

## 地址结构

推荐使用如下 6 字节地址格式：

`[system_id][device_type][group_id][reserved0][reserved1][device_id]`

各字段含义如下：

- `system_id`：光伏汇流系统编号，从 `0x01` 开始。
- `device_type`：设备类型编号。
  - `0x01` = 汇流板
  - `0x02` = 光伏适配器
- `group_id`：同一套系统内的汇流分组编号。当前单汇流板场景统一使用 `0x00`。
- `reserved0`：预留字段，当前固定为 `0x00`。
- `reserved1`：预留字段，当前固定为 `0x00`。
- `device_id`：设备序号。
  - 对于汇流板，从 `0x01` 开始
  - 对于适配器，从 `0x01` 开始

## 本仓库当前默认配置

代码中已经内置了一套可直接使用的默认地址方案，对应：

- `system_id = 0x01`

### 汇流板地址

`huiliuV3.0` 当前默认本机 PLC 地址为：

- `01 01 00 00 00 01`

其含义为：

- 系统 1
- 设备类型为汇流板
- 分组号 0
- 预留位 0
- 预留位 0
- 汇流板编号 1

### 适配器地址表

`huiliuV3.0` 中内置的默认适配器地址表为：

1. `01 02 00 00 00 01`
2. `01 02 00 00 00 02`
3. `01 02 00 00 00 03`
4. `01 02 00 00 00 04`
5. `01 02 00 00 00 05`
6. `01 02 00 00 00 06`
7. `01 02 00 00 00 07`
8. `01 02 00 00 00 08`

### 适配器固件默认地址

`MPPTV4.1` 当前默认地址设置为：

- `01 02 00 00 00 01`

即表示：系统 1 下的 1 号适配器。

如果要烧录第 2 到第 8 个适配器，只需要修改最后一个字节即可。

## 多套系统扩展规则

当系统数量增加时，只需要为每一套汇流系统分配不同的 `system_id`。

例如：

- 第 2 套系统的汇流板：`02 01 00 00 00 01`
- 第 2 套系统的 1 号适配器：`02 02 00 00 00 01`
- 第 2 套系统的 8 号适配器：`02 02 00 00 00 08`
- 第 8 套系统的汇流板：`08 01 00 00 00 01`

## 需要修改的位置

### 适配器固件地址

文件：

- `MPPTV4.1/Func/PLC645/PLC_645.h`

需要修改的宏：

- `PLC_MANUAL_ADDRESS_BYTE0`
- `PLC_MANUAL_ADDRESS_BYTE1`
- `PLC_MANUAL_ADDRESS_BYTE2`
- `PLC_MANUAL_ADDRESS_BYTE3`
- `PLC_MANUAL_ADDRESS_BYTE4`
- `PLC_MANUAL_ADDRESS_BYTE5`

### 汇流板本机地址

文件：

- `huiliuV3.0/Func/PLC645/PLC_645.h`

需要修改的宏：

- `PLC_LOCAL_ADDRESS_BYTE0`
- `PLC_LOCAL_ADDRESS_BYTE1`
- `PLC_LOCAL_ADDRESS_BYTE2`
- `PLC_LOCAL_ADDRESS_BYTE3`
- `PLC_LOCAL_ADDRESS_BYTE4`
- `PLC_LOCAL_ADDRESS_BYTE5`

### 汇流板中的适配器地址表

文件：

- `huiliuV3.0/Func/PLC645/PLC_645.h`

需要修改的宏：

- `PLC_MANUAL_SLAVE1_ADDR`
- `PLC_MANUAL_SLAVE2_ADDR`
- `PLC_MANUAL_SLAVE3_ADDR`
- `PLC_MANUAL_SLAVE4_ADDR`
- `PLC_MANUAL_SLAVE5_ADDR`
- `PLC_MANUAL_SLAVE6_ADDR`
- `PLC_MANUAL_SLAVE7_ADDR`
- `PLC_MANUAL_SLAVE8_ADDR`

## 当前手动烧录流程

1. 在 `MPPTV4.1/Func/PLC645/PLC_645.h` 中设置目标适配器地址。
2. 编译并烧录该适配器程序。
3. 按同样方式分别烧录 1 到 8 号适配器。
4. 在 `huiliuV3.0/Func/PLC645/PLC_645.h` 中设置汇流板本机地址和适配器地址表。
5. 编译并烧录汇流板程序。

## 说明

- 当前这套地址规则适合手动烧录和人工管理，简单且稳定。
- 如果后续一套系统中出现多块汇流板，可以继续使用 `group_id` 字段进行区分。
- 如果后续协议还要继续扩展，`reserved0` 和 `reserved1` 两个字节仍可继续使用。
