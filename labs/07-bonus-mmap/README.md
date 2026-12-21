# Bonus — Memory-Mapped Files (mmap)

- **源码分支**：[`mmap`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap)
- **基线 Tag**：[`mmap-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap-base)（`82bc3d5`）
- **当前提交**：`9e79562`
- **在线 Diff 对比**：[compare/mmap-base...mmap](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/mmap-base...mmap)
- **评测/验收状态**：140/140（已验收）
- **本目录补丁**：[`commit.patch`](./commit.patch)

## 核心内容

基于 `xv6-labs-2020` 实现 `mmap` / `munmap` 延迟映射与按需缺页加载、VMA 管理（`MAP_SHARED` / `MAP_PRIVATE`）、只写页权限修复、`fork`/`exit` VMA 继承与脏页回写。

## 提交记录（相对基线）

```text
9e79562 docs: annotate xv6 mmap implementation
b704310 Fix write-only mmap page permissions
4cb64ba Implement mmap and munmap
```

## 变更文件统计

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

## 切换到该分支与验证

```bash
git switch mmap
git diff mmap-base..mmap
make grade
```
