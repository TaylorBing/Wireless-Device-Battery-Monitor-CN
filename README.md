# 无线设备电量监视器 CN：设备类型与独立配色增强

在 Windows 任务栏查看无线鼠标、键盘、耳机、手柄等设备的电量，并为每个设备分别选择图标类型与配色。

## 来源与致谢

本仓库是原项目及中文分支的后续修改版本，**原作者和原汉化作者的代码、提交历史、署名及 GPLv3 授权均予以保留**。

| 层级 | 作者与来源 | 贡献 |
| --- | --- | --- |
| 原项目 | **krisgfx / bimbikri（[@krisgfx9](https://github.com/krisgfx9)）**， [Wireless-Device-Battery-Monitor](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) | Windows 电量监控主体、设备协议与任务栏 / 托盘界面；另有原项目贡献者共同参与 |
| 原中文分支 | **[@fuyue521](https://github.com/fuyue521)**， [Wireless-Device-Battery-Monitor-CN v1.0.8](https://github.com/fuyue521/Wireless-Device-Battery-Monitor-CN/releases/tag/v1.0.8) | 简体中文本地化、中文安装包、单设备与滚轮切换等界面改进 |
| 本次修改 | **[@TaylorBing](https://github.com/TaylorBing)**，2026-12-03，使用 Codex 辅助实现 | 手动设备类型、每设备预设 / 自定义颜色、设置持久化、测试与 MSVC 构建支持 |

本仓库直接基于中文分支 **v1.0.8**（提交 `1f9a39375d6da917443301a2b26d75bae94b55c4`）继续开发，保留该基线的 **450 个历史提交**。其中[中文分支的 `upstream-final` 标签](https://github.com/fuyue521/Wireless-Device-Battery-Monitor-CN/tree/upstream-final)指向原项目提交 `958a60a`，可追溯原项目的 **379 个提交**。历史作者信息未经重写；本次修改追加在其后。

完整署名见 [CONTRIBUTORS.md](CONTRIBUTORS.md)，原中文分支说明原样保存在 [README.upstream.zh-CN.md](README.upstream.zh-CN.md)。本仓库的维护与修改由 TaylorBing 负责。

## 本次新增功能

右键任务栏挂件或托盘图标，指向对应设备名称：

1. **设备类型（图标）**：选择鼠标、键盘、耳机、手柄、手机或其他；选择“自动识别”可恢复驱动报告的类型。
2. **设备配色**：为每个设备分别选择蓝、青、绿、橙、黄、红、紫、粉、银灰九种预设色，或使用 Windows 原生选色器设置 RGB 颜色。无需匹配特定品牌。
3. **保留自动模式**：仍可选择“跟随全局配色”“自动品牌配色”或“系统黑白色”。全局品牌配色开关仅影响选择“跟随全局配色”的设备。
4. **独立保存与即时刷新**：鼠标和键盘的选择互不影响；重启或重新连接后保留设置。取消选色器不会修改设置。

颜色应用于任务栏图标、光晕与电量条，托盘模式使用对应电量条颜色。低电量红色提示及充电提示继续生效。

另外修复接收器 `373B:11D9` 在鼠标接口被 Windows 占用时可能误判成键盘的问题。详细改动、基线及验证范围见 [CHANGELOG.md](CHANGELOG.md)。

Kysona / ATK / VXE 协议鼠标恢复移动或点击时，会按接收器触发电量刷新，避免一直等待一分钟轮询而保留旧的“休眠”状态。查询失败时仍区分设备活动状态和历史电量，不伪造新读数。

## 使用与构建

支持 Windows 10 / 11 x64。首次使用请从本分支源码构建；上游 v1.0.8 的二进制不包含这里新增的选项。当前提交保留上游的版本资源及历史标签，没有把本次增强冒充成上游的新版本。

### MSYS2 / MinGW-w64

在安装了 MinGW-w64 GCC、windres 和 make 的 MSYS2 MINGW64 环境中执行：

```sh
make -j4
make test
python3 scripts/check-lang.py
```

生成的主程序为 `WirelessBattery.exe`。也可使用原有的 `build.bat`；安装包构建方式见 [上游说明](README.upstream.zh-CN.md)。

### Visual Studio / MSVC

需要 Visual Studio Build Tools 的 C++ 工具与 Windows SDK，以及 Python 3。在 **x64 Native Tools Command Prompt** 中执行：

```bat
build-msvc.cmd
scripts\test-appearance-msvc.cmd
python scripts\check-lang.py
```

如果从普通命令行运行，可给两个脚本分别传入本机 `vcvars64.bat` 的完整路径。构建脚本不包含维护者本机的安装路径；生成的主程序位于 `build-msvc\WirelessBattery.exe`。

### 运行

将主程序放到常用目录，并按需将 [HeadsetControl 4.3.0](https://github.com/Sapd/HeadsetControl/releases/tag/4.3.0) 的 `headsetcontrol.exe` 放在主程序同一目录。依赖 HeadsetControl 通道的耳机需要该组件。保留 `LICENSE` 和 `installer/THIRD_PARTY_NOTICES.txt` 等许可说明。

双击主程序即可启动。默认可能一次显示一个设备，鼠标指向挂件后滚轮切换；右键菜单可改为全部并排显示。

## 设置与更新

每设备外观设置位于当前用户注册表 `HKCU\Software\WirelessBattery\DeviceAppearance`，仅影响显示，不修改设备固件或驱动协议。

同一设备的有线与无线接口可能有不同设备键。确认属于同一物理设备后，可在 `HKCU\Software\WirelessBattery\DeviceLinks` 新建字符串值：值名称填连接设备键，值内容填希望保留的主设备键，重启程序生效。关联后共用主设备的图标与颜色；同时有有效读数时优先有线。共享接收器不会被自动全局绑定为某一型号。

电量百分比来自设备固件上报；充电和切换连接时可能跳变。程序显示当前所选来源的上报值，不能据此保证电池实际剩余容量准确到 1%。

目前程序原有“检查更新”仍访问 **fuyue521 中文分支**的发布页。使用上游发行包覆盖主程序，会覆盖这里新增的功能；请保留本仓库的构建产物或从本分支重新构建。

## 验证范围

Windows x64 / MSVC 构建、外观设置测试及语言词条一致性检查通过。本机确认 AULA 无线键盘及 `373B:11D9` 鼠标接收器的设备类型和电量查询正常。其他型号的支持范围继承上游，未宣称对所有设备与固件进行实机验证。

## 许可

继续采用 **GNU GPLv3 或更高版本**，见 [LICENSE](LICENSE)。原作者、原汉化作者、原贡献者与第三方组件的版权声明保持保留。HeadsetControl 的许可与来源见 [第三方声明](installer/THIRD_PARTY_NOTICES.txt)。

本次修改声明：TaylorBing 于 2026-12-03 在 fuyue521 v1.0.8 之上增加设备外观设置及相关修复；具体文件和修改内容见 [CHANGELOG.md](CHANGELOG.md)。
