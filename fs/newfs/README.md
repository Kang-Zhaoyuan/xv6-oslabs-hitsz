# Lab5 newfs

基础版：1024B 逻辑块；超级块、inode 位图、数据位图、128 块 inode 区、数据区；1024 个固定 128B inode；每个目录项 132B；空文件不分配数据块，目录随子项增长按需分配。必做版本使用六个直接块，不生成 `.`、`..`。

附加版：普通文件读写、truncate、unlink/rmdir、覆盖 rename、硬链接及链接计数；打开的普通文件在 unlink 后继续可用；6 个直接指针、1 个一级间接指针和 1 个二级间接指针；扩容失败回收新增块，缩容清理尾部及空索引块。缓存按需读取、脏块写回，不预占文件最大容量。

CheckpointFS 使用独立复制保存历史，用新副本与工作文件硬链接形成可写分支；VectorFS 使用教师编码、缓存和路径工具，按原始分数降序及路径字典序排序前十项。

构建：`make`。评分：`make grade`，默认范围由仓库根目录 `LAB5_VARIANT` 指定。需要 Linux FUSE2、CMake、GCC、Python3；额外模型测试需要 PyTorch、torchvision、numpy，可用 `LAB5_MODEL_PYTHON` 指定解释器。必须在专用容器中运行旧基础测评，评分器发现已有个人 `~/ddriver` 时会拒绝擦除它。

模型材料直接来自官方 `model` 分支 `960b25e`，保留最新主分支框架；80MiB 盘使用单独构建目录和 `-DLAB5_DISK_MB=80`。4MiB 布局由 `include/fs.layout` 描述；80MiB 布局的数据位图占 10 块，inode 区从第 12 块起，其余保持一致。

已实现卸载持久化与 fsync，未提供日志或掉电事务保证。教师驱动 seek/IO 共享位置，主程序统一启用单线程 FUSE 回调。
