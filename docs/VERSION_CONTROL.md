# 版本控制与 UE 恢复

使用当前仓库已有提交身份，主分支为 main。每项任务验收后单独提交，先下载并合入 GitHub 上尚未同步的提交和所需 LFS 对象，再将该任务推送到 GitHub。

1. 推送前执行 `git fetch origin main`，核对本地与 `origin/main` 的差异，并恢复上游变更所需的 LFS 对象。
2. 可以快进时只做 fast-forward 更新。双方已分叉时在隔离工作树合并并核对冲突，保留两边的提交。
3. 通过提交前检查后执行 `git push origin main`。用 `git ls-remote origin refs/heads/main` 核对 GitHub 上的提交。任务新增或更改 LFS 资源时，从独立克隆复核下载和哈希。

只允许 fast-forward pull，禁止 force push 和修改全局 Git 配置。

`.uasset`、`.umap`、`.fbx`、`.wav`、`.exr`、`.psd` 通过 `.gitattributes` 使用 Git LFS。自建小型 Wavefront `.obj` 导入源是文本模型数据，固定 LF；独立工程参数/基线固定 LF，不能改换行或期望值掩盖字节比较失败。

克隆前准备 Git LFS，克隆后执行：

```powershell
git clone https://github.com/nh511/Snooke.git
cd Snooke
git lfs install --local
git lfs pull
git lfs fsck --objects
node tools/ue/verify_resource_layout.cjs
node tools/ue/verify_lfs_packages.cjs
git status --short
```

若保留了 LFS 指针，文件虽以 uasset/umap 命名也不是 UE 资源；先恢复 LFS，再启动 Editor。哈希校验器逐个比较提交中 LFS 指针记录的 SHA-256/大小，拒绝未恢复或损坏的文件，不修改文件。

资源布局 CTest 的 `ue_lfs_packages` 需要已提交的资源和 Git 仓库上下文；只在资源恢复/版本控制检查中运行，不加入独立核心 CTest，源码归档仍可独立构建核心。资源规范与引擎加载入口见 [UE_RESOURCE_LAYOUT.md](UE_RESOURCE_LAYOUT.md)。

UE5.8.4 的生成命令、VS2022/MSVC/SDK/.NET SDK 版本见 [FND-002 证据](evidence/fnd002-20261130.md)。新机器必须核实实际完整引擎版本，并使用官方关联工具；不能把 EngineAssociation 的 5.8 字符串当作补丁版本证明。Plugin 描述、Target.cs、Build.cs 和入口源码从 Git 恢复，不复制旧 Binaries/Intermediate。

不提交 build、build-evidence、UE Binaries、Intermediate、DerivedDataCache、Saved、.vs、.sln/.slnx、本地配置或缓存。推送前必须检查 git status、git diff --check、git lfs status 和密钥/口令扫描。不要提交本机服务令牌。

独立核心入口：`powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/Test-Current.ps1 -Run clean-core -CMake E:\CMake\bin\cmake.exe`。生成目录不需要从旧电脑复制。

2026-11-30 的独立干净克隆、指针到真实资源的恢复、UE 工程生成/编译/编辑器加载验收记录在 [FND-004 证据](evidence/fnd004-20261130.md)。本地恢复与 GitHub HTTPS 发布后的恢复分开记录；LFS 属性或本地文件传输不代表已验证 GitHub LFS 服务。
