# Lab 2 — `syscall`

- 分支：[`syscall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall)（`bcf58b4`）
- `base`：[`syscall-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall-26-fall-v2)（`0207e30`）
- diff：[compare/syscall-26-fall-v2...syscall](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/syscall-26-fall-v2...syscall) · [`commit.patch`](./commit.patch)
- 结果：100/100, Bonus 20/20

## 内容

进程系统调用与 `child_count` 计数；Bonus: `seccomp_ctl` / `seccomp_getlog`。

## 提交

```text
bcf58b4 docs: preserve Lab2 seccomp study annotations
9a7675a Complete Lab2 seccomp management and child accounting
9a37c76 Merge remote-tracking branch 'origin/syscall' into syscall
a712a2e Implement lab2 process syscalls and seccomp
```

## diff

```text
 kernel/defs.h    |  2 +-
 kernel/proc.c    | 53 ++++++++++++++++++++++++++++++++++++++++++++++++++--
 kernel/proc.h    |  6 ++++++
 kernel/syscall.c | 17 ++++++++++++++++-
 kernel/sysproc.c | 57 ++++++++++++++++++++++++++++++++++++++++++++++++++++++--
 5 files changed, 129 insertions(+), 6 deletions(-)
```

## 测试

```bash
make grade
make grade-extra
```
