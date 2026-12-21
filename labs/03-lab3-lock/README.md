# Lab 3 — Scalable Locks & AI Inference Bonus (lock)

- **源码分支**：[`lock`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock)
- **基线 Tag**：[`lock-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock-26-fall-v2)（`ce41e37`）
- **当前提交**：`5072a05`
- **在线 Diff 对比**：[compare/lock-26-fall-v2...lock](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/lock-26-fall-v2...lock)
- **评测/验收状态**：70/70 · Bonus 30/30
- **本目录补丁**：[`commit.patch`](./commit.patch)

## 核心内容

重构每 CPU `kalloc` 空闲链表（含跨 CPU 无死锁窃取）与分桶 `bio` 缓冲区缓存；完成 Lab 3 附加题 AI 推理服务：模型/embedding 分片缓存、KV 持久化恢复、多 worker 输出等价与性能优化、异步 KV cache-aware prefetch。

## 提交记录（相对基线）

```text
5072a05 docs: preserve Lab3 AI inference study annotations
7f81d4e Implement Lab3 scalable locks and AI inference paths
```

## 变更文件统计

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

## 切换到该分支与验证

```bash
git switch lock
git diff lock-26-fall-v2..lock
make grade && make grade-ai
```
