# xv6-oslabs-hitsz — 哈工大（深圳）操作系统实验归档

> 课程实验 **Lab 1～5** 与全部附加题（**Lab 2 Bonus、Lab 3 Bonus、Lab 5 Bonus #2/#3/#4、Copy-on-Write、mmap**）均已实现并通过验收。

本仓库以 **`main` 分支作为门面索引与补丁归档**，在 [`labs/`](./labs/) 下按顺序收录 7 个实验的说明与独立 `commit.patch`；各实验的可运行完整源码保留在对应的 **7 个平行分支**上，确保每个实验都可以独立检出、对比与复测。

## 7 个实验分支总览

| # | 目录（索引与补丁） | 源码分支 | 实验主题 | 基线 Tag | 验收 / 评分 | 在线 Diff |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| 01 | [`labs/01-lab1-util`](./labs/01-lab1-util/) | [`util`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util) | Lab 1 — Xv6 & Unix utilities | [`util-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util-26-fall) | 已通过 | [对比](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/util-26-fall...util) |
| 02 | [`labs/02-lab2-syscall`](./labs/02-lab2-syscall/) | [`syscall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall) | Lab 2 — System calls + Bonus（seccomp） | [`syscall-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall-26-fall-v2) | **100/100 · Bonus 20/20** | [对比](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/syscall-26-fall-v2...syscall) |
| 03 | [`labs/03-lab3-lock`](./labs/03-lab3-lock/) | [`lock`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock) | Lab 3 — Scalable locks + Bonus（AI 推理服务） | [`lock-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock-26-fall-v2) | **70/70 · Bonus 30/30** | [对比](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/lock-26-fall-v2...lock) |
| 04 | [`labs/04-lab4-pgtbl`](./labs/04-lab4-pgtbl/) | [`pgtbl`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl) | Lab 4 — Page tables | [`pgtbl-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl-26-fall) | 已通过 | [对比](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/pgtbl-26-fall...pgtbl) |
| 05 | [`labs/05-lab5-fs`](./labs/05-lab5-fs/) | [`fs`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs) | Lab 5 — FUSE 文件系统 + Bonus #1～#4 | [`fs-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs-base) | **34/34 · Bonus 全通过** | [对比](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/fs-base...fs) |
| 06 | [`labs/06-bonus-cow`](./labs/06-bonus-cow/) | [`cow`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow) | Bonus — Copy-on-Write Fork（xv6-labs-2020） | [`cow-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow-base) | **110/110** | [对比](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/cow-base...cow) |
| 07 | [`labs/07-bonus-mmap`](./labs/07-bonus-mmap/) | [`mmap`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap) | Bonus — Memory-Mapped Files（xv6-labs-2020） | [`mmap-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap-base) | **140/140** | [对比](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/mmap-base...mmap) |

## 七项附加题验收清单

- [x] **Lab 2 Bonus（seccomp）** — [`syscall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall)：`seccomp_ctl` / `seccomp_getlog` 系统调用白名单与审计日志
- [x] **Lab 3 Bonus（AI 推理服务）** — [`lock`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock)：模型/embedding 分片缓存、KV 持久化恢复、多 worker 性能优化、异步 KV cache-aware prefetch
- [x] **Lab 5 Bonus #2（CheckpointFS）** — [`fs`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs)：控制入口 `/.checkpoint/control` 与只读 `/.checkpoints/` 版本快照及硬链接恢复
- [x] **Lab 5 Bonus #3（VectorFS）** — [`fs`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs)：`/.search/<query>/` Top-10 相似度虚拟软链接检索目录
- [x] **Lab 5 Bonus #4（在自制 FS 上训练模型）** — [`fs`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs)：80MiB `newfs` 盘上 5 轮真实 MNIST 训练与重挂载 SHA256 一致性校验
- [x] **Copy-on-Write Fork（COW）** — [`cow`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow)：物理页引用计数、`PTE_COW` 标记与缺页按需拷贝
- [x] **Memory-Mapped Files（mmap）** — [`mmap`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap)：`mmap` / `munmap` 延迟分配、VMA 管理与脏页回写

## 为什么保留 7 个平行分支而不是 `git merge`？

这 7 个实验源自 3 条互不兼容的上游代码线：

1. **`util`、`syscall`、`lock`、`pgtbl`**（2026 版 `xv6-oslabs-hitsz`）：各自从课程不同基线 tag 派生，同时修改了 `kernel/proc.c`、`kernel/vm.c`、`kernel/kalloc.c`、`kernel/syscall.c`、`Makefile` 等核心文件，强行合并会产生大量冲突并破坏独立评测脚本。
2. **`cow`、`mmap`**（2020 版 `xv6-labs-2020`）：内核结构、测试脚本与 2026 版不同，且二者本身也并发修改 `kernel/riscv.h`、`kernel/trap.c` 等文件。
3. **`fs`**（`user-land-filesystem`）：基于 FUSE 的用户态文件系统，与 xv6 没有共同祖先，是完全独立的项目。

因此，最佳组织方式是**保留 7 个原始分支供运行与复测**，同时用本 `main` 分支集中展示项目总览、验收状态和每项实验的 `commit.patch`。

## 快速复测示例

```bash
# 切换到任意实验分支（例如 Lab 3）
git fetch origin
git switch lock
make grade
make grade-ai

# 查看某一分支相对于官方基线的完整改动
git diff lock-26-fall-v2..lock
```
