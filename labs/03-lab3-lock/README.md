# Lab 3 — `lock`

- 分支：[`lock`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock)（`5072a05`）
- `base`：[`lock-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock-26-fall-v2)（`ce41e37`）
- diff：[compare/lock-26-fall-v2...lock](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/lock-26-fall-v2...lock) · [`commit.patch`](./commit.patch)
- 结果：70/70, Bonus 30/30

## 内容

per-CPU `kalloc`（含窃取）、分桶 `bio`；Bonus: AI 模型分片缓存、KV 持久化、多 worker、异步 KV prefetch。

## 提交

```text
5072a05 docs: preserve Lab3 AI inference study annotations
7f81d4e Implement Lab3 scalable locks and AI inference paths
```

## diff

```text
 kernel/bio.c               | 149 +++++++++++++++++++++++++++------------------
 kernel/kalloc.c            |  51 +++++++++++++---
 time.txt                   |   1 +
 user/ai_student.c          |   6 +-
 user/ai_student_kv.c       | 110 ++++++++++++++++++++++-----------
 user/ai_student_model.c    |  71 +++++++++++++++------
 user/ai_student_prefetch.c | 140 +++++++++++++++++++++++++++++++++++-------
 7 files changed, 382 insertions(+), 146 deletions(-)
```

## 测试

```bash
make grade
make grade-ai
```
