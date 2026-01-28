# BQ27441-G1

[BQ27441-G1](https://www.ti.com/product/BQ27441-G1) 是一款单节锂离子电池电量计 IC，可提供精确的电池状态监测，包括荷电状态 (SoC)、剩余容量、健康状态 (SoH) 和其他关键参数。该组件为嵌入式系统中的 BQ27441-G1 提供了驱动实现，支持通过 I2C 接口与主机控制器进行通信。

除了基本功能外，该组件还包含一个工具 [sample-data-app](tools/sample-data-app)，可用于实时监测电池状态并以 CSV 格式打印数据。

## 使用示例

### 基础初始化

```c
#define I2C_MASTER_SCL_IO          GPIO_NUM_1         /*!< I2C 主机时钟引脚 */
#define I2C_MASTER_SDA_IO          GPIO_NUM_2         /*!< I2C 主机数据引脚 */

static i2c_bus_handle_t i2c_bus = NULL;
static bq27441_handle_t bq27441 = NULL;

// 1. 初始化 I2C 总线
i2c_config_t conf = {
    .mode = I2C_MODE_MASTER,
    .sda_io_num = I2C_MASTER_SDA_IO,
    .sda_pullup_en = GPIO_PULLUP_ENABLE,
    .scl_io_num = I2C_MASTER_SCL_IO,
    .scl_pullup_en = GPIO_PULLUP_ENABLE,
    .master.clk_speed = 400 * 1000,
};
i2c_bus = i2c_bus_create(I2C_NUM_0, &conf);

// 2. 使用默认配置创建 BQ27441 句柄
bq27441_config_t bq27441_cfg = {
    .i2c_bus = i2c_bus,
    .params = NULL, // 使用默认参数
};
bq27441 = bq27441_create(&bq27441_cfg);

// 3. 读取数据
uint16_t voltage = bq27441_get_voltage(bq27441);
uint16_t soc = bq27441_get_state_of_charge(bq27441);
ESP_LOGI("TAG", "电压: %d mV, SoC: %d %%", voltage, soc);
```

### 自定义电池配置

要为特定电池容量配置电量计，请在初始化期间提供 `params` 结构体。驱动程序将自动更新设备数据存储器中的设计容量和设计能量。

```c
// 定义电池参数
// 示例：3000mAh 电池（标称电压 3.7V）
bq27441_config_params_t params = {
    .design_cap = 3000,          // 设计容量 (mAh)
    .design_energy = 3000 * 3.7, // 设计能量 (mWh) (容量 * 电压)
    .full_charge_cap = 3000,     // 满充容量 (通常与设计容量相同)
};

bq27441_config_t bq27441_cfg = {
    .i2c_bus = i2c_bus,
    .params = &params, // 传入参数
};

// 如果需要，驱动程序将自动执行 解锁 -> 更新配置 -> 重新加锁 流程
bq27441 = bq27441_create(&bq27441_cfg);

if (bq27441 != NULL) {
    ESP_LOGI("TAG", "BQ27441 初始化完成（自定义容量）");
}
```

## 功能特性

- **测量**：电压、平均电流、SoC、剩余容量、满充容量、温度。
- **配置**：支持更新设计容量和设计能量。
- **保护**：I2C 通信错误处理。
