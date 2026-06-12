# test_apo

微软 Audio Processing Object (APO) - 左右声道切换效果器

## 功能说明

这是一个将立体声音频的左右声道互换的 APO DLL。通过 `regsvr32` 以全局方式注册，适合独立发布、可复用的音效组件。

## 项目文件

- `ChannelSwapAPO.h` - APO 头文件，定义 COM 接口和类
- `ChannelSwapAPO.cpp` - APO 实现文件，包含核心声道交换逻辑
- `ChannelSwapAPO.def` - DLL 导出定义文件
- `ChannelSwapAPO.vcxproj` - Visual Studio 2022 项目文件
- `ChannelSwapAPO.sln` - Visual Studio 解决方案文件

## 编译要求

- Windows SDK 10.0 或更高版本
- Visual Studio 2022 (v143 工具集)
- 支持 Win32 和 x64 平台

## 编译步骤

1. 使用 Visual Studio 2022 打开 `ChannelSwapAPO.sln`
2. 选择配置（Debug/Release）和平台（Win32/x64）
3. 生成解决方案 (Ctrl+Shift+B)

或使用 MSBuild 命令行：

```bash
msbuild ChannelSwapAPO.sln /p:Configuration=Release /p:Platform=x64
```

## 安装与注册

### 注册 APO

以**管理员身份**运行命令提示符，执行：

```cmd
regsvr32 ChannelSwapAPO.dll
```

### 注销 APO

```cmd
regsvr32 /u ChannelSwapAPO.dll
```

## 在 Windows 中启用

1. 右键点击任务栏音量图标 → 选择"声音设置"
2. 点击"更多声音设置"打开声音控制面板
3. 双击正在使用的播放设备（如扬声器）
4. 切换到"增强"选项卡
5. 勾选 "Channel Swap APO"
6. 点击"应用"和"确定"

## 技术细节

### APO GUID

```
CLSID: {E5C4F8A1-3B2D-4C9E-8F7A-1D2E3F4A5B6C}
```

### 支持的音频格式

- PCM (WAVE_FORMAT_PCM)
- IEEE Float (WAVE_FORMAT_IEEE_FLOAT)
- 扩展格式 (WAVE_FORMAT_EXTENSIBLE)
- 仅限立体声 (2 声道)

### 延迟

零延迟处理，适用于实时音频流。

## 注意事项

1. **管理员权限**：注册 DLL 需要管理员权限
2. **驱动签名**：在 64 位 Windows 上，系统可能要求 DLL 具有有效的数字签名
3. **兼容性**：仅适用于立体声音频，多声道音频不会被处理
4. **测试**：建议在开发环境中充分测试后再部署到生产环境

## 故障排除

### regsvr32 失败

- 确保以管理员身份运行
- 确认 DLL 路径正确
- 检查是否有依赖项缺失

### 设备属性中不显示

- 确认 DLL 已正确注册
- 重启音频服务或重新插拔音频设备
- 检查设备是否支持 APO 增强效果

## 许可证

本项目代码可作为参考示例自由使用和修改。 
