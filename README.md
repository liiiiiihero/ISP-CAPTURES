# capture_isp_q6a

面向 Radxa Dragon Q6A 和 IMX415 摄像头的 RAW10 采集、参考 ISP 处理和 ISP 自动标定学习工程。

当前工程使用 C++17、CMake、V4L2、OpenCV 和 Debian ARM64 交叉构建环境。当前已经在 Q6A 板端验证 IMX415 RAW10 采集、参考 ISP 处理和 BLC（Black Level Correction，黑电平校正）自动标定。

## 1. 工程目标

工程包含两个独立入口：

```text
capture_isp_q6a
    采集 RAW → 解包 RAW10 → 执行参考 ISP → 输出各阶段结果

isp_calibrate
    采集标定 RAW → 执行指定标定程序 → 输出 IQ 参数表和报告
```

当前自动标定只实现 BLC。DPC、LSC、WB、CCM 的处理核心已经存在，但自动标定程序尚未完成。

## 2. 目录结构

```text
capture_isp_q6a/
├── CMakeLists.txt
├── apps/
│   ├── q6a-capture/
│   │   ├── config/imx415-raw.conf
│   │   ├── include/
│   │   ├── src/
│   │   └── tools/
│   └── isp-pipeline/
│       ├── apps/pipeline.cpp
│       ├── apps/calibration.cpp
│       ├── configs/imx415_learning.conf
│       ├── include/isp/
│       └── src/
│           ├── BLC/
│           ├── DPC/
│           ├── LSC/
│           ├── WB/
│           ├── DEMOSAIC/
│           ├── CCM/
│           └── GAMMA/
├── debian/
└── docker/Dockerfile.noble-cross
```

`apps/q6a-capture` 负责 Q6A V4L2 和 Media Controller 采集；`apps/isp-pipeline` 负责 RAW10 解包、ISP 处理、统计、图像输出和自动标定。

## 3. 当前硬件和 RAW 配置

当前配置针对 Radxa Dragon Q6A 上的 IMX415：

```text
分辨率：3864 × 2192
RAW 类型：10 bit CSI-2 Packed
RAW stride：4832 bytes
白电平：1023
Bayer 排列：GBRG
有效 RAW10 行长度：3864 × 10 ÷ 8 = 4830 bytes
行尾填充：4832 - 4830 = 2 bytes
单帧文件大小：2192 × 4832 = 10,591,744 bytes
```

采集配置文件：

```text
apps/q6a-capture/config/imx415-raw.conf
```

ISP 配置文件：

```text
apps/isp-pipeline/configs/imx415_learning.conf
```

安装到板端后对应为：

```text
/etc/capture-isp-q6a/imx415-raw.conf
/etc/capture-isp-q6a/imx415_learning.conf
```

## 4. 采集 + ISP 入口

命令格式：

```bash
capture_isp_q6a <storage_path>
```

示例：

```bash
capture_isp_q6a /home/radxa/userwork/test/run_001
```

程序内部会创建：

```text
/home/radxa/userwork/test/run_001/
├── raw/
│   ├── imx415-000000.raw
│   ├── imx415-000001.raw
│   └── metadata.json
└── isp/
    └── imx415-000000/
        ├── effective_config.txt
        ├── 00_unpacked_bayer16.png
        ├── 00_unpacked_linear8.png
        ├── 01_blc.png
        ├── 02_dpc.png
        ├── 03_lsc.png
        ├── 04_white_balance_bayer.png
        ├── 05_demosaic.png
        ├── 06_ccm.png
        ├── 07_gamma.png
        └── 各阶段 histogram.csv
```

`capture_isp_q6a` 当前固定读取 `/etc/capture-isp-q6a/imx415_learning.conf`，并按以下顺序调用 ISP：

```text
RAW10 解包 → BLC → DPC → LSC → WB → 去马赛克 → CCM → Gamma
```

其中 `effective_config.txt` 用于确认本次 ISP 实际加载的全部参数。

## 5. BLC 自动标定入口

命令格式：

```bash
isp_calibrate --stage blc --path blc/run_001
```

不填写 `--frames` 时默认采集 16 帧：

```bash
isp_calibrate --stage blc --path blc/run_002
```

指定采集帧数：

```bash
isp_calibrate --stage blc --path blc/run_003 --frames 32
```

程序内部固定标定根目录：

```text
/home/radxa/userwork/calibration
```

例如执行：

```bash
isp_calibrate --stage blc --path blc/run_001
```

会生成：

```text
/home/radxa/userwork/calibration/blc/run_001/
├── raw/
├── iq/
│   └── blc.conf
└── report/
    └── blc_report.txt
```

`--path` 必须是相对路径，不能使用绝对路径，也不能包含 `..`。

## 6. BLC 标定原理

BLC 使用镜头盖住或无光条件下采集的暗场 RAW。标定程序不会先调用 `applyBlackLevel()`，而是直接统计原始暗场值。

处理步骤：

1. 将每一帧 RAW10 Packed 数据解包为 10 bit 像素值。
2. 根据 `GBRG` Bayer 排列把像素分成 R、Gr、Gb、B 四个通道。
3. 对每个通道统计所有帧的像素直方图、平均值、中位数和标准差。
4. 使用该通道所有样本的中位数作为候选黑电平。
5. 检查各帧通道中位数的变化范围；范围不超过 2 时报告 `stable=true`。

每个通道的输出参数为：

```ini
black.r=...
black.gr=...
black.gb=...
black.b=...
```

实际 ISP 的 BLC 校正公式为：

