# IoT 智能监控上位机

基于 Qt 6 / Qt 5 开发的 WiFi 透传上位机，支持实时监控传感器数据并控制板载器件。

---

## 功能概览

| 功能 | 说明 |
|------|------|
| WiFi 连接 | 通过 TCP Socket 连接 ESP8266/ESP32 WiFi 模块 |
| 传感器监控 | 温度 / 湿度 / 大气压 / CO₂ 浓度实时显示 |
| LED 控制 | 4 路 LED 开关，状态双向同步 |
| 继电器控制 | 2 路继电器开关，可控强电负载 |
| 蜂鸣器控制 | 1 路蜂鸣器开关 |
| 通信日志 | 实时显示收发报文（TX/RX 分色） |
| 告警指示 | 温度 > 45°C、CO₂ > 1000 ppm、湿度越界时红色告警 |
| 心跳保活 | 30 秒自动发一次 query，5 秒定时轮询状态 |

---

## 项目结构

```
IoT_Monitor.pro          Qt 项目文件
src/
  main.cpp               程序入口
  mainwindow.h/cpp       主窗口
  wificonnection.h/cpp   TCP WiFi 连接管理
  deviceprotocol.h/cpp   JSON 通信协议解析 / 构建
  sensorwidget.h/cpp     传感器仪表盘展示
  controlwidget.h/cpp    设备控制按钮面板
  logwidget.h/cpp        通信日志组件
resources/
  resources.qrc          Qt 资源文件
```

---

## 编译要求

- Qt 5.12+ 或 Qt 6.x
- 模块：`core gui network widgets`
- 编译器：MSVC 2019+ 或 MinGW 8+

### 编译步骤

```bash
cd "E:/Learning/DEMO/Totel Demo/网页平台/02-上位机"
qmake IoT_Monitor.pro
make          # Linux/Mac
# 或 Windows：
nmake         # MSVC
mingw32-make  # MinGW
```

---

## 通信协议

### 上位机 → 设备（JSON over TCP，每条以 `\n` 结尾）

```json
// 主动查询全量状态
{"cmd":"query"}

// 控制 LED（id: 1-4，val: 0/1）
{"cmd":"set","dev":"led","id":1,"val":1}

// 控制继电器（id: 1-2，val: 0/1）
{"cmd":"set","dev":"relay","id":1,"val":0}

// 控制蜂鸣器（val: 0/1）
{"cmd":"set","dev":"buzzer","val":1}
```

### 设备 → 上位机（状态上报）

```json
{
  "type":     "status",
  "temp":     25.3,
  "humi":     60.1,
  "pressure": 101.3,
  "co2":      412.0,
  "led":      [1, 0, 0, 0],
  "relay":    [0, 0],
  "buzzer":   0
}
```

---

## 固件端参考（ESP8266/ESP32 Arduino）

```cpp
// WiFiServer 监听端口 8080
WiFiServer server(8080);

void handleClient(WiFiClient &client) {
  if (client.available()) {
    String line = client.readStringUntil('\n');
    line.trim();
    DynamicJsonDocument doc(256);
    deserializeJson(doc, line);
    
    const char* cmd = doc["cmd"];
    if (strcmp(cmd, "query") == 0) {
      sendStatus(client);   // 发送全量状态 JSON
    } else if (strcmp(cmd, "set") == 0) {
      const char* dev = doc["dev"];
      int id  = doc["id"]  | 0;
      int val = doc["val"] | 0;
      if (strcmp(dev, "led") == 0)    setLed(id, val);
      if (strcmp(dev, "relay") == 0)  setRelay(id, val);
      if (strcmp(dev, "buzzer") == 0) setBuzzer(val);
      sendStatus(client);   // 响应最新状态
    }
  }
}

void sendStatus(WiFiClient &client) {
  DynamicJsonDocument resp(512);
  resp["type"]     = "status";
  resp["temp"]     = readTemp();
  resp["humi"]     = readHumi();
  resp["pressure"] = readPressure();
  resp["co2"]      = readCO2();
  resp["led"]      = JsonArray{led1, led2, led3, led4};
  resp["relay"]    = JsonArray{relay1, relay2};
  resp["buzzer"]   = buzzerState;
  serializeJson(resp, client);
  client.print('\n');
}
```

---

## 告警阈值

| 参数 | 告警条件 |
|------|---------|
| 温度 | > 45 °C |
| 湿度 | > 90 % 或 < 20 % |
| CO₂  | > 1000 ppm |

---

## 许可

MIT License
