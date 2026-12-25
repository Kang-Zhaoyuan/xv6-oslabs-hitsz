# `lock`

- Branch: [`lock`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock) (`5072a05`)
- `base`: [`lock-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock-26-fall-v2) (`ce41e37`)
- diff: [compare](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/lock-26-fall-v2...lock) · [`commit.patch`](./commit.patch)

per-CPU `kalloc`, bucketed `bio`, AI model cache, KV persistence, multi-worker, KV prefetch

```text
5072a05 docs: preserve Lab3 AI inference study annotations
7f81d4e Implement Lab3 scalable locks and AI inference paths
```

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
