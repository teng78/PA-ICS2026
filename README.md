[![ICS PA 2026 · 从 Navy-apps、Nanos-lite、Abstract Machine 到 NEMU 的系统分层](.github/overview.svg)](docs/PA_REVIEW.md)

**按下 F2，模拟机怎样切换到另一个程序？** 这份南京大学 ICS PA 2026 实验记录展示了一台 32 位 RISC-V 教学计算机如何从单步执行指令发展到分时运行多个程序。想了解系统各层如何协作，可以先读[前台切换的回顾](#从-f2-这个问题读实验回顾)。

> **学术诚信**　[中文教材](ICS_PA_2026_中文翻译版.pdf)第 340 页要求独立完成实验，明确反对参考他人代码、阅读攻略以及公开实验代码或心得。正在修课的同学请遵守课程要求，使用课程提供的材料，勿将本仓库的代码或报告用于作业。

**[实验回顾](docs/PA_REVIEW.md)** · [PA0–PA4 脱敏报告](reports/) · [中文教材 · 391 页](ICS_PA_2026_中文翻译版.pdf) · [完整工程](ics2026/) · [公开版本说明](PUBLICATION_NOTES.md)

## 按实验阶段阅读

我是南京大学 2025 级匡亚明学院计算机方向的本科生。这份存档保留了我在课程框架上完成的工程和五份阶段报告。下图按**中文教材的 PDF 页码**标出每个阶段的范围，点击可打开教材。表格第一列则直接打开对应的脱敏报告。

[![教材页码索引。PA0 开发环境 9–44 页，PA1 简易调试器 45–104 页，PA2 指令与设备 105–187 页，PA3 批处理系统 188–253 页，PA4 分时多任务 254–337 页。](.github/milestones.svg)](ICS_PA_2026_中文翻译版.pdf)

| 报告 | 核心问题 | 工程入口 |
| --- | --- | --- |
| [PA0 · 4 页](reports/PA0.pdf) | 如何准备实验环境？ | [课程工程说明](ics2026/README.md) |
| [PA1 · 8 页](reports/PA1.pdf) | 怎么单步执行并观察机器状态？ | [简易调试器](ics2026/nemu/src/monitor/sdb/sdb.c) |
| [PA2 · 18 页](reports/PA2.pdf) | 一条 RV32 指令怎样改变寄存器和内存？ | [指令译码与执行](ics2026/nemu/src/isa/riscv32/inst.c) |
| [PA3 · 16 页](reports/PA3.pdf) | 用户程序怎样装入内存、调用系统服务？ | [ELF 装载](ics2026/nanos-lite/src/loader.c) · [系统调用](ics2026/nanos-lite/src/syscall.c) |
| [PA4 · 19 页](reports/PA4.pdf) | 多个进程如何共享 CPU 并切换地址空间？ | [进程调度](ics2026/nanos-lite/src/proc.c) · [地址翻译](ics2026/nemu/src/isa/riscv32/system/mmu.c) |

报告记录的是各阶段交付时的状态，源码展示的是最后一次整理的工程。[原交付说明（已脱敏）](docs/ORIGINAL_DELIVERY_NOTES.md)中的旧提交、分支名和校验值只对应原交付包，公开仓库没有 `pa0` 到 `pa4` 分支。

## 系统结构

首页插图画的是最终系统的四层结构。最底层的 [NEMU](ics2026/nemu/) 在 GNU/Linux 宿主机上模拟 RV32 指令、内存、异常和设备。[Abstract Machine](ics2026/abstract-machine/) 提供 TRM、IOE、CTE 和 VME 接口。[Nanos-lite](ics2026/nanos-lite/) 管理程序装载、文件、系统调用与进程。[Navy-apps](ics2026/navy-apps/) 包含用户应用和运行库。

### 从 F2 这个问题读实验回顾

1. 先看[实验回顾的 PA4 部分](docs/PA_REVIEW.md#pa4恢复一个进程所需要的全部状态)，留意两个问题。程序何时获得 CPU？回到前台时，画面如何恢复？
2. 再对照 [PA4 报告](reports/PA4.pdf)中的前台切换记录。[默认展示模式](ics2026/nanos-lite/Makefile#L4-L8)加载 PAL、Flappy Bird、NSlider 和后台 Hello，用 F1、F2、F3 选择前台程序。
3. 最后区分[键盘事件](ics2026/nanos-lite/src/device.c)和[进程调度](ics2026/nanos-lite/src/proc.c)。最终工程每 20 次调度选择一次后台进程，其余选择前台进程。寄存器恢复、地址空间切换和画面重绘是回顾中分别讨论的环节。

## 阅读与构建

建议在 GNU/Linux 或 WSL 中克隆，以保留符号链接和可执行权限。构建需要课程要求的 RISC-V 交叉编译工具链及 SDL、readline 等依赖。以下命令只克隆仓库并设置三个工程路径，安装和构建步骤见教材。

```bash
git clone https://github.com/teng78/PA-ICS2026.git
cd PA-ICS2026/ics2026
export NEMU_HOME="$PWD/nemu"
export AM_HOME="$PWD/abstract-machine"
export NAVY_HOME="$PWD/navy-apps"
```

原构建产物中曾包含个人绝对路径，公开版本已脱敏。换机器后应先清理各子项目的旧构建产物，再按教材构建，不应依赖打包时的路径或预编译缓存。

**验证范围**　原交付说明与报告记录了 PA0–PA4 的 OJ 结果及各阶段测试。公开版本做过文件完整性、脱敏、PDF 和 Git 内容核查，没有重新执行完整课程验收。[当前 NEMU 配置](ics2026/nemu/.config#L46-L47)关闭了 Trace 与 DiffTest。

## 我对这份工程的认识

我最看重的收获，是能够把程序的可见行为逐层追溯到具体指令和机器状态。一次输出要经过运行库与设备，一次进程切换要同时维护寄存器、栈和地址空间。代码能够编译、机制已经实现、某条路径确实运行过，需要分别用证据说明。

这套教学系统简化了特权级、页权限与缺页处理，物理页回收尚未实现。

课程框架和第三方组件保留各自作者与许可证。我的工作包括实验补全与个人报告，上游组件的署名仍归原作者。教材第 8 页列有知识共享署名、非商业性使用、相同方式共享 3.0 中国大陆许可，详见[材料来源与许可](PUBLICATION_NOTES.md#材料来源与许可)。
