# `syscall`

- Branch: [`syscall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall) (`bcf58b4`)
- `base`: [`syscall-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall-26-fall-v2) (`0207e30`)
- diff: [compare](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/syscall-26-fall-v2...syscall) · [`commit.patch`](./commit.patch)

`syscall`, `child_count`, `seccomp_ctl` / `seccomp_getlog`

```text
bcf58b4 docs: preserve Lab2 seccomp study annotations
9a7675a Complete Lab2 seccomp management and child accounting
9a37c76 Merge remote-tracking branch 'origin/syscall' into syscall
a712a2e Implement lab2 process syscalls and seccomp
```

```text
 kernel/defs.h    |  2 +-
 kernel/proc.c    | 53 ++++++++++++++++++++++++++++++++++++++++++++++++++--
 kernel/proc.h    |  6 ++++++
 kernel/syscall.c | 17 ++++++++++++++++-
 kernel/sysproc.c | 57 ++++++++++++++++++++++++++++++++++++++++++++++++++++++--
 5 files changed, 129 insertions(+), 6 deletions(-)
```
