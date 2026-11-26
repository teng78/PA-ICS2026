# ICS PA 2026：从指令执行到分时多任务

我是南京大学 2025 级匡亚明学院计算机方向的一名本科生。这份仓库整理了我在 ICS PA 2026 中完成的 RISC-V 32 教学系统工程、PA0–PA4 实验报告，以及随项目保存的中文教材。

我沿着教材，从简易调试器和指令执行开始，逐步补齐运行时、设备、异常处理、系统调用、文件系统、分页与抢占式调度。最终工程把 NEMU、Abstract Machine、Nanos-lite 和 Navy-apps 连接起来，让用户程序在模拟机上运行。

**[阅读完整的项目综述与感想](docs/PA_REVIEW.md)**

## 内容导航

| 内容 | 位置 |
| --- | --- |
| 完整工程工作树与原有构建产物 | [`ics2026/`](ics2026/) |
| PA0–PA4 报告（已脱敏） | [`reports/`](reports/) |
| 中文教材（391 页） | [ICS PA 2026](ICS_PA_2026_中文翻译版.pdf) |
| 第一人称综述与感想 | [`docs/PA_REVIEW.md`](docs/PA_REVIEW.md) |
| 公开版本整理说明 | [`PUBLICATION_NOTES.md`](PUBLICATION_NOTES.md) |
| 原交付说明的脱敏存档 | [`docs/ORIGINAL_DELIVERY_NOTES.md`](docs/ORIGINAL_DELIVERY_NOTES.md) |

## 系统结构

```mermaid
flowchart TB
    app["Navy 应用与运行库"] --> os["Nanos-lite：装载、文件、系统调用、调度"]
    os --> am["Abstract Machine：TRM / IOE / CTE / VME"]
    am --> nemu["NEMU：RISC-V 32、内存、异常、设备"]
    nemu --> host["GNU/Linux 宿主环境"]
```

PA1 为客户程序建立表达式求值、单步执行与监视点等观察工具。PA2 完善指令、klib 和输入输出。PA3 引入异常上下文、ELF 装载与操作系统服务。PA4 将地址空间、内核栈和时钟中断结合起来，实现多个用户程序的切换。

默认展示模式加载 PAL、Flappy Bird、NSlider 和后台 Hello，F1/F2/F3 选择前台程序。最终代码中的调度策略每 20 次调度选择一次后台进程，其余选择前台进程。详见 [`proc.c`](ics2026/nanos-lite/src/proc.c)。

## 阅读与构建

建议先阅读教材对应章节，再结合报告与源码查看每层接口。构建环境以 GNU/Linux 或 WSL 为基础，需要课程要求的 RISC-V 交叉编译工具链及 SDL、readline 等依赖。下面给出克隆后的入口；具体工具安装与配置见教材。

```bash
git clone https://github.com/teng78/PA-ICS2026.git
cd PA-ICS2026/ics2026
export NEMU_HOME="$PWD/nemu"
export AM_HOME="$PWD/abstract-machine"
export NAVY_HOME="$PWD/navy-apps"
```

原构建产物中曾包含个人绝对路径，公开版本已脱敏。换机器后应先清理各子项目的旧构建产物，再按教材构建，不应依赖打包时的路径或预编译缓存。公开版本保留 Linux 符号链接和已记录的可执行权限，建议在 Linux/WSL 中克隆。

原交付说明与报告记录了 PA0–PA4 的 OJ 结果及各阶段测试。此次发布完成了文件完整性、脱敏、PDF 和 Git 内容核查，没有重新执行完整课程验收。当前 NEMU 配置关闭 Trace 与 DiffTest。

## 我对这份工程的认识

我最看重的收获，是能够把程序的可见行为逐层追溯到具体指令和机器状态。一次输出要经过运行库与设备，一次进程切换要同时维护寄存器、栈和地址空间。代码能够编译、机制已经实现、某条路径确实运行过，需要分别用证据说明。

这是一套教学系统：当前仍简化了特权级、页权限与缺页处理，物理页回收尚未实现。课程框架和第三方组件保留各自作者与许可证；实验补全与个人报告不代表这些上游组件由我原创。
