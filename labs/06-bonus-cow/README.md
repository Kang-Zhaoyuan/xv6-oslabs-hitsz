# Bonus — Copy-on-Write Fork (cow)

- **源码分支**：[`cow`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow)
- **基线 Tag**：[`cow-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow-base)（`f7e8bfc`）
- **当前提交**：`b392a44`
- **在线 Diff 对比**：[compare/cow-base...cow](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/cow-base...cow)
- **评测/验收状态**：110/110（已验收）
- **本目录补丁**：[`commit.patch`](./commit.patch)

## 核心内容

基于 `xv6-labs-2020` 实现写时复制 `fork`：物理页引用计数（`kalloc.c`）、`PTE_COW` 标记与只读降权、缺页异常按需分配拷贝及 `copyout` 写时复制处理。

## 提交记录（相对基线）

```text
b392a44 docs: annotate xv6 copy-on-write implementation
32af313 Implement copy-on-write fork
```

## 变更文件统计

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

## 切换到该分支与验证

```bash
git switch cow
git diff cow-base..cow
make grade
```
