# 计算机网络课程作业 — Computer Networks Coursework

**计算机网络一班 · 程宣赫 · 2023202250**

本仓库包含大学四年级下学期《计算机网络》课程的全部开发任务和读书报告。

---

## 目录结构

```
.
├── README.md                          # 本文件
├── 开发任务一/                          # 开发任务一：UDP 接收端基础 ACK
├── 开发任务二/                          # 开发任务二：批量确认（Batch ACK）
├── 开发任务三/                          # 开发任务三：SACK / 拥塞窗口 / RACK 重传
├── 开发任务四/                          # 开发任务四：TCP 拥塞控制（慢启动 / 拥塞避免）
├── 开发任务五/                          # 开发任务五：智能拥塞控制（Cubic / Vegas / BBR）
│   └── cc-training/                   #   基于 sourdough 的 C++ 网络编程框架
└── 读书报告/                            # 课程读书报告
```

---

## 开发任务概览

### 开发任务一 — UDP 接收端基础 ACK

实现一个简单的 UDP 接收端，接收数据报并为每一个到达的报文回复 ACK。

**核心内容：**
- 创建 UDP Socket 并绑定本地端口
- 解析 `ContestMessage` 报文头部（含新增的 `message_type` 元数据字段）
- 为每个收到的数据报生成 ACK 并发送回源地址
- 使用 `setsockopt` 开启时间戳

**文件：**
- `contest_message.hh` — 报文头部结构定义（含 `message_type` 字段）
- `contest_message.cc` — 报文序列化/反序列化
- `receiver.cc` — UDP 接收端主程序

---

### 开发任务二 — 批量确认（Batch ACK）

在任务一的基础上，实现接收端每收到 **N 个报文**才回复一个 ACK，而非逐包确认。

**核心改进：**
- 引入 `received_count` 计数器与 `threshold` 阈值
- 当计数值达到阈值时才执行 `transform_into_ack()` 并发送
- 发送后重置计数器

---

### 开发任务三 — SACK / 拥塞窗口 / RACK 重传

实现更完善的 TCP 可靠传输机制。

**核心内容：**
- **发送端：**
  - 动态拥塞窗口 `the_window_size`，超时后窗口减半
  - `last_acked_num` 检测重复 ACK
  - 记录每个已发送数据包的序列号与发送时间（`map_sequence_time`）
- **接收端：**
  - `should_ack_num` 追踪期望收到的序列号
  - 乱序数据包序列号存入 `set<uint64_t>` 并生成 SACK 块
  - SACK 左右边界传递给发送端
- **发送端 RACK 重传：**
  - 遍历 `map_sequence_time` 中未被确认的序列号
  - 若发送时间早于参考时间超过阈值（1000ms），判定丢包并输出告警
  - 收到 ACK/SACK 后从 map 中清理已确认的序列号

**文件：**
- `receiver.cc` — 含 SACK 支持的接收端
- `controller.cc` — 发送端拥塞控制器

---

### 开发任务四 — TCP 拥塞控制（慢启动 / 拥塞避免）

实现标准的 TCP 拥塞控制算法，包括慢启动（Slow Start）和拥塞避免（Congestion Avoidance）。

**核心内容：**
- **状态机：** `SLOW_START` / `AVOID_CONGESTION` 两状态切换
- **慢启动：** 每收到 ACK，窗口大小 +1；当窗口达到门限值 `ssthresh` 时进入拥塞避免
- **拥塞避免：** 每个 RTT 窗口大小 +1（线性增长）
- **超时处理：** `ssthresh = cwnd / 2`（最小为 2），`cwnd = 1`，回退到慢启动
- **RTT 估计：**
  - `estimated_rtt = 0.875 × estimated_rtt + 0.125 × sample_rtt`（EWMA）
  - `dev_rtt = 0.75 × dev_rtt + 0.25 × |sample_rtt - estimated_rtt|`
  - `RTO = estimated_rtt + 4 × dev_rtt`
- **丢包检测：** 通过 `last_acked_num` 检测非连续 ACK，触发拥塞回退

---

### 开发任务五 — 智能拥塞控制（Cubic / Vegas / BBR）

实现三种现代拥塞控制算法的混合切换策略，基于开源 [sourdough](https://github.com/keithw/sourdough) 框架。

**三种算法：**

| 算法 | 特点 | 在本实现中的角色 |
|------|------|-----------------|
| **Cubic** | 三次函数探测窗口，激进利用带宽 | 默认/超时回退状态 |
| **Vegas** | 基于 RTT 变化检测拥塞，保守调速 | Cubic 稳定后进入 |
| **BBR** | 基于带宽-延迟积建模 | Vegas 长期稳定后进入 |

**状态切换逻辑：**

```
Cubic ──(RTT > 1.5× min_rtt)──► Vegas
Vegas ──(稳定计数 > 5 且 cwnd > 20)──► BBR
BBR   ──(RTT > 1.4× est_rtt 连续 ≥3 次)──► Cubic
Timeout ───────────────────────────► Cubic（窗口减半）
```

**核心指标：**
- `est_rtt` — EWMA 平滑 RTT 估计
- `min_rtt` — 路径最小 RTT
- `last_bandwidth` — 滑动窗口内最大带宽样本（包/ms）
- `cwnd` — 当前拥塞窗口（浮点，支持小数增长）

**框架结构（`cc-training/`）：**

| 目录 | 内容 |
|------|------|
| `src/` | 网络基础设施：Socket、Address、FileDescriptor、Timestamp、Poller |
| `datagrump/` | 竞赛实现：sender、receiver、controller、`cxh_2023202250.cc` |
| `examples/` | TCP 客户端/服务器示例 |

**构建方式：**
```bash
cd 开发任务五/cc-training
./autogen.sh
./configure
make
```

---

### 读书报告

课程要求的阅读报告（Word + PDF 格式）。

---

## 技术栈

- **语言：** C++ (C++11/14)
- **协议：** UDP / TCP
- **构建系统：** GNU Autotools (autoconf / automake)
- **框架：** 基于 [sourdough](https://github.com/keithw/sourdough) 的网络编程示例类库

---

## 任务演进路线

```
任务一: UDP 基础收发 + 报文格式定义
   │
任务二: 批量 ACK（减少 ACK 频率）
   │
任务三: SACK + 动态窗口 + RACK 重传
   │
任务四: 慢启动 + 拥塞避免 + RTO 计算（类 TCP Tahoe/Reno）
   │
任务五: Cubic / Vegas / BBR 混合拥塞控制（现代算法）
```

---

*Computer Networks · Fourth Semester · 2023-2024*
