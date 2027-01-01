# IoT 智能监测 Agent Demo

把 STM32 环境监测实训升级为 Agent 工具调用链路的最小可运行 Demo：传感器数据以 JSON 形式进入 Agent，Agent 依次调用阈值判断、分级决策、日志记录三个工具，输出报警建议。零第三方依赖，`python3 agent.py` 直接运行。

## 项目背景

STM32 环境监测系统（AHT10 温湿度 + AP3216C 光照采集、阈值报警、串口日志）只能在本地做阈值报警，数据没有进入上层智能决策。本项目在硬件采集链路之上加一层 Agent：把“读传感器、判阈值、定动作、记日志”封装成可调用工具，模拟大模型 Agent 的工具调用（Tool Calling）闭环，为后续接入串口实时数据、MQTT 上云和大模型自然语言告警解读预留接口。

这是一个学习型 Demo，重点是跑通感知—判断—决策—记录的完整链路，不追求生产级功能。

## 架构：感知 → 判断 → 决策 → 记录

```text
传感器 JSON 数据
      │
      ▼
感知 read_sensor()        读取一帧温湿度/烟雾数据（当前为模拟数据）
      │
      ▼
判断 check_thresholds()   温度 ≥35℃ / 湿度 ≥80% / 烟雾 ≥600ppm 逐项比对
      │
      ▼
决策 suggest_action()     烟雾超标→立即报警；其他超限→预警观察；正常→继续监测
      │
      ▼
记录 log_event()          时间、原始数据、报警列表、动作建议写入 agent_log.jsonl
```

主循环 `run_once()` 按上述顺序串联四个工具，默认连续运行 3 轮。

## 工具调用说明

| 工具 | 输入 | 输出 | 说明 |
|---|---|---|---|
| `read_sensor()` | 无 | `{"temp_c", "humidity", "smoke_ppm"}` | 感知层。当前随机模拟 STM32 上报，接真实硬件时替换为串口读取 |
| `check_thresholds(d)` | 一帧传感器数据 | 报警字符串列表 | 判断层。阈值写在函数内，可按场景改 |
| `suggest_action(alarms)` | 报警列表 | 动作建议字符串 | 决策层。烟雾优先级最高，其次一般预警 |
| `log_event(d, alarms, action)` | 数据、报警、动作 | 一条 JSON 记录 | 记录层。追加写入 `agent_log.jsonl`（一行一条，便于后续分析） |

每个工具都是独立函数、输入输出明确，后续可以把决策层换成大模型 API 调用：把传感器数据和工具清单交给模型，由模型决定调用哪个工具、给出自然语言解读，工具本身不用改。

## 运行方法

环境：Python 3，无需安装任何第三方包。

```bash
python3 agent.py
```

运行后在终端打印 3 轮 JSON 结果，并在当前目录生成 `agent_log.jsonl` 日志文件（已加入 `.gitignore`，不提交到仓库）。

## 示例输出

传感器数据为随机模拟，每次运行数值不同，下面是一次实际运行结果：

```json
{
  "time": "2027-01-01T17:07:23",
  "data": {
    "temp_c": 34.2,
    "humidity": 62.9,
    "smoke_ppm": 621
  },
  "alarms": [
    "烟雾超标 621ppm"
  ],
  "action": "立即报警：蜂鸣器鸣叫 + 推送通知 + 检查火源"
}
{
  "time": "2027-01-01T17:07:23",
  "data": {
    "temp_c": 28.3,
    "humidity": 41.9,
    "smoke_ppm": 391
  },
  "alarms": [],
  "action": "环境正常，继续监测"
}
{
  "time": "2027-01-01T17:07:23",
  "data": {
    "temp_c": 31.6,
    "humidity": 80.6,
    "smoke_ppm": 180
  },
  "alarms": [
    "湿度过高 80.6%"
  ],
  "action": "预警：开启风扇/除湿，持续观察 5 分钟"
}
```

## 接 STM32 串口（替换说明）

STM32 端按行输出 JSON，例如 `{"temp_c": 31.6, "humidity": 80.6, "smoke_ppm": 180}`。上位机安装 pyserial 后，把 `read_sensor()` 换成串口读取即可，其余工具不用改：

```python
import serial, json

ser = serial.Serial("COM3", 115200, timeout=2)  # 串口号按实际修改，Linux 下如 /dev/ttyUSB0

def read_sensor():
    line = ser.readline().decode("utf-8", errors="ignore").strip()
    return json.loads(line)
```

注意：真实传感器字段按硬件实际输出调整（如光照 `lux`），同时在 `check_thresholds()` 里增删对应阈值判断。

## 后续扩展方向

- 串口实时读取 + 连续监测循环（替换模拟数据）
- MQTT 上云，把报警事件推送到手机端
- 接入大模型 API，对报警做自然语言解读和处置建议
- 阈值改为配置文件，支持运行时调整

## 文件说明

- `agent.py`：全部实现，零依赖
- `agent_log.jsonl`：运行时生成的日志（不提交）
