# capture_isp_q6a

面向 Radxa Dragon Q6A 和 IMX415 摄像头的 RAW10 采集、参考 SoftISP 处理和 ISP 自动标定学习工程。

当前工程使用 C++17、CMake、V4L2、OpenCV 和 Debian ARM64 交叉构建环境。IMX415 RAW10 采集、RAW10 解包、参考 ISP 流水线和 BLC 自动标定已经在 Q6A 板端验证；DPC、LSC、WB、CCM 的标定 runner 和预览输出已经加入，仍需结合正式测试场景完成板端质量验证。

## 1. 工程目标

工程包含两个独立入口：

```text
capture_isp_q6a
    采集 RAW → 解包 RAW10 → 执行参考 ISP → 输出各阶段结果

isp_calibrate
    采集标定 RAW → 执行指定标定程序 → 输出 IQ 参数表和报告
```

自动标定支持单环节模式和连续模式。连续模式会在每个需要新场景的阶段暂停，等待用户布置场景后再采集，并把已经生成的 IQ 参数应用到下一个阶段的 RAW 数据。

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
│           ├── GAMMA/
│           └── common/
├── debian/
└── docker/Dockerfile.noble-cross
```

`apps/q6a-capture` 负责 Q6A V4L2 和 Media Controller 采集；`apps/isp-pipeline` 负责 RAW10 解包、ISP 处理、统计、图像输出和自动标定。各环节的实际算法和标定 runner 分别位于对应的 `src/BLC`、`src/DPC`、`src/LSC`、`src/WB`、`src/CCM` 目录，`apps/calibration.cpp` 主要负责命令行解析、阶段调度和用户场景切换。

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
│   └── capture.json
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

## 5. 自动标定入口

命令格式：

```bash
isp_calibrate --stage <stage> --path <relative_session_path> [--frames <count>]
```

支持的 `--stage` 值：

| 参数 | 含义 |
|---|---|
| `blc`、`dpc`、`lsc`、`wb`、`ccm` | 只执行一个环节；前置 IQ 文件必须已经存在 |
| `to_blc`、`to_dpc`、`to_lsc`、`to_wb`、`to_ccm` | 从 BLC 开始连续执行到目标环节 |
| `all` | 连续执行到 CCM，等价于 `to_ccm`，不是“把所有环节用同一批场景一次执行” |

`--frames` 是每个采集阶段的帧数，默认值为 `16`。连续模式中每个阶段都会使用这个数量，但阶段之间会暂停等待用户更换场景。

示例：

```bash
# 只标定 BLC，默认 16 帧
isp_calibrate --stage blc --path blc/run_001

# 只标定 LSC；要求该目录中已有 blc.conf 和 dpc.conf
isp_calibrate --stage lsc --path lsc/run_001 --frames 24

# 从 BLC 连续标定到 LSC
isp_calibrate --stage to_lsc --path continuous/run_001

# 从 BLC 连续标定到 CCM
isp_calibrate --stage all --path continuous/run_002
```

程序内部固定标定根目录：

```text
/home/radxa/userwork/calibration
```

因此上面的 `--path` 必须是相对路径，不能使用绝对路径，也不能包含 `..`。例如 `--path continuous/run_002` 的完整输出根目录是：

```text
/home/radxa/userwork/calibration/continuous/run_002/
```

程序会自动创建：

```text
<session_root>/
├── raw/
│   ├── BLC/       # 连续模式的暗场 RAW
│   ├── DPC/       # 连续模式的 DPC 场景 RAW
│   ├── LSC/       # 连续模式的均匀平场 RAW
│   ├── WB/        # 连续模式的灰卡 RAW
│   └── CCM/       # 连续模式的色卡 RAW
├── iq/
│   ├── blc.conf
│   ├── dpc.conf
│   ├── lsc.conf
│   ├── wb.conf
│   └── ccm.conf
├── report/
│   ├── blc_report.txt
│   ├── dpc_report.txt
│   ├── lsc_report.txt
│   ├── wb_report.txt
│   └── ccm_report.txt
└── preview/
    ├── DPC/
    ├── WB/
    └── CCM/
```

单环节模式的 RAW 会直接写入 `<session_root>/raw/`；连续模式会按上面的阶段子目录保存。为了避免覆盖已有采集，RAW 目录必须为空，建议每次使用新的 session 路径。

连续到 CCM 时，CCM 阶段的色卡帧会先经过 BLC、DPC、LSC，并使用同一批色卡帧计算 WB 中性色卡区域参数，再执行 Demosaic 和 CCM 标定。单独执行 `--stage ccm` 时，则要求 `blc.conf`、`dpc.conf`、`lsc.conf`、`wb.conf` 已经存在。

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

BLC 的 `report/blc_report.txt` 还会记录帧数、四通道样本数、均值、中位数、标准差、帧间中位数范围以及 RAW 行尾填充字节检查结果。`stable=true` 只能表示当前统计门限下的多帧稳定，不能替代正式场景和不同曝光/温度条件的验证。

## 7. 标定参数与实际 ISP 的关系

当前标定程序会为各环节分别输出 IQ 文件：

```text
/home/radxa/userwork/calibration/.../iq/blc.conf
/home/radxa/userwork/calibration/.../iq/dpc.conf
/home/radxa/userwork/calibration/.../iq/lsc.conf
/home/radxa/userwork/calibration/.../iq/wb.conf
/home/radxa/userwork/calibration/.../iq/ccm.conf
```

实际 ISP 读取：

```text
/etc/capture-isp-q6a/imx415_learning.conf
```

当前这些标定 IQ 文件还没有自动合并或自动覆盖到实际 ISP 的基础配置。因此：

```text
标定程序生成 IQ 文件
    不等于
