# MyAIAnalyze_SG_A2 工程架构与开发指南

> 本文件供 AI 助手与开发者快速了解工程架构、核心模块、数据流及构建约定。

## 1. 项目概述

本项目是美亚光电（Hefei Meyer）AI 物料分析仪（A2 / 杂粮分析仪）的嵌入式主控与 AI 推理程序，基于 **Qt5 (C++11)** 与 **OpenCV** 开发。
- **当前主目标平台**：移远 **SG560D (Quectel / Qualcomm SNPE DSP)**，通过宏 `QUECTEL` 控制；工程结构同时保留了 `NVIDIA`、`BITMAIN`、`ROCKCHIP` 等多平台适配代码。
- **主要功能**：通过 USB（或 UDP）高速采集多路相机（RGB + 红外）图像及上位机指令，调用深度学习模型（检测/分割/分类/实例分割）完成物料识别、品质分析与统计，并将识别结果/喷阀指令回传，同时支持模型与软件升级、图像导出、仿真调试等功能。

---

## 2. 目录结构

| 路径 | 说明 |
| :--- | :--- |
| `main.cpp` | 程序入口：初始化 Quectel 环境、UTF-8 编码、启动 `QCoreApplication` 与 `Master`（支持传入 `test` 参数进入本地跑图测试模式） |
| `master.h / .cpp` | 核心调度器：创建并管理各业务子线程、连接全局信号槽、启动定时器（日志大小监控、磁盘剩余空间检查、CPU 温度记录） |
| `myusbthread.h / .cpp` | **USB 通信线程**（`USB_TRANSFER` 默认启用）：基于 `libusb` 异步批量传输（VID `0x04b4` / PID `0x00f1`），收发图像、FPGA 坏点与控制指令，含 RLE 解压逻辑 |
| `myudpthread.h / .cpp` | **UDP 采集线程**（`UDP_TRANSFER` 备用）：多端口并发采集图像数据包与丢包重传 |
| `mybuffer.h / .cpp` | **双缓冲缓存类**（Ping-Pong）：分别缓存实时图像与 FPGA 坏点数据，完成行号校正与拼帧 |
| `mythread.h / .cpp` | **预测调度线程**（`MyPredictThread` / `g_predictThread`）：对齐多相机帧序号，准备完整图像帧后触发 `MyProcess` 推理 |
| `myprocess.h / .cpp` | **AI 推理与业务处理核心**：管理 `AI_Agent` 模型实例数组，按物料/场景分发推理（大米、糙米、碾米、稻谷、杂粮等），处理结果打包回传 |
| `myanalysis.h / .cpp` | **命令协议解析线程**：解析 44 字节 `0xA5 0x5A` 帧头协议，处理算法参数、模型切换/删除/标签查询、升级、仿真、统计查询等命令并回包 |
| `myoperate.h / .cpp` | **耗时文件操作线程**：保存原始图/标签图、U盘或本地升级模型/软件、图像格式转换与压缩导出、文件遍历 |
| `myparams.h / .cpp` | **全局参数与共享缓冲区**（`gParams` / `gBuffer`）：系统常量、通信协议枚举、物料/场景/模型枚举、算法参数持久化（`cnf.ini`） |
| `myflow.h / .cpp` | **全局通用工具类**（`gFlow`）：CRC16 校验、协议打包、日志记录、zip 压缩解压、标签读取、`nlohmann::json` 读取工具 |
| `ai_quectel/` | **Quectel/SNPE AI 引擎与业务后处理**（核心算法目录） |
| `ai/`、`ai_bt/`、`ai_rk/` | 其他 SOC 平台（NVIDIA / Bitmain / Rockchip）历史/兼容适配目录 |
| `3rdparty/` | 第三方库：`nlohmann/`（header-only JSON 库）、`qjson/`（旧版 Qt JSON 序列化） |
| `libs/` | 预编译库头文件与动态库（`libusb`、`decrypt`） |
| `jni/Android.mk` | Android NDK 构建配置（用于 SG560D Android 环境编译 `MyAIAnalyze`） |
| `MyAIAnalyze.pro` / `qtbuild.sh` | Qt qmake 工程文件与 Linux 多平台交叉编译/打包脚本 |

---

## 3. 核心架构与数据流

### 3.1 线程模型
`Master` 位于主线程，共拉起以下独立工作线程：
1. `MyUsbThread`（或 4 路 `MyUdpThread`）：底层 I/O 收发线程
2. `m_threadAnalysis` (`MyAnalysis`)：命令解析与回包线程
3. `m_threadBuffer` / `m_badDataThreadBuffer` (`MyBuffer`)：图像与坏点缓存线程
4. `g_predictThread` (`MyPredictThread`)：多相机图像帧同步与推理调度线程
5. `m_threadProcess` (`MyProcess`)：AI 模型推理与业务后处理线程
6. `m_threadOperate` (`MyOperate`)：磁盘 I/O、压缩、升级等后台操作线程

