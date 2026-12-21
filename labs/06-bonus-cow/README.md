# Bonus — `cow`

- 分支：[`cow`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow)（`b392a44`）
- `base`：[`cow-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow-base)（`f7e8bfc`）
- diff：[compare/cow-base...cow](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/cow-base...cow) · [`commit.patch`](./commit.patch)
- 结果：110/110

## 内容

Copy-on-Write `fork`：页引用计数、`PTE_COW`、缺页分配拷贝、`copyout`。

## 提交

```text
b392a44 docs: annotate xv6 copy-on-write implementation
32af313 Implement copy-on-write fork
```

## diff

```text
 Makefile        |  1 +
 kernel/defs.h   |  3 +++
 kernel/kalloc.c | 63 +++++++++++++++++++++++++++++++++++++++-------
 kernel/riscv.h  | 15 +++++++++++
 kernel/start.c  |  4 +++
 kernel/trap.c   |  8 ++++++
 kernel/vm.c     | 78 +++++++++++++++++++++++++++++++++++++++++++++++++--------
 time.txt        |  1 +
 8 files changed, 154 insertions(+), 19 deletions(-)
```

## 测试

```bash
make grade
```
