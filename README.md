# vivo Miuix Shader Fix

修复 vivo 上 LSPosed Miuix 寄生管理器在深色模式中的 RuntimeShader 复制问题，涉及圆角裁剪和玻璃效果。模块 ID 为 `vivo_miuix_shader_fix`，当前版本 `v1.5.0`。

## 安装和更新

需要 ARM64、Android 13 或更新版本、Zygisk 和 root 模块管理器。在 KSU / Magisk 中安装 ZIP。

首次安装，或从 1.3.x 升级到此版，需要一次软重启，让 Zygisk 加载新的加载器。安装过程不会自动重启。

加载器启用后，后续修复库更新安装完成，只需彻底结束并重开寄生管理器进程。返回桌面再点开仍可能复用旧进程；旧进程继续使用原来的库。若未来更新涉及 Zygisk 加载器或两者的 ABI，仍需软重启。

禁用模块后，新的进程会跳过修复库，已注入进程要结束后才能撤销内存中的 hook。卸载会删除独立库的私有目录。

## 加载方式

`zygisk/arm64-v8a.so` 是固定加载器，不包含 ART 钩子。只有 `com.android.shell` 且 UID appId 为 2000 的目标进程会请求修复库。加载器在 Zygisk 的 zygote 阶段优先直接打开 `/data/adb/vivo-miuix-shader-fix/payload.so`，校验 root 所有、不可写的 AArch64 ELF 后立即映射到目标进程，再关闭文件描述符；首次安装或运行时文件缺失时，才回退读取模块目录中的 `lib/arm64-v8a/payload.so`。不依赖 FD 跨 specialization 保留，也不使用 root companion、Unix socket 或 SCM_RIGHTS。

安装脚本先校验 SHA-256，再以同目录重命名发布新库。旧进程映射的库不会被截断，下一次进程启动读取新版。目录为 root 私有的 0700，库文件为 0600；不放宽 `/data/adb` 权限。没有定时扫描、保活或轮询任务。

`lib/arm64-v8a/payload.so` 包含 Java 辅助代码、LSPlant、Dobby 与修复逻辑。加载器与修复库之间使用版本化的 ABI 1；未知 ABI、缺失或无效的库会跳过加载。应用进程只安排一次有界的初始化，普通系统 Shell Application 不安装渲染钩子。

修复通过反射识别 Shader 复制方法，仅让 RuntimeShader 的复制返回原对象，其他 Shader 调用原实现。ART 布局通过两个类的 JNI 测试方法交叉检查，不绑定固件版本或 ART 地址。少见的 JNI 参数组合用于避开启动镜像的共享预编译跳板，实际入口仍须严格匹配。

钩子安装后会检查真实 RuntimeShader 调用是否保留对象；通过后在主线程尝试重新创建一次当前获得焦点的管理器页面，处理首屏旧渲染状态。没有获得焦点、正在关闭或已销毁的页面不作处理。LSPosed APK、证书和系统分区不作修改。

## 验证范围

主要环境为 iQOO 15 / OriginOS 6。21.8、24.7、30.14、17.0.0.31 的框架与 ART 样本做过离线对照。未知或歧义布局会拒绝初始化，不能保证未来所有 ART 版本都兼容。

17.1.9.8 / Android 17 已在寄生管理器进程验证加载、RuntimeShader 调用及首屏重建。液态玻璃还受管理器开关和系统模糊状态影响；该系统在热状态达到 3 时关闭模糊，降温后会通知管理器恢复。圆角正常而玻璃停用时，可先用 `wm disable-blur` 和 `dumpsys thermalservice` 核对，无需重复安装本模块。

`tools/` 中保留启动、页面重建及原生加载测试。原生测试覆盖 ELF 校验、UID 2000 和 Shell SELinux 域下加载、原子 A/B 更新和旧映射保留；这些检查不能代替实际寄生管理器的深色渲染验证。首次切换加载器后仍应确认实际页面效果。

## 构建

Windows、Python 3、JDK 21、Android SDK build-tools 36.0.0、NDK 29、CMake 3.28+、Ninja。设置 `JAVA_HOME`、`ANDROID_HOME`，运行 `python build.py`。

构建分别生成加载器与修复库，并写入修复库的 SHA-256 清单。发行版本从 `module/module.prop` 读取；仅调整修复库和版本号不会把版本字符串编进固定加载器。

`vendor/` 包含所需依赖。修改后的 LSPlant 保留完整源码与独立 fork；来源、版本和许可证见 [THIRD_PARTY.md](THIRD_PARTY.md)。允许自行修改并重新链接。

## 许可证

原有代码采用 GPL-3.0-only，Copyright (C) 2026 Axuan。第三方代码遵循各自许可证，见 [THIRD_PARTY.md](THIRD_PARTY.md)。