### 3.2 核心数据流
```text
[下位机/FPGA/上位机]
   │
   ├── 图像/坏点数据 ──► MyUsbThread ──► MyBuffer (Ping-Pong) ──► MyPredictThread
   │                                                                    │ (BlockingQueuedConnection)
   │                                                                    ▼
   │                                                               MyProcess
   │                                                          (调用 AI_Agent 推理
   │                                                           & ScreenCustom 后处理)
   │                                                                    │
   │                                                      ┌─────────────┴─────────────┐
   │                                                      ▼                           ▼
   │                                           回传识别/喷阀数据               Master ──► MyOperate
   │                                        (MyUsbThread::sltSendUsbData)    (存原图/标签图)
   │
   └── 控制指令 (0xA5 0x5A) ──► MyUsbThread ──► MyAnalysis
                                                    │
                                 ┌──────────────────┼──────────────────┐
                                 ▼                  ▼                  ▼
                            更新 gParams       通知 MyProcess      通知 MyOperate
                          & 直接命令回包    (切模型/删模型/阈值/仿真)  (升级/导出/查文件)
```

---

## 4. `ai_quectel/` AI 引擎分层

- **统一门面 (`AIAgent.h / .cpp`)**：`AI_Agent` 对 `MyProcess` 屏蔽底层模型差异，提供配置读取、模型创建、零拷贝输入指针获取 (`getInputPointer`)、推理 (`doInference`)、多类型输出获取 (`BOX` / `MAT` / `VECBOXMAT`) 以及各机型定制后处理接口。
- **深度学习模型层 (`AI/DL/`)**：基于高通 SNPE (`zdl/`) 封装，基类 `AIBase`，派生：
  - `Detection/`：`Detection`、`Detect_Quan`、`Detect_Quan_9out`
  - `Segmentation/`：`Segmentation`、`Seg_Reg`、`Seg_Quan`、`Reg`
  - `InstanceSeg/`、`Classification/`、`CustomModel/`
- **定制前后处理层**：
  - `AI/CustomProcess/`：大米 (`dami_cp`)、杂粮 (`zaliang_cp`)、茶果 (`chaguo_cp`)、分析仪 (`myfv_cp`) 通用后处理
  - `ScreenCustom/`：A2 (`myfva2`)、B1 (`myfvb1cm`)、大米/茶果等业务规则与分级逻辑
  - `inf/`：红外图像配准与处理 (`mFVKB_bottle`, `mFVKB_utils`)

---

## 5. 关键配置、宏开关与路径约定

### 5.1 常用编译宏
- **平台宏**：`QUECTEL`（当前在 `myparams.h` 中默认定义）、`NVIDIA`、`BITMAIN`、`ROCKCHIP`
- **通信方式**：`USB_TRANSFER`（当前默认开启），未定义时回退 `UDP_TRANSFER`
- **业务开关**：`PRODUCT_CROP`（杂粮需求宏，在 `MyAIAnalyze.pro` 中通过 `DEFINES += PRODUCT_CROP` 定义，**且 SG560D Android NDK 编译必须在 `jni/Android.mk` 的 `LOCAL_CFLAGS` 中添加 `-DPRODUCT_CROP`**）

### 5.2 运行时路径（`QUECTEL` 平台）
- 根目录 `HOME`：`/data/`
- 配置与模型目录 `CNF_DIR`：`/data/cnf/`
  - 配置文件：`cnf.ini`、板地址 `cnf.addr`、日志 `log.txt`
  - 模型子目录：`/data/cnf/Model<id>/`（存放模型文件、配置文件 `config.json` 或旧版 `labels` 文件）

### 5.3 模型索引、加载与调度规则
- **两套模型索引概念**：
  1. **模型包目录编号 (`gParams.struModeInfos.id`)**：对应 `/data/cnf/Model<id>/`，持久化在 `cnf.ini` 的 `currentModelId`。上位机下发 `CMD_MODEL_MODE (0x4105)` 时触发 `MyProcess::sltResetModel(index)`，将 `Model<index>/` 中对应文件拷贝到 `CNF_DIR` 根目录，更新 `struModeInfos.id` 后调用 `lookupModels()` 与 `_init()` 重载。
  2. **功能模型槽位数组 (`modes[MAX_MODEL]` / `m_quectel[MODEL_SUM]`)**：`MAX_MODEL = 20` 为数组预留上限，当前实际使用 `MODEL_TYPE` 枚举的 `MODEL_SUM = 12` 个功能槽位：`MODEL_FL`（分类）、`MODEL_FG`（分割）、`MODEL_ZGM`（蒸谷米）、`MODEL_BROWN`（糙米）、`MODEL_DG`（稻谷分类）、`MODEL_DG_VARIETY`（稻谷品种）、`MODEL_MILL` / `MODEL_MILL_FG`（碾米）、`MODEL_DARK`（暗米）、`MODEL_EDGEWHITE`（边白）、`MODEL_LESION`（病斑）、`MoDEL_CROP`（杂粮）。
