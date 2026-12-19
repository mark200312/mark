# JL701N 车载香薰灯板工程

基于杰理 JL701N（BR28）SDK 的车载香薰灯板固件工程，包含蓝牙音箱、WS2812 灯效与拾音律动功能。

## 快速开始

本仓库已包含编译所需全部源码、静态库和工具，**clone 后可立即编译**，无需从外部拷贝 SDK。

### 编译环境

- 操作系统：Windows
- 工具链：`C:/JL/pi32`（`clang.exe` / `pi32v2-lto-wrapper.exe` / `pi32v2-lib/r3-large`），需提前安装并配置到该路径
- 编辑器：VS Code（推荐）

### 编译与下载

**方式一（推荐）**：VS Code 打开仓库根目录 → `Ctrl+Shift+B` → 选择 `all` 任务。
（若弹出任务列表，选 `all`，不要选任何 `CMake` 开头的任务——本工程不使用 CMake。）

**方式二**：命令行在仓库根目录执行 `make all`。

编译产物经 `cpu/br28/tools/download.bat` 处理后，按杰理下载工具流程烧录。
`make clean` 可清理中间产物。

## 仓库内容说明

为保证“clone 即编译”，以下文件类型**故意纳入版本控制**，请勿加入 `.gitignore`：

| 类型 | 位置 | 用途 |
|---|---|---|
| `*.a` / `*.lib` | `cpu/br28/liba/` | 厂商预编译静态库，链接必需（约 58MB） |
| `*.exe` / `*.dll` | `tools/utils/`、`cpu/br28/tools/` | make、固件打包、下载工具 |
| `*.bin` / `*.uart` | `cpu/br28/tools/` | 加载器、OTA 等资源 |
| `*.ttf` | UI 工具目录 | 字库文件 |
| `.vscode/` | 仓库根目录 | `tasks.json`（make all 默认任务）、`winmk.bat`、`c_cpp_properties.json` |
| `build/` 下的脚本 | `build/` | `Makefile.mk`、`genFileList.c`、`include_dir.txt` 等编译核心 |

以下为**可再生文件，已忽略**，不要手动提交：

- `objs/`、`*.o`、`*.d`、`*.bc`、`*.elf`、`*.map`、`*.lst`
- `build/fileList.mk`、`build/fileList.dumy`（每次编译由 `genFileList.c` 自动生成）

## 注意事项

- 修改优先级、场景、FFT 等配置时，注释与实际宏值保持一致；杰理任务优先级**数值越大越高**，0 为 idle 保留。
- DAC 声道由 `TCFG_AUDIO_DAC_CONNECT_MODE` 决定；当前为 `DAC_OUTPUT_LR`。
- 拾音律动使用独立 ADC2/MIC2(PG8) 通路，不走 jlstream；关闭混响避免重复占用 MIC2。
