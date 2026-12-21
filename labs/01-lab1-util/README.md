# Lab 1 — Unix Utilities (util)

- **源码分支**：[`util`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util)
- **基线 Tag**：[`util-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util-26-fall)（`5aeed89`）
- **当前提交**：`8ffc225`
- **在线 Diff 对比**：[compare/util-26-fall...util](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/util-26-fall...util)
- **评测/验收状态**：已通过
- **本目录补丁**：[`commit.patch`](./commit.patch)

## 核心内容

实现 `sleep`、`pingpong`、`find` 等基础用户态工具并接入 `Makefile`；已清理个人调试脚本 `commands.gdb`。

## 提交记录（相对基线）

```text
8ffc225 chore(util): remove personal gdb debug script
7904fd8 complete lab1 util
```

## 变更文件统计

```text
 Makefile        |  3 +++
 user/find.c     | 73 +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 user/pingpong.c | 49 ++++++++++++++++++++++++++++++++++++++
 user/sleep.c    | 16 +++++++++++++
 4 files changed, 141 insertions(+)
```

## 切换到该分支与验证

```bash
git switch util
git diff util-26-fall..util
./grade-lab-util
```
