# `pgtbl`

- Branch: [`pgtbl`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl) (`9134afe`)
- `base`: [`pgtbl-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl-26-fall) (`6e312f7`)
- diff: [compare](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/pgtbl-26-fall...pgtbl) · [`commit.patch`](./commit.patch)

`vmprint`, per-process kernel page tables, `vmcopyin`

```text
9134afe save pgtbl progress
1f5f382 add notes to vmcopyin.c and now I can understand that
5f950cb add notes to kernel/vm.c vmprint_walk
1b247b3 add notes to kernel/riscv.h
8b4e8f3 lab4: wire direct user memory access
8f2321b lab4: implement vmprint and private kernel page tables
```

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
