# Lab5 Coding

官方干净基准：`86196a96f8f93db48b08230102985618860f97b9`（origin/main）。主分支 `fs`，基础版 `fs-base`，独立附加版 `fs-extra`。原 xv6 与 MiniOS 仓库保留不动。

## 实现范围

- 基础版：任务一 demo；任务二挂载、卸载、mkdir、touch、ls、五区域布局、按需分配和持久化；教师评分 30/30。
- 附加版：普通文件读写、truncate、unlink、rmdir、覆盖 rename、硬链接、打开文件句柄；一级/二级间接块；CheckpointFS 与 VectorFS；模型分支的 MNIST 训练及重挂载评估。
- 完整版：以上全部。

三份 patch 都针对同一官方基准，使用 `git apply` 独立应用，不是依次叠加。由于官方基准尚未生成 newfs，附加版包含独立运行所需的任务二核心，不包含任务一 demo 的实现修改。教师评分与 bonus 进度的含义不同：30/30、34/34 是旧基础/进阶评分；25 步是 bonus 功能验收进度，不代表课程加分。

## 编译与复测

Lab5 使用 FUSE，原 qemu-ubuntu 未开放 FUSE 设备。本次保留独立的 `lab5-fs` 容器，拥有 /dev/fuse 与 SYS_ADMIN，工作区与原容器共享；未重建原容器或修改其虚拟磁盘。

```powershell
docker exec lab5-fs bash -lc 'cd /workspace/user-land-filesystem && make grade'
```

专用容器内 PyTorch 环境在 `/opt/lab5-python`。其他环境可安装 FUSE2、libfuse-dev、GCC、CMake、Python3，并通过 `LAB5_MODEL_PYTHON` 指定具有 torch、torchvision、numpy、tqdm 的 Python。首次模型测试下载 MNIST，需要网络；缓存默认在 `/tmp/lab5-mnist`。磁盘、挂载点与单次模型构建均自动清理，不把训练数据放进 Git。

评分脚本调用未改变判断逻辑的教师测试，并额外检查实际分数和 fail 输出。旧评分器会重置 ~/ddriver，因此外层脚本发现已有个人磁盘就拒绝执行；请在专用容器内复测。

`fs/newfs/README.md` 说明磁盘布局及设计。4MiB 和 80MiB 的磁盘分别构建；常规布局见 `include/fs.layout`。实现提供卸载持久化与 fsync，不提供掉电日志事务。