capture_isp_q6a 自动使用了新 IQ 参数
```

当前临时验证方法是把目标 IQ 文件中的参数手动合并到 `/etc/capture-isp-q6a/imx415_learning.conf`，然后运行 `capture_isp_q6a`，通过输出目录中的 `effective_config.txt` 确认参数已经生效。例如 BLC 需要复制四个 `black.*` 值；DPC、LSC、WB、CCM 也需要复制对应键值。

后续计划是为 `capture_isp_q6a` 增加 IQ 参数表选择接口，并实现多个环节 IQ 的自动加载、合并和覆盖。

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
1.0.3
```

交叉构建镜像：

```text
docker/Dockerfile.noble-cross
```

构建产物目录由 `DEB_DESTDIR` 决定。为了保留旧包，可以为每次验证使用新的编号目录，例如：

```text
output/-3/
```

主要包：

```text
output/-3/capture-isp-q6a_1.0.3_arm64.deb
```

检查包信息：

```bash
dpkg-deb -f output/-3/capture-isp-q6a_1.0.3_arm64.deb Package Version Architecture
```

## 9. Q6A 板端命令

安装或升级 Debian 包：

```bash
sudo apt install ./capture-isp-q6a_1.0.3_arm64.deb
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

执行单环节或连续标定：

```bash
isp_calibrate --stage dpc --path dpc/run_001
isp_calibrate --stage lsc --path lsc/run_001
isp_calibrate --stage wb --path wb/run_001
isp_calibrate --stage ccm --path ccm/run_001
isp_calibrate --stage to_dpc --path continuous/run_001
isp_calibrate --stage to_lsc --path continuous/run_002
isp_calibrate --stage to_wb --path continuous/run_003
isp_calibrate --stage all --path continuous/run_004
```

连续标定运行到每个阶段时会提示场景准备。只有按 Enter 后才开始采集；输入 `q` 可以取消当前任务。场景要求依次为：

```text
BLC：遮挡镜头的暗场
DPC：DPC 测试场景
LSC：均匀平场和稳定光源
WB：灰卡和标准光源
CCM：24 色卡和标准光源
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
| DPC 实际处理 | 已完成基础实现 |
| DPC 自动标定 | 已完成代码和 RAW 预览，待正式场景板端验证 |
| LSC 实际处理 | 已完成基础实现 |
| LSC 自动标定 | 已完成代码，当前为径向 strength 模型，待正式平场验证 |
| WB 实际处理 | 已完成基础实现 |
| WB 自动标定 | 已完成代码和 RAW/RGB 预览，待灰卡场景板端验证 |
| CCM 实际处理 | 已完成基础实现 |
| CCM 自动标定 | 已完成代码和线性/ Gamma 预览，待 24 色卡验证 |
| 连续标定场景暂停和前置 IQ 继承 | 已完成 |
| DPC/WB/CCM 标定预览输出 | 已完成 |
| 多环节 IQ 合并 | 尚未完成 |

## 11. 后续开发计划

1. 为 `capture_isp_q6a` 增加 IQ 参数表选择接口。
2. 实现 BLC、DPC、LSC、WB、CCM IQ 的自动加载、合并和覆盖。
3. 使用正式暗场、DPC 测试场景、均匀平场、灰卡和 24 色卡完成板端验证。
4. 将 LSC 的径向 strength 模型升级为 RAW 四通道 Mesh Gain Table。
5. 增加 DPC 多帧坏点持久性统计和静态坏点坐标表输出。
6. 完善 WB 的多光源/色温参数表和场景质量门禁。
7. 为 CCM 增加白平衡保持约束、色差报告和矩阵饱和检查。
8. 增加统一 IQ 文件格式和完整板端验证报告。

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

## 13. Git 忽略规则

`.gitignore` 会忽略以下不应进入源码仓库的本地生成内容：

```text
build/、cmake-build-*/、compile_commands.json
output/ 和根目录下的 Debian 构建产物
data/<session>/raw、isp、iq、report、preview
*.raw、编译目标文件、Python 缓存、MATLAB 临时文件和 *.mat
```

`data/` 下如果存在需要长期保存的测试样本，应明确将其作为测试 fixture 管理。忽略规则不会自动取消已经被 Git 跟踪的文件，也不会恢复工作区中已经删除的历史输出。
