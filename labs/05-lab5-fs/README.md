# Lab 5 — User-Land Filesystem & Bonus #1–#4 (fs)

- **源码分支**：[`fs`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs)
- **基线 Tag**：[`fs-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs-base)（`86196a9`）
- **当前提交**：`03a4cc8`
- **在线 Diff 对比**：[compare/fs-base...fs](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/fs-base...fs)
- **评测/验收状态**：34/34 · Bonus 全通过
- **本目录补丁**：[`commit.patch`](./commit.patch)

## 核心内容

基于 FUSE 实现 `demo` 与按需分配 EXT2 风格 `newfs`；附加题一：读写/截断、删除、重命名、硬链接、一级/二级间接块（1MiB+）；附加题二：**CheckpointFS** 版本快照与恢复；附加题三：**VectorFS** `/.search/<query>/` Top-10 虚拟软链接检索；附加题四：80MiB `newfs` 盘上 5 轮真实 MNIST 训练与重挂载 SHA256 一致性校验。

## 提交记录（相对基线）

```text
03a4cc8 docs(fs): add Lab 5 completion overview to README
70af8cf docs: label Lab5 bonus implementations and preserve study notes
2763d33 docs: preserve Lab5 VectorFS study annotations
6c50ad7 docs: preserve Lab5 CheckpointFS study annotations
5d22bf2 Remove redundant local workflow notes
4a7e77c Extend Lab5 with persistent I/O, indirect blocks, CheckpointFS and VectorFS
6bf3058 Implement Lab5 demo and demand-allocated EXT2-style filesystem
```

## 变更文件统计

```text
 .gitignore                              |  10 +
 LAB5_VARIANT                            |   1 +
 Makefile                                |   9 +
 README.md                               |  17 +-
 driver/user_ddriver/ddriver.c           |   2 +
 fs/demo/CMakeLists.txt                  |   4 +-
 fs/demo/src/main.c                      |  28 ++-
 fs/newfs/.vscode/c_cpp_properties.json  |  16 ++
 fs/newfs/.vscode/launch.json            |  36 +++
 fs/newfs/.vscode/tasks.json             |  23 ++
 fs/newfs/CMake/FindFUSE.cmake           |  37 +++
 fs/newfs/CMakeLists.txt                 |  35 +++
 fs/newfs/README.md                      |  13 +
 fs/newfs/bonus/README.md                | 103 ++++++++
 fs/newfs/bonus/include/bonus.h          |  60 +++++
 fs/newfs/bonus/include/checkpointfs.h   | 113 +++++++++
 fs/newfs/bonus/include/vectorfs.h       | 163 ++++++++++++
 fs/newfs/bonus/src/bonus.c              | 315 ++++++++++++++++++++++++
 fs/newfs/bonus/src/checkpoint_support.c | 422 ++++++++++++++++++++++++++++++++
 fs/newfs/bonus/src/path.c               |  87 +++++++
 fs/newfs/bonus/src/vector_support.c     | 399 ++++++++++++++++++++++++++++++
 fs/newfs/bonus/tests/run_bonus.py       | 311 +++++++++++++++++++++++
 fs/newfs/bonus/tools/checkpointctl.py   |  78 ++++++
 fs/newfs/bonus/tools/searchpath.py      |  26 ++
 fs/newfs/include/ddriver.h              |  63 +++++
 fs/newfs/include/ddriver_ctl_user.h     |  21 ++
 fs/newfs/include/fs.layout              |   2 +
 fs/newfs/include/newfs.h                |  52 ++++
 fs/newfs/include/types.h                |  48 ++++
 fs/newfs/src/checkpointfs.c             |  96 ++++++++
 fs/newfs/src/newfs.c                    |  85 +++++++
 fs/newfs/src/newfs_core.c               | 391 +++++++++++++++++++++++++++++
 fs/newfs/src/newfs_extra.c              | 169 +++++++++++++
 fs/newfs/src/vectorfs.c                 | 124 ++++++++++
 fs/newfs/tests/checkbm/README.md        | 116 +++++++++
 fs/newfs/tests/checkbm/checkbm.py       | 265 ++++++++++++++++++++
 fs/newfs/tests/checkbm/golden-sfs.json  |   7 +
 fs/newfs/tests/checkbm/golden.json      |  10 +
 fs/newfs/tests/fs_test.sh               | 172 +++++++++++++
 fs/newfs/tests/main.sh                  | 244 ++++++++++++++++++
 fs/newfs/tests/mtrain/Makefile          |  18 ++
 fs/newfs/tests/mtrain/data_setup.py     |  80 ++++++
 fs/newfs/tests/mtrain/engine.py         | 110 +++++++++
 fs/newfs/tests/mtrain/eval.py           |  40 +++
 fs/newfs/tests/mtrain/model.py          |  50 ++++
 fs/newfs/tests/mtrain/train.py          |  45 ++++
 fs/newfs/tests/mtrain/utils.py          |  33 +++
 fs/newfs/tests/stages/cp.sh             |  73 ++++++
 fs/newfs/tests/stages/ls.sh             |  64 +++++
 fs/newfs/tests/stages/mkdir.sh          |  27 ++
 fs/newfs/tests/stages/mount.sh          |  16 ++
 fs/newfs/tests/stages/remount.sh        | 125 ++++++++++
 fs/newfs/tests/stages/rw.sh             |  42 ++++
 fs/newfs/tests/stages/touch.sh          |  33 +++
 fs/newfs/tests/test.sh                  |  78 ++++++
 scripts/grade.sh                        |  51 ++++
 scripts/test_edges.py                   |  80 ++++++
 scripts/test_model.py                   |  48 ++++
 58 files changed, 5173 insertions(+), 13 deletions(-)
```

## 切换到该分支与验证

```bash
git switch fs
git diff fs-base..fs
docker exec lab5-fs bash -lc 'cd /workspace/user-land-filesystem && make grade'
```
