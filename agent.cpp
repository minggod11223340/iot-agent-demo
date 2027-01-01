// IoT 环境监测 Agent Demo（C++17，零第三方依赖）
// 模拟 STM32 串口 JSON 数据 -> 工具调用 -> 阈值判断/报警建议 -> 日志。
// 编译运行：g++ -std=c++17 agent.cpp -o agent && ./agent
// 接真实硬件时把 read_sensor() 换成串口读取一行 JSON 再解析即可。
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

// 一帧传感器数据（与 STM32 串口输出的 JSON 字段对应）
struct SensorData {
    double temp_c;    // 温度（℃）
    double humidity;  // 湿度（%）
    int smoke_ppm;    // 烟雾浓度（ppm）
};

// ---- 工具层（对应 Agent 的 Tool Calling）----

// 工具1：感知。模拟 STM32 上报一帧数据。
// 真实版：从串口读一行 JSON，如 {"temp_c":31.6,"humidity":80.6,"smoke_ppm":180}，解析后填入结构体。
SensorData read_sensor() {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> temp_dist(24.0, 38.0);
    std::uniform_real_distribution<double> hum_dist(40.0, 85.0);
    std::uniform_int_distribution<int> smoke_dist(50, 900);
    auto round1 = [](double v) { return std::round(v * 10.0) / 10.0; };
    return {round1(temp_dist(rng)), round1(hum_dist(rng)), smoke_dist(rng)};
}

// 工具2：判断。逐项比对阈值，返回报警列表（空列表表示正常）。
std::vector<std::string> check_thresholds(const SensorData& d) {
    std::vector<std::string> alarms;
    std::ostringstream oss;
    if (d.temp_c >= 35.0) {
        oss.str(""); oss << "温度过高 " << std::fixed << std::setprecision(1) << d.temp_c << "℃";
        alarms.push_back(oss.str());
    }
    if (d.humidity >= 80.0) {
        oss.str(""); oss << "湿度过高 " << std::fixed << std::setprecision(1) << d.humidity << "%";
        alarms.push_back(oss.str());
    }
    if (d.smoke_ppm >= 600) {
        alarms.push_back("烟雾超标 " + std::to_string(d.smoke_ppm) + "ppm");
    }
    return alarms;
}

// 工具3：决策。烟雾优先级最高，其次一般预警，正常则继续监测。
std::string suggest_action(const std::vector<std::string>& alarms) {
    for (const auto& a : alarms) {
        if (a.find("烟雾") != std::string::npos) {
            return "立即报警：蜂鸣器鸣叫 + 推送通知 + 检查火源";
        }
    }
    if (!alarms.empty()) {
        return "预警：开启风扇/除湿，持续观察 5 分钟";
    }
    return "环境正常，继续监测";
}

// 当前时间字符串（ISO 格式，精确到秒）
std::string now_iso() {
    auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&t), "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

// 把一轮结果拼成 JSON 字符串（手写拼接，零依赖）
std::string to_json(const SensorData& d, const std::vector<std::string>& alarms,
                    const std::string& action, bool pretty) {
    std::ostringstream oss;
    std::string nl = pretty ? "\n" : "";
    std::string in1 = pretty ? "  " : "";
    std::string in2 = pretty ? "    " : "";
    oss << "{" << nl;
    oss << in1 << "\"time\": \"" << now_iso() << "\"," << nl;
    oss << in1 << "\"data\": {" << nl;
    oss << in2 << "\"temp_c\": " << std::fixed << std::setprecision(1) << d.temp_c << "," << nl;
    oss << in2 << "\"humidity\": " << std::fixed << std::setprecision(1) << d.humidity << "," << nl;
    oss << in2 << "\"smoke_ppm\": " << d.smoke_ppm << nl;
    oss << in1 << "}," << nl;
    oss << in1 << "\"alarms\": [";
    for (size_t i = 0; i < alarms.size(); ++i) {
        if (i) oss << ", ";
        oss << "\"" << alarms[i] << "\"";
    }
    oss << "]," << nl;
    oss << in1 << "\"action\": \"" << action << "\"" << nl;
    oss << "}";
    return oss.str();
}

// 工具4：记录。把一轮结果追加写入 agent_log.jsonl（一行一条，便于后续分析）。
void log_event(const SensorData& d, const std::vector<std::string>& alarms,
               const std::string& action) {
    std::ofstream f("agent_log.jsonl", std::ios::app);
    f << to_json(d, alarms, action, false) << "\n";
}

// ---- Agent 主循环：感知 -> 判断 -> 决策 -> 记录 ----
void run_once() {
    SensorData data = read_sensor();                    // 感知
    auto alarms = check_thresholds(data);               // 判断
    std::string action = suggest_action(alarms);        // 决策
    log_event(data, alarms, action);                    // 记录
    std::cout << to_json(data, alarms, action, true) << "\n";
}

int main() {
    for (int i = 0; i < 3; ++i) {
        run_once();
    }
    return 0;
}
