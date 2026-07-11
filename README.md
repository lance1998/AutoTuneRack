# AutoTune Rack - 实时自动调音 VST3 插件

一个基于 JUCE 8 + YIN + TD-PSOLA 的实时音高修正 VST3 插件，支持 T-Pain 机器人效果和自然透明修正两种模式，专为 Monster Audio 等机架软件设计。

## 功能特性

- **实时音高检测**：YIN 算法，低延迟，抗噪性强
- **TD-PSOLA 变调**：时域基频同步叠加，保持音色自然
- **共振峰修正**：LPC（线性预测编码）分离频谱包络，变调不变共振峰
- **双模式**：
  - Retune Speed = 0 → 机器人效果（T-Pain 风格）
  - Retune Speed > 0 → 自然修正（透明修正）
- **14 种音阶**：Chromatic / Major / Minor / Pentatonic / Blues / Dorian / Phrygian / Lydian / Mixolydian / Harmonic Minor / Melodic Minor / Chromatic(+octave) / Major Pentatonic / Minor Pentatonic
- **12 个调性**：C / C# / D ... / B
- **5 种输入类型**：Soprano / Alto / Tenor / Bass / Instrument（对应不同基频范围）
- **实时音高显示**：UI 显示检测到的音高和目标音高

## 参数说明

| 参数 | 范围 | 说明 |
|------|------|------|
| Retune Speed | 0-100 ms | 0 = 机器人效果，越大越自然 |
| Correction | 0-100% | 修正强度，0% = 不修正，100% = 完全修正到目标音 |
| Dry/Wet | 0-100% | 干湿混合 |
| Scale | 14 种 | 音阶类型 |
| Key | 12 种 | 调性 |
| Input Type | 5 种 | 输入声部类型（决定基频检测范围） |
| Formant Correct | ON/OFF | 共振峰保持（ON = 变调不变音色） |
| Bypass | ON/OFF | 旁路 |

## 项目结构

```
AutoTunePlugin/
├── CMakeLists.txt              # CMake 构建配置
├── Source/
│   ├── Parameters.h            # 参数定义、音阶表、枚举
│   ├── PluginProcessor.h/.cpp  # JUCE AudioProcessor 实现
│   ├── PluginEditor.h/.cpp     # JUCE UI 实现
│   └── dsp/
│       ├── PitchDetector.h/.cpp      # YIN 音高检测
│       ├── ScaleMapper.h/.cpp        # 音阶映射
│       ├── PsolaPitchShifter.h/.cpp  # TD-PSOLA 变调
│       ├── FormantCorrector.h/.cpp   # LPC 共振峰修正
│       └── Autotuner.h/.cpp          # DSP 集成处理器
└── third_party/
    └── JUCE/                   # JUCE 8 框架（git submodule）
```

## 在 Windows 上构建

### 前置条件

1. **Visual Studio 2022**（含 C++ 桌面开发工作负载）
   - 下载：https://visualstudio.microsoft.com/
   - 安装时勾选「使用 C++ 的桌面开发」

2. **CMake 3.22+**
   - 下载：https://cmake.org/download/
   - 安装时勾选「Add to PATH」

3. **Git**
   - 下载：https://git-scm.com/

### 构建步骤

```powershell
# 1. 克隆项目（含 JUCE 子模块）
git clone --recurse-submodules <your-repo-url> AutoTunePlugin
cd AutoTunePlugin

# 如果已克隆但忘记子模块：
git submodule update --init --recursive

# 2. CMake 配置（使用 VS 2022 生成器）
cmake -B build -G "Visual Studio 17 2022" -A x64

# 3. 编译（Release 模式，体积更小、性能更好）
cmake --build build --config Release -j

# 4. 构建产物位置
# VST3:  build/AutoTuneRack_artefacts/Release/VST3/AutoTune Rack.vst3
# 独立版: build/AutoTuneRack_artefacts/Release/Standalone/AutoTune Rack.exe
```

构建完成后，CMake 会自动将 VST3 复制到系统 VST3 目录：
- `C:\Program Files\Common Files\VST3\AutoTune Rack.vst3`

## 在 Monster Audio 中使用

### 安装插件

1. 确认 VST3 文件位于：`C:\Program Files\Common Files\VST3\AutoTune Rack.vst3`
2. 打开 Monster Audio
3. 进入 **设置 → VST 插件管理**
4. 点击 **扫描插件**（确保扫描路径包含 `C:\Program Files\Common Files\VST3`）
5. 扫描完成后，"AutoTune Rack" 应出现在插件列表中

### 机架配置

1. 在 Monster Audio 机架中添加一个新轨道
2. 在轨道的插入效果链中加载 **AutoTune Rack**
3. 连接麦克风到该轨道输入
4. 设置参数：
   - **机器人效果**：Retune Speed = 0, Correction = 100%, Dry/Wet = 100%
   - **自然修正**：Retune Speed = 20-50ms, Correction = 80%, Formant = ON
5. 将轨道输出连接到声卡输出

### 现场演出建议

| 场景 | Retune Speed | Correction | Formant | 说明 |
|------|-------------|------------|---------|------|
| T-Pain 机器人 | 0 ms | 100% | OFF | 硬修正，电音感 |
| 轻度修正 | 30-50 ms | 60-80% | ON | 自然，偶尔修正 |
| 重度修正 | 10-20 ms | 90% | ON | 明显修正但保留人声感 |
| 纯合唱 | 0 ms | 100% | ON | 完美音准，保留共振峰 |

## 技术架构

### DSP 处理链

```
Input → [YIN Pitch Detection] → [Scale Mapping] → [Retune Speed Smoothing]
      → [LPC Inverse Filter] → [TD-PSOLA Pitch Shift] → [LPC Resynthesis]
      → [Dry/Wet Mix] → Output
```

### 延迟

插件固有延迟为 1024 samples（约 23ms @ 44.1kHz），由 TD-PSOLA 算法的分析窗口决定。
插件通过 `setLatencySamples()` 将延迟上报给宿主，Monster Audio 会自动进行延迟补偿。

### 线程安全

- 所有参数通过 `APVTS`（AudioProcessorValueTreeState）的 `getRawParameterValue()` 原子读取
- 音频线程中无锁、无内存分配
- UI 线程通过 `std::atomic` 读取音高显示数据

## 算法参考

- **YIN 算法**：de Cheveigné, A. & Kawahara, H. (2002). "YIN, a fundamental frequency estimator for speech and music." JASA.
- **TD-PSOLA**：Moulines, E. & Charpentier, F. (1990). "Pitch-synchronous waveform processing techniques." Speech Communication.
- **LPC 共振峰修正**：参考 Autotalent (Tom Baran, GPL2) 的实现思路
- **Retune Speed**：指数平滑，`correctionRatio = 1 - exp(-frameTime / retuneSpeed)`

## 许可证

本项目代码采用 **GPL2** 许可证（因参考了 Autotalent 的算法思路）。
JUCE 框架采用其自身的许可（JUCE 8 为 AGPL3 / 商业双许可）。

## 已知限制

- Linux 构建为开发验证用途，生产环境请在 Windows 上构建
- 当前不支持 MIDI 键盘实时指定目标音高（未来可扩展）
- 共振峰修正在极端变调（>8 半音）时可能产生伪影
