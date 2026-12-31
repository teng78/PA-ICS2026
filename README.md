[![ICS PA 2026 · 从 Navy-apps、Nanos-lite、Abstract Machine 到 NEMU 的系统分层](.github/overview.svg)](docs/PA_REVIEW.md)

**按下 F2，模拟机怎样切换到另一个程序？** 在 ICS PA 2026 的 32 位 RISC-V 教学系统中，可以从[键盘事件](ics2026/nanos-lite/src/device.c)一路追到[进程调度](ics2026/nanos-lite/src/proc.c)、寄存器恢复和地址空间切换。

我是南京大学 2025 级匡亚明学院计算机方向的本科生。这里收录了我在课程框架上完成的实验工程、PA0–PA4 脱敏报告和中文教材。

**[读我的实验回顾](docs/PA_REVIEW.md)** · [看完整工程](ics2026/) · [南京大学 PA 原教材（在线）](https://nju-projectn.github.io/ics-pa-gitbook/ics2026/) · [中文译本（PDF，391 页）](ICS_PA_2026_中文翻译版.pdf) · [公开版本说明](PUBLICATION_NOTES.md)

## 按实验阶段阅读

| 实验报告 | 要解决的问题 | 源码入口 |
| --- | --- | --- |
| [PA0](reports/PA0.pdf) | 如何准备实验环境？ | [工程说明](ics2026/README.md) |
| [PA1](reports/PA1.pdf) | 怎么单步执行并观察机器状态？ | [简易调试器](ics2026/nemu/src/monitor/sdb/sdb.c) |
| [PA2](reports/PA2.pdf) | 一条 RV32 指令怎样改变寄存器和内存？ | [指令译码与执行](ics2026/nemu/src/isa/riscv32/inst.c) |
| [PA3](reports/PA3.pdf) | 用户程序怎样装入内存、调用系统服务？ | [ELF 装载](ics2026/nanos-lite/src/loader.c) · [系统调用](ics2026/nanos-lite/src/syscall.c) |
| [PA4](reports/PA4.pdf) | 多个进程如何共享 CPU 并切换地址空间？ | [进程调度](ics2026/nanos-lite/src/proc.c) · [地址翻译](ics2026/nemu/src/isa/riscv32/system/mmu.c) |

[全部报告](reports/) · [原交付说明（已脱敏）](docs/ORIGINAL_DELIVERY_NOTES.md)

## 系统结构

```mermaid
flowchart TB
    app["Navy 应用与运行库"] --> os["Nanos-lite：装载、文件、系统调用、调度"]
    os --> am["Abstract Machine：TRM / IOE / CTE / VME"]
    am --> nemu["NEMU：RISC-V 32、内存、异常、设备"]
    nemu --> host["GNU/Linux 宿主环境"]
```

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
