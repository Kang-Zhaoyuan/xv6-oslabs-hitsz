# Lab 1 — `util`

- 分支：[`util`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util)（`8ffc225`）
- `base`：[`util-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util-26-fall)（`5aeed89`）
- diff：[compare/util-26-fall...util](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/util-26-fall...util) · [`commit.patch`](./commit.patch)
- 结果：通过

## 内容

`sleep`、`pingpong`、`find`。

## 提交

```text
8ffc225 chore(util): remove personal gdb debug script
7904fd8 complete lab1 util
```

## diff

```text
 Makefile        |  3 +++
 user/find.c     | 73 +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 user/pingpong.c | 49 ++++++++++++++++++++++++++++++++++++++
 user/sleep.c    | 16 +++++++++++++
 4 files changed, 141 insertions(+)
```

## 测试

```bash
./grade-lab-util
```
