# Amp-Dissidence 0.1.0

Melancholy Dolphin · Windows x64 · VST3 / Standalone

[下载 Windows x64 发行包（VST3 与独立版，9.1 MiB）](https://github.com/SadBigDolphin/Amp-Dissidence/releases/download/v0.1.0/Amp-Dissidence-0.1.0-Windows-x64.zip) · [版本说明](https://github.com/SadBigDolphin/Amp-Dissidence/releases/tag/v0.1.0) · [参数清单](effect_plugins/Dissidence/parameters.json)

A high-gain solid-state guitar amp simulator for brutal death metal. Shape the low end before distortion with Grip, add punch to palm mutes with Impact, and switch off the built-in 4×12 cabinet to use your own IR loader.

![Amp-Dissidence 主面板](docs/Dissidence.png)

一台为美式残酷死亡金属设计的单通道高增益吉他箱头。音色方向参考 Dying Fetus《Reign Supreme》。晶体管取向的前级与英式封闭 4×12 均使用原创算法，未按实体设备实测校准。

## 开始试奏

- **FL Studio**　解压后将完整的 `Amp-Dissidence.vst3` 文件夹复制到 `C:\Program Files\Common Files\VST3`，保留内部目录。在插件管理器里重新扫描，加载到吉他 DI 所在的混音器轨道。
- **独立版**　打开 `Amp-Dissidence.exe`，在音频设备设置里选择吉他输入和监听输出。先调低监听音量，核对输入后再解除输入静音。
- **第一次调音**　从 01 Civil Unrest 开始。重拨时把 Input 调到约 −12 dBFS，Output 用来配平音量。电平表最右一格亮红表示达到 0 dBFS。插件没有末级限幅，推高均衡或输出时请留出余量。红色电源开关关闭后输出延迟对齐的干声。
- **操作**　上下或左右拖动旋钮和上下栏的数值框，滚轮可调节，双击恢复该项默认值。点击预设名展开列表，左右箭头逐个切换。预设改变八个旋钮和 Mic Position，保留电平、噪声门、箱体开关、电源和过采样。修改后显示 CUSTOM，工程保存实际参数。
- **过采样**　顶栏 OS 默认 Off，点击切换前级 4×。两档与旁通均报告 61 个采样点延迟，在 48 kHz 下约 1.27 ms。切换时预热目标通路并淡入。工程重载保留选择。

## 六组起点

| 预设 | 建议弹法 |
| --- | --- |
| 01 Civil Unrest | 从低弦切分直接切到快速扫拨，检查厚度和颗粒。 |
| 02 Blunt Force | 低把位重拍和留白较多的段落，Impact 较强。 |
| 03 Rapid Dissent | 密集轮拨和跨弦音阶，Grip 抬高，Gain 略收。 |
| 04 Concrete Tomb | 粗颗粒和较深的中频凹陷。 |
| 05 Open Wound | 突出中频，适合单音和延音。 |
| 06 Bare Circuit | 与 01 共用同一组设置，只有 Impact 归零。 |

低弦发糊时先抬 **Grip**，减少进入失真的低频。闷音停得够快但重拍偏轻时加 **Impact**，它根据 DI 起音短暂增强 160 Hz 附近的低中频。**Bass** 调节持续厚度。用 **Mid** 和 **Freq** 选择并调整 300–1600 Hz 的中频。**Master** 推动功放，**Output** 调整最终电平。

**Gate** 默认关闭，从失真前检测，在功放后、箱体前衰减。Threshold 越高，开门所需的输入越强。长音被截断时先降低阈值，再增加 Release。**Cab** 默认开启，Mic Position 从 0% 的中心移向 100% 的边缘，声音逐渐变暗。使用外部 IR 加载器时关闭 Cab。

## 验证与样本

JUCE VST3 测试宿主已扫描并加载 Release 插件，验证 44.1、48、96 kHz 下的单声道及立体声处理。已核对 17 个 APVTS 参数、工程恢复、编辑器关闭时的自动化、两个实例独立运行、门控、箱体旁通、采样率切换与延迟对齐。尚未在 FL Studio 内或用真实吉他 DI 试听。

测试生成的 WAV 为 48 kHz、24 位合成双轨，左右是独立拨弦，不含贝斯和鼓。每段依次为低弦切分、十六分音符、跨弦和高音延音。Impact-ABC 依次为关闭、默认 4、关闭并改用 160 Hz 静态提升。静态增益按第一击的前 70 ms 拟合，三段按双声道 RMS 配平。120 BPM 每段 16.5 秒，210 BPM 每段 9.644 秒。文件名中的 4x 表示过采样。

## 从源码构建

在 Windows x64 上安装 Visual Studio 2026 的 C++ 桌面开发工具和 CMake。克隆仓库并在仓库根目录打开 PowerShell。首次配置时，CMake 会下载固定版本的 JUCE 9.0.7。如果已有 JUCE 源码，可以将其放到仓库根目录的 `JUCE/`，或在配置命令中添加 `-DJUCE_SOURCE_DIR="D:/path/to/JUCE"`。仅构建插件时可去掉测试选项、两个测试目标和最后两行测试命令。

```powershell
./Enter-DevShell.ps1
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DDISSIDENCE_TESTS=ON
cmake --build build --config Release --target Dissidence_VST3 Dissidence_Standalone DissidenceChecks DissidenceHost --parallel 1 -- /nr:false
./build/effect_plugins/Dissidence/Release/DissidenceChecks.exe
./build/effect_plugins/Dissidence/DissidenceHost_artefacts/Release/DissidenceHost.exe build/effect_plugins/Dissidence/Dissidence_artefacts/Release/VST3/Amp-Dissidence.vst3
```

插件输出位于 `build/effect_plugins/Dissidence/Dissidence_artefacts/Release/`，面板截图和试听文件位于 `build/effect_plugins/Dissidence/checks/`。
