# xv6-oslabs-hitsz

HITSZ 操作系统实验归档。7 个分支来自 3 条上游历史，各自保留分支；`main` 仅存放索引与 `commit.patch`。

## 分支

| # | 目录 | 分支 | 内容 | `base` | 结果 | diff |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| 01 | [`labs/01-lab1-util`](./labs/01-lab1-util/) | [`util`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util) | Lab 1 — `sleep`, `pingpong`, `find` | [`util-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util-26-fall) | 通过 | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/util-26-fall...util) |
| 02 | [`labs/02-lab2-syscall`](./labs/02-lab2-syscall/) | [`syscall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall) | Lab 2 — `syscall`, Bonus: `seccomp` | [`syscall-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall-26-fall-v2) | 100/100, Bonus 20/20 | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/syscall-26-fall-v2...syscall) |
| 03 | [`labs/03-lab3-lock`](./labs/03-lab3-lock/) | [`lock`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock) | Lab 3 — `kalloc`/`bio`, Bonus: AI 推理 | [`lock-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock-26-fall-v2) | 70/70, Bonus 30/30 | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/lock-26-fall-v2...lock) |
| 04 | [`labs/04-lab4-pgtbl`](./labs/04-lab4-pgtbl/) | [`pgtbl`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl) | Lab 4 — `vmprint`, 内核页表, `vmcopyin` | [`pgtbl-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl-26-fall) | 通过 | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/pgtbl-26-fall...pgtbl) |
| 05 | [`labs/05-lab5-fs`](./labs/05-lab5-fs/) | [`fs`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs) | Lab 5 — `newfs`, Bonus #1–#4 | [`fs-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs-base) | 34/34, Bonus 通过 | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/fs-base...fs) |
| 06 | [`labs/06-bonus-cow`](./labs/06-bonus-cow/) | [`cow`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow) | Bonus — Copy-on-Write `fork` | [`cow-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow-base) | 110/110 | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/cow-base...cow) |
| 07 | [`labs/07-bonus-mmap`](./labs/07-bonus-mmap/) | [`mmap`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap) | Bonus — `mmap` / `munmap` | [`mmap-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap-base) | 140/140 | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/mmap-base...mmap) |

## 上游

- `util`, `syscall`, `lock`, `pgtbl`: `xv6-oslabs-hitsz`
- `cow`, `mmap`: `xv6-labs-2020`
- `fs`: `user-land-filesystem`（无共同祖先）

## 使用

```bash
git switch <branch>
git diff <base>..<branch>
```
