# Lab 4 — Page Tables (pgtbl)

- **源码分支**：[`pgtbl`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl)
- **基线 Tag**：[`pgtbl-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl-26-fall)（`6e312f7`）
- **当前提交**：`9134afe`
- **在线 Diff 对比**：[compare/pgtbl-26-fall...pgtbl](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/pgtbl-26-fall...pgtbl)
- **评测/验收状态**：已通过
- **本目录补丁**：[`commit.patch`](./commit.patch)

## 核心内容

实现页表打印 `vmprint`、每进程独立内核页表（含 `kvminit_proc` / 用户映射同步），以及内核态直接访问用户内存路径（`vmcopyin`）。

## 提交记录（相对基线）

```text
9134afe save pgtbl progress
1f5f382 add notes to vmcopyin.c and now I can understand that
5f950cb add notes to kernel/vm.c vmprint_walk
1b247b3 add notes to kernel/riscv.h
8b4e8f3 lab4: wire direct user memory access
8f2321b lab4: implement vmprint and private kernel page tables
```

## 变更文件统计

```text
 kernel/defs.h     |   7 +++
 kernel/exec.c     |   2 +
 kernel/proc.c     |  27 ++++++++-
 kernel/proc.h     |   2 +
 kernel/riscv.h    |  11 +++-
 kernel/vm.c       | 172 ++++++++++++++++++++++++++++++++++++++----------------
 kernel/vmcopyin.c |   3 +-
 7 files changed, 170 insertions(+), 54 deletions(-)
```

## 切换到该分支与验证

```bash
git switch pgtbl
git diff pgtbl-26-fall..pgtbl
./grade-lab-pgtbl
```
