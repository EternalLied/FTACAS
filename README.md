# FTACAS

FTACAS 是基于 [TACOS](https://github.com/astra-sim/tacos) 扩展的拓扑感知集合通信算法合成器，面向分布式机器学习与高性能计算中的集合通信性能分析。

输入网络拓扑、集合通信类型和数据规模后，FTACAS 在时间扩展网络（Time-Expanded Network，TEN）上执行事件驱动的链路—数据块匹配与路由调度，输出集合通信估计时间、算法带宽和平均链路利用率。当前工程重点支持设备直连、多交换机中转（Switch-Transit）、AllGather、AllToAll 以及多轮随机化搜索。

## 核心特性

- **两类集合通信**：支持 AllGather 和 AllToAll，并可分别采用直接邻居匹配和逐跳贪心路由策略。
- **统一物理拓扑建模**：在同一有向图中描述 Device 与 Switch 节点，支持设备直连、设备—交换机以及交换机—交换机链路。
- **多交换机中转**：根据物理图计算设备间可达性和路由，调度时预留沿途链路与交换机端口资源。
- **交换机转发模型**：支持 Store-and-Forward 与 Cut-Through，并可配置交换机复制能力及输入、输出并发上限。
- **异构与并行链路**：每条物理链路可独立设置带宽和延迟；同一节点对之间的多条并行链路分别进行资源占用统计。
- **多轮随机化搜索**：重复执行合成过程并保留最短集合通信时间对应的调度结果，可在中断后输出当前最佳结果。
- **命令行与 C++ API**：既可直接运行内置实验场景，也可将 `tacos` 库嵌入其他 C++17 工程。

## 工作流程

```mermaid
flowchart TD
    T["网络拓扑 Topology<br/>物理链路、交换机、带宽与延迟"]
    C["集合通信 Collective<br/>AllGather / AllToAll"]
    S["数据块大小 Chunk Size"]

    T --> I["初始化 TEN<br/>标记数据块初始位置"]
    C --> I
    S --> I
    I --> E["事件队列取出下一时间点"]
    E --> A["处理到达事件<br/>更新数据块位置与目标条件"]
    A --> D{"所有目标条件已满足？"}
    D -- "是" --> O["输出性能指标<br/>Collective Time<br/>Algorithm Bandwidth<br/>Link Utilization"]
    D -- "否" --> M["链路—数据块匹配<br/>路由选择与资源检查"]
    M --> R["预留物理链路与交换机端口<br/>记录新的数据块到达事件"]
    R --> E
```

集合通信被表示为一组数据块（chunk）。每个数据块具有源 NPU 和一个或多个目标 NPU；合成器根据数据块当前位置、路由传输时间、物理链路占用情况和交换机并发约束安排传输，直到所有目标条件得到满足。

## 环境要求

- CMake 3.26 或更高版本
- 支持 C++17 的编译器：GCC、Clang 或 MSVC
- Linux、macOS 或 Windows
- 启用测试时需要网络连接，CMake 会通过 `FetchContent` 获取 GoogleTest

工程默认启用编译警告即错误（`CMAKE_COMPILE_WARNING_AS_ERROR=ON`）。

## 构建

### 通用 CMake 命令

```bash
git clone https://github.com/EternalLied/tacos.git FTACAS
cd FTACAS

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --config Release --parallel
```

主要构建目标如下：

| CMake 目标 | 输出 | 说明 |
|---|---|---|
| `tacos` | `build/lib` 下的静态库 | 拓扑、集合通信与合成器库 |
| `tacos_exec` | `build/bin` 下的 `tacos` 可执行文件 | 命令行实验入口 |

单配置生成器通常生成 `build/bin/tacos`；Visual Studio 等多配置生成器通常生成 `build/bin/Release/tacos.exe`。

### 兼容脚本

Linux/macOS 也可使用仓库中的 Bash 脚本：

```bash
chmod +x tacos.sh
./tacos.sh configure
./tacos.sh build
```

`./tacos.sh configure --with-tests` 会启用 Debug 配置和测试。脚本还提供 `run`、`test` 与 `clean` 子命令；其中 `run` 使用 `build/bin/Release/tacos` 路径，单配置构建可直接运行 `build/bin/tacos`。

## 命令行使用

```text
tacos [topology] [collective] [data_size] [multi|enable] [rounds]
```

以下示例使用单配置生成器的可执行文件路径；Windows 多配置构建可替换为 `./build/bin/Release/tacos.exe`。

```bash
# 默认场景：mesh2d + alltoall + 1024 MiB
./build/bin/tacos

# 4×4 Mesh 上的 1 GiB AllToAll
./build/bin/tacos mesh2d alltoall 1GB

# 8 节点单交换机拓扑上的 64 MiB AllGather
./build/bin/tacos switch_clique allgather 64MB

# 执行 100 轮随机化合成并保留最佳结果
./build/bin/tacos DGX2_2 allgather 12MB multi 100
```

### 参数说明

| 参数 | 可选值 | 默认值 | 说明 |
|---|---|---|---|
| `topology` | 见下文“内置拓扑” | `mesh2d` | 拓扑名称，区分大小写 |
| `collective` | `allgather`、`alltoall` | `alltoall` | 集合通信类型 |
| `data_size` | 正数，可带 `B`、`KB`、`MB`、`GB` 后缀 | `1024 MiB` | 每个 NPU 的输出缓冲区总大小 |
| `multi` 或 `enable` | 可选 | 关闭 | 启用多轮随机化合成 |
| `rounds` | 正整数 | `10` | 多轮模式的最大执行轮数 |

数据量单位采用二进制换算：`1KB = 1024 B`、`1MB = 1024 KiB`、`1GB = 1024 MiB`。CLI 当前将 `collectivesCount` 固定为 1，并按下式确定数据块大小：

```text
chunkSize = data_size / npusCount
```

多轮模式下可按 `Ctrl+C` 请求中断；程序会在当前轮结束后汇总已完成轮次、失败轮次、最佳轮次及对应指标。

## 内置拓扑

命令行拓扑由 `src/topology_factory.cpp` 中的 `createTopology(...)` 注册和构造。

| 拓扑名称 | NPU 数 | 场景说明 |
|---|---:|---|
| `mesh2d` | 16 | 4×4 二维 Mesh，链路为 50 GiB/s、0.5 μs |
| `switch_clique` | 8 | 单交换机全连接场景，采用 Cut-Through |
| `DGX1` | 8 | DGX1 TE-CCL 设备直连拓扑 |
| `DGX2_2` | 32 | 双机箱 DGX2，机箱内 NVSwitch、机箱间设备直连 |
| `DGX2_2_A` | 32 | 双机箱 DGX2，使用单个共享 IB 交换机连接机箱 |
| `DGX2_2_B` | 32 | 双机箱 DGX2，使用双 IB 交换机及多条并行互联链路 |
| `NDv2_2` | 16 | 双机箱 NDv2，包含机箱内异构直连和中心交换机 |
| `NDv2_4` | 32 | 四机箱 NDv2，包含机箱内异构直连和中心交换机 |
| `AMD_2` | 32 | 双机箱 AMD MI250，包含设备直连和多级交换机 |

这些场景的尺寸、带宽、延迟和交换机参数目前由工厂函数固定。需要调整实验配置时，可修改对应构造函数或 `src/topology_factory.cpp` 中的注册项。

## 输出指标

| 输出字段 | 单位 | 含义 |
|---|---|---|
| `Time to solve` | ms | 合成器求解所需的实际运行时间 |
| `Collective Time` | μs | 合成调度完成集合通信的估计时间 |
| `Algorithm bandwidth` | GiB/s | 根据每个 NPU 的输出数据量与集合通信估计时间计算 |
| `Average link utilization` | % | 物理链路平均忙碌时间占比，统计时排除交换机—交换机链路 |
| `Best collective time` | μs | 多轮模式下的最短集合通信估计时间 |
| `Total/Average synthesis time` | ms | 多轮模式下的总求解耗时与平均每轮耗时 |

程序还会输出 NPU 和交换机数量、Device-to-Device、Device-to-Switch、Switch-to-Device、Switch-to-Switch 链路数量，以及数据块数量和单个数据块大小。

## C++ API

下面的示例构造 4×4 Mesh 并执行一次 AllGather 合成：

```cpp
#include <cstdint>
#include <iostream>
#include <tacos/collective/all_gather.h>
#include <tacos/synthesizer/synthesizer.h>
#include <tacos/topology/mesh_2d.h>

int main() {
    auto topology = tacos::Mesh2D(4, 4, 50.0, 0.5);
    topology.finalizeReachability_();

    const auto npusCount = topology.npusCount();
    const auto collective = tacos::AllGather(npusCount);

    constexpr int64_t outputBufferSize = int64_t{1024} << 20;  // 1 GiB
    const auto chunkSize = outputBufferSize / npusCount;

    auto synthesizer = tacos::Synthesizer();
    const auto collectiveTime = synthesizer.solve(topology, collective, chunkSize);

    std::cout << "Collective Time: " << collectiveTime << " us\n";
    std::cout << "Average link utilization: "
              << synthesizer.calculateLinkUtilization(topology) << "%\n";
}
```

主要接口约定：

- 链路带宽单位为 GiB/s，链路延迟和 `solve(...)` 返回值单位为 μs。
- `chunkSize` 与输出缓冲区大小单位为字节。
- `AllGather(npusCount, collectivesCount)` 创建 `npusCount × collectivesCount` 个数据块，每个数据块需要到达全部 NPU。
- `AllToAll(npusCount, collectivesCount)` 创建 `npusCount² × collectivesCount` 个数据块，每个数据块只有一个目标 NPU。
- 手动构造或修改物理拓扑后，调用 `finalizeReachability_()` 更新设备间可达性。
- `Synthesizer::solveMultiRound(...)` 提供多轮搜索，并通过 `MultiRoundResult` 返回最佳合成器、最佳时间、最佳轮次及统计信息。

## 扩展拓扑

新的物理拓扑可直接使用 `Topology` 提供的接口构建：

1. 使用 `setNpusCount_(...)` 设置设备数量。
2. 使用 `addPhysLink(...)` 添加有向物理链路；双向连接需要分别添加两个方向。
3. 使用 `addSwitch(...)` 添加交换机，并配置复制能力、输入/输出并发上限和转发模式。
4. 通过 `deviceNode(...)` 与 `switchNode(...)` 获取物理图节点编号。
5. 完成建图后调用 `finalizeReachability_()`。
6. 如需从 CLI 使用，在 `src/topology_factory.cpp` 中注册名称，并将新增源文件加入 `src/CMakeLists.txt`。

两种交换机转发模式的建模方式如下：

| 模式 | 建模方式 |
|---|---|
| `STORE_AND_FORWARD` | 存储转发，逐段累计链路延迟和传输时延 |
| `CUT_THROUGH` | 直通转发，按流水传输和瓶颈链路计算路径时延 |

## 测试

使用 CMake 构建并运行回归测试：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

上述命令使用 Release 配置，适合耗时较长的大型拓扑回归用例。

也可使用兼容脚本：

```bash
./tacos.sh configure --with-tests
./tacos.sh build
./tacos.sh test
```

测试位于 `tests/`，覆盖 Mesh2D、异构 Mesh2D、Hypercube3D、Torus3D、事件队列以及 AllGather、AllToAll 的数据块定义和典型调度结果。C++ 代码格式由 `.clang-format` 定义，可运行 `./utils/run_clang_format.sh` 统一格式化。

## 目录结构

```text
FTACAS/
├── include/tacos/              # 对外 C++ 头文件
│   ├── collective/             # Collective、AllGather、AllToAll
│   ├── event_queue/            # 事件队列与计时器
│   ├── synthesizer/            # 合成器与时间扩展网络
│   └── topology/               # 拓扑基类和具体拓扑
├── src/
│   ├── collective/             # 集合通信模式实现
│   ├── event_queue/            # 事件驱动时间管理
│   ├── synthesizer/            # 匹配、路由、资源预留与多轮搜索
│   ├── topology/               # 物理拓扑实现
│   ├── main.cpp                # CLI、参数解析与指标输出
│   └── topology_factory.cpp    # 内置拓扑注册
├── tests/                      # GoogleTest 回归测试
├── docs/                       # 项目架构资料
├── results/                    # 实验数据、结果样例与绘图脚本
└── CMakeLists.txt              # 构建入口
```

`results/plot_figure.py` 用于生成 TECCL 与 FTACAS 的对比图，默认读取 `results/data.xlsx`，依赖 pandas、NumPy、Matplotlib 及 Excel 读取引擎。

## 贡献与问题反馈

可在 [GitHub Issues](https://github.com/EternalLied/tacos/issues) 中报告问题或讨论功能建议。提交代码前请完成构建和回归测试，并遵循现有 C++ 格式与目录结构。

## 许可证与引用

本工程采用 [MIT License](LICENSE)。FTACAS 基于 TACOS 开发，TACOS 原始论文为：

> William Won, Midhilesh Elavazhagan, Sudarshan Srinivasan, Swati Gupta, and Tushar Krishna. **TACOS: Topology-Aware Collective Algorithm Synthesizer for Distributed Machine Learning.** MICRO 2024.

论文 DOI：[10.1109/MICRO61859.2024.00068](https://doi.org/10.1109/MICRO61859.2024.00068)。完整引用信息见 [CITATION.cff](CITATION.cff)。
