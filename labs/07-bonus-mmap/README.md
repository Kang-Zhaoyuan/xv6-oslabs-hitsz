# Bonus — `mmap`

- 分支：[`mmap`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap)（`9e79562`）
- `base`：[`mmap-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap-base)（`82bc3d5`）
- diff：[compare/mmap-base...mmap](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/mmap-base...mmap) · [`commit.patch`](./commit.patch)
- 结果：140/140

## 内容

`mmap` / `munmap`：VMA 管理、按需缺页加载、`fork`/`exit` 继承、脏页回写。

## 提交

```text
9e79562 docs: annotate xv6 mmap implementation
b704310 Fix write-only mmap page permissions
4cb64ba Implement mmap and munmap
```

## diff

```text
 Makefile         |   6 ++
 kernel/defs.h    |   5 ++
 kernel/exec.c    |   1 +
 kernel/proc.c    |  12 +++
 kernel/proc.h    |  15 ++++
 kernel/riscv.h   |  15 ++++
 kernel/start.c   |   4 +
 kernel/syscall.c |   4 +
 kernel/syscall.h |   2 +
 kernel/sysfile.c | 259 +++++++++++++++++++++++++++++++++++++++++++++++++++++++
 kernel/trap.c    |  12 +++
 time.txt         |   1 +
 user/user.h      |   2 +
 user/usys.pl     |   2 +
 14 files changed, 340 insertions(+)
```

## 测试

```bash
make grade
```
