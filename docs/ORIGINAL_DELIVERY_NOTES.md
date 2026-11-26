# 原交付说明（脱敏存档）

以下为原交付说明的脱敏存档，其中提交编号、历史分支与校验值描述的是发布前原件。公开仓库使用新的提交历史，因此下文的旧分支检出示例不适用于公开仓库，报告原校验值也不适用于脱敏后的 PDF。当前公开版本以根目录 README 与 PUBLICATION_NOTES 为准。

---

# PA-ICS2026-000000000 交付包

打包时间：2026-11-26（Asia/Shanghai）
学号：000000000 · 匿名者

## 目录结构

```
PA-ICS2026-000000000/
├── ics2026/                    # 完整源码（含 .git 全历史，可直接 make / git checkout）
├── reports/
│   ├── PA0.pdf                 # PA0 实验报告
│   ├── PA1.pdf                 # PA1 实验报告
│   ├── PA2.pdf                 # PA2 实验报告
│   ├── PA3.pdf                 # PA3 实验报告
│   └── PA4.pdf                 # PA4 实验报告
├── ICS_PA_2026_中文翻译版.pdf  # 课程讲义（中文翻译版）
└── README.md                   # 本文件
```

## 源码

- 来源：原 WSL Ubuntu-22.04 `/home/anonymous01/ics2026`（完整工作目录，含构建产物与子目录）
- 分支 `pa4`，HEAD `1d5b00c20f44fe247b996507280bb7e335c7d5ce`
- 完整 git 历史：569 个提交，分支 `pa0` `pa1` `pa2` `pa3` `pa4` `master` 及若干 `pa4-*` 备份分支
- 各 PA 的 OJ 最终通过提交（均可在本仓库中检出）：

| PA | 成功提交 commit | 提交时间 | OJ 结果 |
|----|-----------------|----------|---------|
| PA0 | `063e6e9` | 2026-09-10 01:44:46 | ✓ Accepted（6 traced commits） |
| PA1 | `6c219b8` | 2026-09-17 18:47:01 | ✓ Accepted 14/14（45 traced commits） |
| PA2 | `865c13f` | 2026-10-18 21:44:54 | ✓ Accepted 4/4（99 traced commits） |
| PA3 | `6d29a89` | 2026-11-11 14:34:18 | ✓ Accepted 1/1（101 traced commits） |
| PA4 | `1d5b00c` | 2026-11-25 04:26:15 | ✓ Accepted 2/2（407 traced commits） |

检出示例：

```bash
cd ics2026
git checkout pa0      # PA0 完成时的源码
git checkout pa1      # PA1 完成时的源码
git checkout pa2
git checkout pa3
git checkout pa4      # 最终版本
```

## 报告

- `reports/PA0.pdf` – `reports/PA4.pdf`：五个 PA 的实验报告，均已放入 `reports/`（PA1 原文件名 `PA!.pdf` 已更正为 `PA1.pdf`）。
- `PA4.pdf`：305,399 字节，SHA-256 `45388a3c00a82ba968da35f1ee3051498b6ef37a0a032d07973b35553b2049a0`，与 PA4 通过 OJ 时提交包内的文件一致。
- 根目录 `ICS_PA_2026_中文翻译版.pdf`：课程讲义（中文翻译版）。

## 说明

- 源码目录是完整复制（非 git archive），保留了 am-kernels、navy-apps、nemu 等全部子目录与构建产物，可直接在 WSL 中 `make` 或继续开发。
- `.git` 保留全部提交历史，可用于追溯每个 PA 阶段的实际代码。
- 本包是唯一的交付副本；本机其余打包中间产物已清理。
