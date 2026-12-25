# xv6-oslabs-hitsz

HITSZ operating systems lab archive (xv6-riscv and FUSE).

| Directory | Branch | Scope | `base` | diff |
| :--- | :--- | :--- | :--- | :--- |
| [`01-lab1-util`](./labs/01-lab1-util/) | [`util`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util) | `sleep`, `pingpong`, `find` | [`util-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/util-26-fall) | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/util-26-fall...util) |
| [`02-lab2-syscall`](./labs/02-lab2-syscall/) | [`syscall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall) | `syscall`, `seccomp` | [`syscall-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/syscall-26-fall-v2) | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/syscall-26-fall-v2...syscall) |
| [`03-lab3-lock`](./labs/03-lab3-lock/) | [`lock`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock) | `kalloc`/`bio`, AI inference | [`lock-26-fall-v2`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/lock-26-fall-v2) | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/lock-26-fall-v2...lock) |
| [`04-lab4-pgtbl`](./labs/04-lab4-pgtbl/) | [`pgtbl`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl) | `vmprint`, kernel page tables, `vmcopyin` | [`pgtbl-26-fall`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/pgtbl-26-fall) | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/pgtbl-26-fall...pgtbl) |
| [`05-lab5-fs`](./labs/05-lab5-fs/) | [`fs`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs) | `newfs`, CheckpointFS, VectorFS, MNIST | [`fs-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/fs-base) | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/fs-base...fs) |
| [`06-bonus-cow`](./labs/06-bonus-cow/) | [`cow`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow) | Copy-on-Write `fork` | [`cow-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/cow-base) | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/cow-base...cow) |
| [`07-bonus-mmap`](./labs/07-bonus-mmap/) | [`mmap`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap) | `mmap` / `munmap` | [`mmap-base`](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/tree/mmap-base) | [diff](https://github.com/Kang-Zhaoyuan/xv6-oslabs-hitsz/compare/mmap-base...mmap) |

## Upstream

- `util`, `syscall`, `lock`, `pgtbl`: `xv6-oslabs-hitsz`
- `cow`, `mmap`: `xv6-labs-2020`
- `fs`: `user-land-filesystem`

## License

Original contributions: [MITNC-1.0](./LICENSE) (source-available, not OSI open source). Upstream retains its own license (MIT for xv6, GPL-3.0 for `user-land-filesystem`).
