#!/usr/bin/env python3
"""IoT 环境监测 Agent Demo
模拟 STM32 串口 JSON 数据 -> 工具调用 -> 阈值判断/报警建议 -> 日志。
无第三方依赖；接真实硬件时把 read_sensor() 换成 pyserial 读串口即可。
"""
import json, random, datetime

# ---- 工具层（对应 Agent 的 Tool Calling）----
def read_sensor():
    """模拟 STM32 上报：温度/湿度/烟雾。真实版: serial.readline() 解析 JSON。"""
    return {"temp_c": round(random.uniform(24, 38), 1),
            "humidity": round(random.uniform(40, 85), 1),
            "smoke_ppm": random.randint(50, 900)}

def check_thresholds(d):
    alarms = []
    if d["temp_c"] >= 35: alarms.append(f"温度过高 {d['temp_c']}℃")
    if d["humidity"] >= 80: alarms.append(f"湿度过高 {d['humidity']}%")
    if d["smoke_ppm"] >= 600: alarms.append(f"烟雾超标 {d['smoke_ppm']}ppm")
    return alarms

def suggest_action(alarms):
    if any("烟雾" in a for a in alarms):
        return "立即报警：蜂鸣器鸣叫 + 推送通知 + 检查火源"
    if alarms:
        return "预警：开启风扇/除湿，持续观察 5 分钟"
    return "环境正常，继续监测"

def log_event(d, alarms, action):
    rec = {"time": datetime.datetime.now().isoformat(timespec="seconds"),
           "data": d, "alarms": alarms, "action": action}
    with open("agent_log.jsonl", "a", encoding="utf-8") as f:
        f.write(json.dumps(rec, ensure_ascii=False) + "\n")
    return rec

# ---- Agent 主循环：感知 -> 判断 -> 决策 -> 记录 ----
def run_once():
    data = read_sensor()
    alarms = check_thresholds(data)
    action = suggest_action(alarms)
    rec = log_event(data, alarms, action)
    print(json.dumps(rec, ensure_ascii=False, indent=2))
    return rec

if __name__ == "__main__":
    for _ in range(3):
        run_once()