- **加载流程**：`MyParams::lookupModels()` 扫描 `CNF_DIR`（命中模型文件后即 `break`，不再扫 `Model<id>`），按**文件名关键字**（如 `HYSBro`、`HYSSeg`、`ZGM`、`Crop` 等）映射写入 `modes[i].cfg`（模型文件）与 `modes[i].cnf`（配置文件）；随后 `MyProcess::_initQuectel()` 遍历 `0 ~ MODEL_SUM-1` 将所有配置齐全的模型一次性加载进内存 `m_quectel[i]`（`MODEL_DARK` 单独在 `_initInfra()` 中加载）。
- **推理调度**：推理阶段不依据 `struModeInfos.id`，而是由 `MyProcess::_inferQuectel()` 根据上位机下发的物料类型 `gParams.nMatType` 及场景 `gParams.nScene` / `gParams.nSceneType` 分发到对应 `_infer*()` 函数并调用固定的 `m_quectel[MODEL_*]` 槽位。

---

## 6. 业务约定补充区（可按需持续更新）

> 此处用于记录代码之外的隐性业务约定（如上下位机协议字段格式），修改后所有新对话会自动生效：
- **`config.json` 结构**：包含 `meta`、`labels`（键为 `"0"`, `"1"`, ...，值为 `{"chs": "...", "eng": "..."}`）、`ai` 等字段；读取工具已封装在 `MyFlow::getJsonValues`。
- **`CMD_MODEL_LABELS` 发送格式**：旧版 `labels` 文件及新版 `config.json` 转换后均采用 **`中文/英文`** 格式，各标签按编号（`"0"`, `"1"`, `"2"`... 数值升序）以**空格**分隔，例如：`开口/kk 闭口/bk 杂质/zz`，通过 `_writeData(CMD_MODEL_LABELS, str.toLocal8Bit())` 发送给上位机。

---

## 7. 硬件拓扑与已知排查避坑点

- **整机硬件拓扑**：`3 相机板 → 控制板 FPGA → 唯一 1 块 SG560D 核心板（USB 3.0 VID 0x04b4 / PID 0x00f1） + 1 块一体化屏上位机`。
  - 实测 A2 分析仪主链路中，图像由 `MyUsbThread::_analyzeData()`（128×128）或 `_analyzeData_256()`（256×256）直接写入 `gBuffer.pDataUpload`（跳过 `MyBuffer`），`MyPredictThread` 核对三相机帧号 `isPicNumEqual()` 对齐后，通过 `Qt::BlockingQueuedConnection` 触发 `MyProcess::sltStartProcess()`。
- **`0x6001`（`CMD_EJ_DATA`）粒号生成与重放定界**：
  - `MyProcess::sltStartProcess()` 在单线程 `m_threadProcess` 中严格执行 `++gParams.nImgInter` 作为 `nPicId`（`1, 2, 3...` 单调 +1，仅在进程重启或收到 `CMD_CLEAR_DATA 0x410C` 时归零）；
  - `_sendPicData()`（55 字节负载 + 16 字节包头尾 = 71 字节）发完即销毁局部变量，**不缓存历史结果包**。若上位机收到与历史包逐字节完全一致的突发重放包（如所有奇数号 `1, 3, 5...` 同秒重发），源头在**控制板 FPGA 的 USB→UDP 转发缓冲**，而非 SG560D 重复推理。
- **杂粮 `_inferCrop()`（`MATERIAL_CROP = 14`）异常图约定**：
  - 前处理 `preProcessMYFVA2`（`CP::KJY::findBestImg`）检出任一角度面积为 0 时置 `sAlgRetRice.bErroImg = true`；`_inferCrop()` 仅在 `!sAlgRetRice.bErroImg` 时推理，并将 `sAlgRet.bErroImg = sAlgRetRice.bErroImg` 写入结果包，防止残缺/空图被误判为有效好料。
- **已知潜在风险与排查备忘**：
  1. `MyUsbThread::_analyzeData()` 与 `calcLossAndRepair()`（`myusbthread.cpp`）：未按包头 `imgId (pData[12])` / `rowIdx (pData[15])` 对位拼包，且 8 位回绕写为 `if (m_nCorrect[index] > 255) m_nCorrect[index] -= 255;`（差 1，应为 `-= 256`）；开启 `READ_TRANSFER_NUM = 100` 异步 URB 时若跨 `255→0` 乱序可能提前冲刷半帧假图。
  2. `MyAnalysis::_analysisOnOff()`（`myanalysis.cpp`）：收到 `CMD_IMAGE (0x0001)` `ON` 时未复位 `nImgInter / nImgRcv / nDisplayNum` 及 `resetQueue()`；`OFF` 时 `sigSetThreadRunStatus(false)` 被注释。
  3. 离线排查日志路径：`/data/cnf/log.txt`（重启会记录 `APP on`）。
