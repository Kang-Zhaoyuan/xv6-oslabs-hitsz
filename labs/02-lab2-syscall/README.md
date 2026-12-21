# Lab 2 — System Calls & Seccomp Bonus (syscall)

- **源码分支**：[`syscall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall)
- **基线 Tag**：[`syscall-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall-26-fall-v2)（`0207e30`）
- **当前提交**：`bcf58b4`
- **在线 Diff 对比**：[compare/syscall-26-fall-v2...syscall](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/syscall-26-fall-v2...syscall)
- **评测/验收状态**：100/100 · Bonus 20/20
- **本目录补丁**：[`commit.patch`](./commit.patch)

## 核心内容

完成进程系统调用扩展与子进程计数（`child_count` + `child_count_lock`），以及 Lab 2 附加题 `seccomp_ctl` / `seccomp_getlog` 系统调用白名单与审计日志。

## 提交记录（相对基线）

```text
bcf58b4 docs: preserve Lab2 seccomp study annotations
9a7675a Complete Lab2 seccomp management and child accounting
9a37c76 Merge remote-tracking branch 'origin/syscall' into syscall
a712a2e Implement lab2 process syscalls and seccomp
```

## 变更文件统计

```text
 kernel/defs.h    |  2 +-
 kernel/proc.c    | 53 ++++++++++++++++++++++++++++++++++++++++++++++++++--
 kernel/proc.h    |  6 ++++++
 kernel/syscall.c | 17 ++++++++++++++++-
 kernel/sysproc.c | 57 ++++++++++++++++++++++++++++++++++++++++++++++++++++++--
 5 files changed, 129 insertions(+), 6 deletions(-)
```

## 切换到该分支与验证

```bash
git switch syscall
git diff syscall-26-fall-v2..syscall
make grade && make grade-extra
```
