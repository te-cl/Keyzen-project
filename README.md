# Keyzen 打字课 1.1.0

面向零基础用户的 Windows 打字练习程序。采用 Win32 原生界面，32 位，无需安装运行库，可离线使用。

## 运行

支持 Windows XP SP3、7、10、11。64 位系统可运行 32 位程序。

解压后双击 `start.bat`，或直接双击 `Keyzen.exe`。`data` 目录须与 exe 位于同一目录，其中包含文本与拼音数据。

源码包内含预编译的 `Keyzen.exe`。重新编译后，`start.bat` 优先启动 `dist\Keyzen\Keyzen.exe`。

## 发布包

`Keyzen-1.1.0-win32.zip` 为运行包，包含 exe、data、start.bat 与说明文件。

`Keyzen-1.1.0-source.zip` 为源码包，额外包含 src、res、docs 与 build.bat，并附预编译 exe。两个包解压后均可通过 start.bat 启动。

`Keyzen-1.1.0-setup.exe` 为安装包，默认安装到 `%LOCALAPPDATA%\Programs\Keyzen`，创建开始菜单和桌面快捷方式。卸载时保留 `%APPDATA%\Keyzen` 中的用户进度。

## 功能

标准课程共 21 节，按手指顺序引入按键。每节仅使用已学按键，准确率达到 90% 后解锁下一课。输入错误时光标不前进，正确后继续。

文章练习支持 TXT、EPUB 导入，或通过 DeepSeek 生成。中文内容转换为无声调拼音后输入，不依赖中文输入法。

弹幕游戏中，英文单词或拼音自上方下落，输入正确后消失。英文模式显示中文释义，拼音模式显示汉字。角色固定于底部。难度分为简单、普通、困难，影响下落速度、生成间隔与生命值。

联机比赛使用局域网 TCP，房主创建房间后把本机地址告诉其他人，最多 8 人加入。所有人输入同一段文字，右侧实时显示每个人的进度，先完成的人获胜。端口固定为 47821，防火墙需允许 Keyzen。

## 操作

鼠标选择功能。练习时直接输入，`Esc` 返回。

程序仅接受 ASCII 字符。练习前请将输入法切换至英文状态。中文输入法会拦截按键，界面将显示提示。

## 修改文本

界面文字、课程标题与提示、游戏词库均位于 `data/texts.ini`。

文件默认为 UTF-16LE 带 BOM，可使用 Windows 记事本编辑，也可另存为 UTF-8。以分号开头的行为注释。

课程按 `[lesson.1]` 至 `[lesson.21]` 分段，示例：

```
[lesson.1]
title=F 和 J
tip=食指置于 F、J 键的凸起处。
keys=fj
newkeys=fj
words=
target=44
```

`keys` 为该课允许出现的字符集合，`newkeys` 为本课新学按键，`words` 以竖线分隔，`target` 为大致字符数。新增课程须连续编号，程序遇到缺号即停止读取。

游戏词库位于 `[game.words.en]` 与 `[game.words.py]`，格式为 `item.N=词|释义`。多音字覆盖位于 `[pinyin.phrase]`，键为词语，值为无声调拼音。

`data/pinyin.dat` 为拼音字典，不属于界面文本，通常无需修改。

## 文章与 API

TXT 支持 UTF-8、UTF-16 与系统 ANSI。EPUB 读取 OPF 阅读顺序，移除 HTML 标签与实体。DRM 保护或文件损坏时将显示错误信息。

拼音按单字取第一个读音，多音字可能存在误差。程序包含常见短语覆盖，无法转换的字符将被跳过。文章超过 12000 字时仅保留前 12000 字。

DeepSeek 生成需要 Windows 7 及以上。Windows XP 不支持 TLS 1.2，联网生成不可用，文章导入功能不受影响。

API Key 仅保存在内存中，关闭程序后清除，不写入磁盘。接口地址为 `https://api.deepseek.com/chat/completions`，模型为 `deepseek-chat`，超时时间为 30 秒。

## 进度

课程进度、最高速度与设置保存于：

```
%APPDATA%\Keyzen\progress.ini
```

若该目录不可写，将保存至 exe 所在目录。删除 `progress.ini` 可重置全部进度。设置中的“重置课程进度”仅清除课程记录。

## 兼容与性能

程序采用 Win32 API 与 GDI 绘制，不依赖 .NET、Qt、Electron 或浏览器内核。exe 为静态链接，约 500 KB，无需外部运行库。

界面按 96 DPI 设计，启动时依据屏幕可用高度缩放。高 DPI 与 1024×768 分辨率均可完整显示。绘制使用内存 DC 双缓冲，文本界面每 100 ms 刷新，游戏为 30 FPS。

Windows XP 使用 SimSun 与 Courier New，Vista 及以上使用微软雅黑与 Consolas。Windows XP 的 WinHTTP 不支持 DeepSeek 所需的 TLS 1.2，因此联网生成功能在 XP 上关闭。

## 构建

需要 32 位 MinGW-w64，GCC 7.3 或更新版本，推荐 i686 posix dwarf。

将编译器 bin 目录加入 `PATH`，或设置 `MINGW_BIN`，随后运行：

```
build.bat
```

产物位于 `dist\Keyzen\`。手动编译时，关键参数为 `-m32 -std=c++98 -D_WIN32_WINNT=0x0501`，链接 `winhttp gdi32 user32 shell32 comdlg32 ole32 uuid ws2_32`。

源码结构：

```
src/main.cpp        窗口、界面、交互
src/core.h          公共声明
src/text.cpp        编码、文件、文本总表
src/content.cpp     课程文本、分页、词表、TXT
src/pinyin.cpp      中文转拼音
src/epub.cpp        EPUB 解压与 HTML 转文本
src/typing.cpp      计时、准确率、错误按键
src/game.cpp        弹幕逻辑
src/race.cpp        局域网联机比赛
src/race.h          联机协议与状态声明
src/http.cpp        DeepSeek 请求与 JSON
src/third_party/    miniz
```

## 已知限制

仅支持英文与拼音输入，不支持直接输入中文。中文文章须先转换为拼音。

拼音按单字取第一个读音，多音字存在误判。短语表可补充，但无法保证完全准确。

EPUB 仅处理无 DRM 的普通电子书，复杂排版将退化为纯文本。

Windows XP 无法使用 DeepSeek 生成，其余功能正常。

## 第三方

EPUB 解压使用 miniz，拼音数据来自 pinyin-data，均为 MIT 许可。完整声明见 `THIRD_PARTY.md`。