```text
校正值 =
(原始值 - 黑电平) × 白电平
÷ (白电平 - 黑电平)
```

结果会限制在 `0` 到 `white_level` 范围内。当前 IMX415 的白电平是 `1023`。

## 7. 标定参数与实际 ISP 的关系

当前标定程序输出：

```text
/home/radxa/userwork/calibration/.../iq/blc.conf
```

实际 ISP 读取：

```text
/etc/capture-isp-q6a/imx415_learning.conf
```

当前两者还没有自动连接。因此：

```text
BLC 自动标定成功
    不等于
capture_isp_q6a 自动使用了新 BLC 参数
```

当前临时验证方法是把 `blc.conf` 中的四个 `black.*` 值手动复制到 `/etc/capture-isp-q6a/imx415_learning.conf`，然后运行 `capture_isp_q6a`，通过输出目录中的 `effective_config.txt` 确认参数已经生效。

后续计划是为 `capture_isp_q6a` 增加 IQ 参数表选择接口，并实现 BLC 参数表自动加载和覆盖。

## 8. 构建

### 8.1 PC 侧 CMake 构建

工程使用 Unix Makefiles，不使用 Ninja。构建目录为：

```text
build/
```

配置：

```bash
cd /home/jlg/bsp-learning/workspace/capture_isp_q6a/build
cmake ..
```

构建自动标定程序：

```bash
make -j2 isp_calibrate
```

构建采集 + ISP 程序：

```bash
make -j2 capture_isp_q6a
```

构建全部目标：

```bash
make -j2
```

主要可执行文件位于：

```text
build/apps/isp-pipeline/capture_isp_q6a
build/apps/isp-pipeline/isp_calibrate
build/apps/q6a-capture/q6a-v4l2-raw
build/apps/q6a-capture/q6a-v4l2-diag
build/apps/q6a-capture/q6a-v4l2-raw-config
```

PC 侧生成的可执行文件不能直接安装到 ARM64 Q6A 板端。

### 8.2 Debian ARM64 构建

Debian 包版本由以下文件的第一行决定：

```text
debian/changelog
```

当前版本：

```text
1.0.1
```

交叉构建镜像：

```text
docker/Dockerfile.noble-cross
```

本工程约定将构建产物输出到：

```text
output/-2/
```

主要包：

```text
output/-2/capture-isp-q6a_1.0.1_arm64.deb
```

检查包信息：

```bash
dpkg-deb -f output/-2/capture-isp-q6a_1.0.1_arm64.deb Package Version Architecture
```

## 9. Q6A 板端命令

安装或升级 Debian 包：

```bash
sudo apt install ./capture-isp-q6a_1.0.1_arm64.deb
```

同名旧包存在时，`apt` 会自动升级，不需要先卸载旧版本。

查看安装版本：

```bash
dpkg-query -W -f='${Package} ${Version} ${Architecture} ${Status}\n' capture-isp-q6a
```

检查采集配置：

```bash
q6a-v4l2-raw-config /etc/capture-isp-q6a/imx415-raw.conf
```

检查 V4L2 设备和 RAW 格式：

```bash
q6a-v4l2-diag /etc/capture-isp-q6a/imx415-raw.conf
```

执行采集 + ISP：

```bash
capture_isp_q6a /home/radxa/userwork/test/run_001
```

执行 BLC 自动标定：

```bash
isp_calibrate --stage blc --path blc/run_001
```

## 10. 当前开发状态

| 功能 | 状态 |
|---|---|
| IMX415 RAW10 采集 | 已完成 |
| V4L2 Media Controller 配置 | 已完成 |
| RAW 文件保存和元数据 | 已完成 |
| RAW10 解包 | 已完成 |
| BLC 实际处理 | 已完成 |
| BLC 自动标定 | 已完成并在 Q6A 验证 |
| BLC IQ 文件生成 | 已完成 |
| BLC 参数自动加载到实际 ISP | 尚未完成 |
| DPC 实际处理 | 核心代码存在 |
| DPC 自动标定 | 尚未完成 |
| LSC 实际处理 | 核心代码存在 |
| LSC 自动标定 | 尚未完成 |
| WB 实际处理 | 核心代码存在 |
| WB 自动标定 | 尚未完成 |
| CCM 实际处理 | 核心代码存在 |
| CCM 自动标定 | 尚未完成 |
| 多环节 IQ 合并 | 尚未完成 |

## 11. 后续开发计划

1. 为 `capture_isp_q6a` 增加 IQ 参数表选择接口。
2. 实现 BLC 参数表自动加载。
3. 实现多个 ISP 环节参数的合并和覆盖。
4. 完成 DPC 自动标定。
5. 完成 LSC 自动标定。
6. 完成 WB 自动标定。
7. 完成 CCM 自动标定。
8. 增加统一 IQ 文件格式和板端验证报告。

## 12. 硬件限制

当前代码针对以下固定硬件配置：

```text
平台：Radxa Dragon Q6A
传感器：IMX415
分辨率：3864 × 2192
RAW：10 bit CSI-2 Packed
Bayer：GBRG
媒体设备：/dev/media0
视频设备：/dev/video0
```

更换传感器、分辨率、设备树、V4L2 节点或 Bayer 排列时，需要同步检查：

```text
apps/q6a-capture/config/imx415-raw.conf
apps/isp-pipeline/configs/imx415_learning.conf
```

不能只修改图像宽高，还必须同步确认：

```text
stride
white_level
raw.pattern
sensor_code
raw_format
video_format
```
