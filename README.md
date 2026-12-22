# GTA6 自定义电台（网易云音乐支持版）

在 GTA VI 的电台轮盘里加入你自己的电台。支持本地音乐、YouTube / YouTube Music、SoundCloud、网易云音乐、Plex 和 Subsonic（Navidrome、Gonic 等）。开启游戏音频后，你可以在车里听到自己的音乐，并且带有车外闷音和随距离衰减的效果。

这个项目是一个**第三方 fork**，基于 [kunaiss/GTA-6-Custom-Radio-Station](https://github.com/kunaiss/GTA-6-Custom-Radio-Station) 修改，主要面向中文用户，重点增强网易云音乐体验。原项目的创意、电台轮盘方案、播放器设计、VISE 移植以及绝大部分功能都来自原作者和贡献者；本 fork 只在其基础上做了下面列出的改动。

> **关于本 fork 已移除 / 停用的功能**
>
> 本 fork 当前只维护和验证：**本地音乐、YouTube / YouTube Music、SoundCloud、网易云音乐、Plex、Subsonic**。
> 上游原版中的 **Spotify、Apple Music、TIDAL** 在线播放控制，在本 fork 的当前构建中**未包含**（由空实现替代），因此游戏菜单里不会提供这些音源，相关设置项也不再适用。如果你需要 Spotify / Apple Music / TIDAL，请使用上游原版：[kunaiss/GTA-6-Custom-Radio-Station](https://github.com/kunaiss/GTA-6-Custom-Radio-Station)。仓库中保留了部分上游源码文件仅作参考，本 fork 不维护、不保证其可用性。

## 本 fork 做了什么

- **网易云音乐独立模块**：使用独立的 `netease.txt` 文件、独立菜单入口（Sources → NetEase Cloud Music），启动时自动把旧 `youtube.txt` 里的网易云链接迁移到 `netease.txt`。
- **VIP 歌曲 Cookie 支持**：可放入浏览器导出的 `netease-cookies.txt`（Netscape 格式，含 `MUSIC_U`），只对网易云请求传给 yt-dlp；菜单里新增 **Check login status** 检查登录状态。没有 Cookie 或过期时，自动识别 30 秒试听片段、删除试听缓存并给出提示；配置 Cookie 后会清理一次旧试听缓存。
- **默认关闭随机播放**：歌曲按顺序播放，需要随机再手动打开。
- **缓存分目录**：`cache\youtube-cache` 与 `cache\netease-cache` 分开存放，新增独立设置 `netease_cache_mb`，并自动迁移旧缓存文件。
- **中文界面与模板**：游戏内电台按键提示汉化为中文（字体优先 HarmonyOS Sans SC，缺失时回退 Microsoft YaHei UI）；自动生成的 `youtube.txt`、`netease.txt`、`netease-cookies.txt`、`plex.txt` 模板均为中文。
- **随机播放切换键**：移除了手动播放/暂停功能，原来的暂停键改为切换随机播放并立即写入 `radio.ini` 的 `shuffle=`：键盘 `key_pause`（默认 Pause / 预设 P）、手柄 `pad_pause`、轮盘长按 `pad_wheel_pause`（预设 RS / R3，默认 2 秒）。
- **稳定性修复**：修复来电状态残留导致网易云卡死的问题。
- **文档中文化**：README、安装包说明和 SETTINGS 设置参考均改为中文。

完整历史与更新日志见 [.github/release_notes.md](.github/release_notes.md)，所有配置项见 [SETTINGS.md](SETTINGS.md)。

## 前置条件（必读）

本模组**依赖 VISE 才能加载**，不是把 `.asi` 放进 `plugins` 就能单独运行：

1. **Windows 上的 GTA VI 1.0.2.1**；
2. 一个兼容 VISE 的 runner（例如 Larp、Vodka、Frontier 等）；
3. **VISE**（脚本扩展/加载器）：请先从 [VISE Releases](https://github.com/letilav0/VISE/releases/latest) 安装，或使用本模组安装器里的 **[1] VISE and Custom Radio** 选项自动下载/安装/更新 VISE。没有 VISE 时，`gta6-custom-radio.asi` 不会被加载，游戏里也不会出现 Custom 电台。
   - 本 fork **基于 VISE v0.9.1 构建和验证**；安装器发现已有可用 VISE 时可选择 **[2] Custom Radio only** 只更新电台。
   - Frontier 用户请使用它的内置 host，不要重复安装第二份 VISE。

另外，**本仓库只保存源码，不直接存放编译好的 `.asi`**。构建好的安装包通过 GitHub 的 [Releases](https://github.com/bubble9um/GTAVI-NeteaseMusic-Custom-Radio-Station/releases) 页面发布（包含 `GTA6-Custom-Radio.zip` 和 `Install-GTA6-Custom-Radio.cmd`），解压到游戏目录之外后运行里面的安装器即可。如果 Releases 页面暂时没有附件，请按文末“从源码构建”自行编译。仓库里的 `.github/workflows/build.yml` 是上游的 CMake 构建流程，本 fork 暂未启用。

## 快速开始

适用于 **Windows 上的 GTA VI 1.0.2.1**，并需要兼容 VISE 的 runner（如 Larp、Vodka 等）；**请先确认已安装 VISE**（见上一节）。

1. **关闭游戏**。从本 fork 的 [Releases](https://github.com/bubble9um/GTAVI-NeteaseMusic-Custom-Radio-Station/releases) 下载 ZIP 和安装器；若 Releases 暂无附件，请按“从源码构建”自行编译，或从可信来源获取构建好的插件。若使用 ZIP 包，先把整个 ZIP 解压到游戏目录之外，再运行里面的安装器。
2. **选择 [1] Install / Update**，选择你的 runner 目录。遇到 VISE 提示时：全新安装选 **1**，已有可用 VISE 选 **2**（只更新电台）。
3. **添加音乐**。启动一次游戏后打开 **Pause → Custom Radio Settings → Sources → Local Files → Open Music Folder**，把歌曲放进去；也可以使用其他音乐来源。
4. **收听**。坐进车里，在电台轮盘上选择 **Custom**。轮盘打开时，键盘 **Page Down**、手柄 **X / 方块** 切换来源；也可以设置按键方案。

![自定义电台播放界面](docs/screenshot-zh.png)

## 游戏内收听

- **车内**：关闭电台即可让 Custom 静音。下车时想保持引擎和电台开启，双击下车键。
- **扬声器**：把支持的世界扬声器或音响调到 Custom，它的低/中/高音量会叠加在 Custom 音量之上。
- **暂停**：音乐随游戏暂停。仅切换窗口默认不会暂停；需要的话开启 **Playback → Pause when unfocused**。
- **回来续听**：Custom 会记住上次的音乐来源；如果上车时是别的电台，再选一次 Custom。

## 音乐来源

### 本地音乐

把歌曲或整个文件夹放进 `music`。Custom 会扫描子文件夹，几秒内识别新文件；新歌加入队列时不会打乱尚未播放的歌曲。

- **格式**：MP3、FLAC、WAV、OGG、MP4、M4A、AAC、WMA。后四种由 Windows 解码；Windows N 版可能需要安装 Media Feature Pack。MP4 视频按音频播放。
- **歌曲名**：优先使用标签里的标题和歌手；没有标签时显示文件名。
- **移除歌曲**：打开 **Sources → Local Files**，选择歌曲 → **Remove song** → 确认。文件会移动到电台目录下的 `removed-music`。
- **恢复移除**：把文件移回 `music` 即可；需要的话保留原来的专辑子文件夹，避免覆盖同名歌曲。在资源管理器里直接删除的文件不会进入 `removed-music`。

### YouTube / YouTube Music

**视频和播放列表必须公开或不公开列出，私密链接无法播放**；播放列表内的歌曲也遵循同样规则。

1. 复制视频或播放列表链接。
2. 打开 **Sources → YouTube Links → Add copied link**。
3. 等状态变成 **Ready** 后，切到 Custom 并切换到新来源；如果显示 **Failed**，进入该条目选择 **Retry link**。

同一个视频的不同链接只算一次；不同播放列表各自独立。提示 **No free slot** 表示来源数量已满，需要移除不用的来源并重启游戏。

首次使用会下载 yt-dlp、Deno 和 FFmpeg 到 `tools`（约 150 MB），日志里看 `youtube:` 开头的行。新歌曲可能需要几秒才开始播放。默认会自动下载并检查 yt-dlp 更新。

移除链接不会删除已下载的缓存。YouTube 默认缓存上限为 **2 GiB**，可在 **Advanced → YouTube** 修改。**Preload** 用于大播放列表提前保存后续歌曲，可按歌曲数量或总大小（如 500 MiB）设置，每个来源每局只运行一次。

也可以直接编辑 `youtube.txt`，每行一条链接，可在前面写名称，例如：

```text
Chill Mix=https://music.youtube.com/playlist?list=...
```

网易云音乐链接请写在 `netease.txt`。请只下载你有权使用的音乐，并遵守 YouTube 的服务条款。

### SoundCloud

SoundCloud 链接的添加方式和 YouTube 相同（**Sources → YouTube Links → Add copied link** 或写入 `youtube.txt`）。单曲、歌单（set）、艺人主页都可以作为 Custom 的来源，歌曲保存在同一缓存目录。

- 第一次读取大型歌单可能较慢：SoundCloud 只返回曲目编号，mod 需要逐首查询名称。
- SoundCloud Go+ 曲目可能只提供 30 秒试听，部分地区可能无法播放；不支持带私密 token 的链接。
- 请遵守 SoundCloud 的服务条款。

### 网易云音乐

网易云音乐有独立菜单和文件：**Sources → NetEase Cloud Music → Add copied link**，或直接编辑 `netease.txt`。`music.163.com` 的歌曲或歌单会成为 Custom 的一个来源，切歌、随机播放和缓存逻辑与其他来源一致。`youtube.txt` 只用于 YouTube / SoundCloud；启动时如果里面还有网易云链接，会自动迁移到 `netease.txt`。

- 支持 `https://music.163.com/song?id=...` 和 `https://music.163.com/#/song?id=...`（包括 `y.music.163.com`）；歌单为 `.../playlist?id=...`。
- **VIP 歌曲**：没有登录 Cookie 时，网易云会把 VIP 歌曲只播放 30 秒试听。用浏览器登录 `music.163.com`，导出该站点的 Netscape 格式 cookies 文件（必须包含 `MUSIC_U`，通常还包含 `__csrf`），用它**整体替换**电台目录里的 `netease-cookies.txt`（保留首行 `# Netscape HTTP Cookie File`）。插件只对网易云请求把该文件传给 yt-dlp，绝不会用于 YouTube 或 SoundCloud。
- 在游戏里用 **Sources → NetEase Cloud Music → Check login status** 检查：未配置 / 已登录（昵称与 VIP 类型）/ Cookie 过期。Cookie 过期后重新导出即可；配置 Cookie 并重启游戏后，会自动清理一次旧的 30 秒试听缓存。
- 如果某首歌仍然只有 30 秒试听，说明 Cookie 过期，或该账号没有这首歌的完整播放权限（例如“看广告免费听”的临时权益目前不会被 yt-dlp 识别）。
- **请妥善保管 `netease-cookies.txt`**：它等同于你的网易云登录凭证，不要发给别人或上传到网上。
- 歌曲由内置 yt-dlp 解析，可用性、地区限制和 VIP 权限取决于账号与 yt-dlp 的能力；部分歌曲可能无法播放或音质较低。请遵守网易云音乐的用户协议。

### Plex

先启动一次游戏，然后打开电台目录里的 `plex.txt`。填写：

- `server=`：Plex 服务器地址和端口，例如 `http://127.0.0.1:32400`；
- `token=`：你的 Plex 令牌。可在 Plex Web 中打开歌曲的 **… → Get Info → View XML**，在打开的页面地址里找 `X-Plex-Token`。

**请保管好 `plex.txt` 与令牌。**

下面选择要在轮盘上出现的来源，然后重启游戏：

- `*`：服务器上的全部音乐播放列表，每个播放列表一个来源；
- `library`：整个音乐库作为一个来源；
- 每行写一个播放列表名称：只显示这些播放列表。

Custom 播放时会从服务器下载歌曲并预取下一首，缓存位于 `cache\plex`，大小由 `plex.txt` 里的 `cache_mb` 控制（默认 2048 MiB）。

### Subsonic（Navidrome、Gonic 等）

先启动一次游戏，然后编辑电台目录里的 `subsonic.ini`：填写 `server=`（浏览器访问用的地址和端口，如 `http://192.168.1.20:4533`）、`username=`、`password=`，重启游戏。

| 键 | 默认值 | 作用 |
| :--- | :--- | :--- |
| `library` | `1` | 添加 **Subsonic Library**（服务器上的全部音乐）。 |
| `shuffle` | `1` | 添加 **Subsonic Shuffle**（每次启动由服务器随机选 500 首）。 |
| `playlist` | `*` | `*` 表示每个播放列表都是独立来源；也可写多行 `playlist=名称`；留空则都不添加。 |
| `max_bitrate` | `0` | 让服务器把高于该码率（32–320 kbit/s）的歌曲转为 MP3；0 表示保持原样。 |
| `cache_mb` | `2048` | 缓存上限，缓存在 `cache\subsonic`。 |

- **加快启动**：列表会缓存到 `cache\subsonic-lists.json`，下次启动直接可用（服务器离线也能播放已缓存歌曲），后台再向服务器刷新。该文件只保存歌名和 ID，不保存账号密码。
- **登录安全**：每次请求都使用由密码和随机值生成的令牌，不会发送明文密码，也不会把登录信息写入 `radio.log`。但 `subsonic.ini` 中的密码是明文的，**请保管好该文件**；能单独建账号就单独建。外网访问请使用 `https://`，并确保 Windows 信任服务器证书。
- **不播放时**：在 `radio.log` 搜索 `subsonic:`。服务器离线时每 30 秒重试；用户名或密码错误后会停止重试直到重启，避免账号被锁。LDAP 账号可能无法使用令牌，请使用服务器本地账号。
- 不支持的格式（如 Opus）会由服务器转成 MP3，需要服务器端启用 FFmpeg。**Gonic** 需要在网页后台为客户端 `GTA6CustomRadio` 添加 MP3 转码配置。

## 歌词

在 **Appearance → Show lyrics** 打开。Custom 当前播放歌曲的同步歌词会显示在屏幕底部（单行），适用于所有来源。歌词来自 [LRCLIB](https://lrclib.net)，缓存在 `radio.ini` 旁边的 `lyrics` 目录：首次播放需要联网，没有同步歌词的歌曲或直播流不显示。歌词绘制在独立的点击穿透窗口中，不会出现在游戏自带录制或截图中。

更多选项在 `radio.ini`（修改后重启）：

| 键 | 说明 |
| :--- | :--- |
| `lyrics_x`、`lyrics_y` | 水平位置与上边缘，按窗口比例（0.5 为居中）。 |
| `lyrics_size` | 文字高度，按窗口高度比例。 |
| `lyrics_color`、`lyrics_bg` | `RRGGBB` 或 `RRGGBBAA`；`lyrics_bg` 的 alpha 为 `00` 时不画背景条。 |
| `lyrics_shadow`、`lyrics_italic`、`lyrics_weight` | 阴影、斜体与字重（100–900）。 |
| `lyrics_note`、`lyrics_track` | 歌词前是否显示音符；是否显示 `歌名|歌手: `（由 `lyrics_title_chars`、`lyrics_artist_chars` 截断）。 |
| `lyrics_font` | 字体名称；留空时英文使用 Segoe UI，其他文字使用中文字体。 |
| `lyrics_offset_ms` | 负值提前显示，正值延后显示。 |
| `lyrics_max_chars` | 最大字数（0 = 不限制）。 |

## 电台图标与字体

- **台标**：内置 **CUSTOM** 图案。把正方形 `logo.png`（建议 256×256）放在 `radio.ini` 旁边并重启即可使用自己的图标。想恢复内置图案：移走自己的图片，保持 `custom_logo=logo.png` 和 `station_icon=-1` 后重启；`custom_logo=` 留空则使用游戏原生图标。
- **未播放时的图标**：把 `logo-off.png`（名字里带 `-off`）放在 `logo.png` 旁边，当 Custom 不是当前播放电台（电台关闭或选中其他电台）时显示。需要 VISE 0.4+。
- **字体与按键图标**：电台目录里的 `radio-menu-theme` 可替换 `body.ttf`、`heading.ttf` 或 `prompts` 下的 PNG（文件名见 `src/menu_prompts.hpp`），重启生效。字体不会安装到 Windows。

## 操作与按键预设

全新安装默认 `controls_preset=custom`，更新不会覆盖你已有的绑定。轮盘上会显示已分配的快捷键，横线表示未分配。

| 操作 | 键盘 | Xbox | PlayStation |
| :--- | :--- | :--- | :--- |
| 下一首 / 上一首 | End / Home | 十字键 ↑ / ↓ | 十字键 ↑ / ↓ |
| 切换随机播放 | Pause | — | — |
| 快退 / 快进 | U / O | LT / RT | L2 / R2 |
| 音量降低 / 提高 | `-` / `=` | B / Y | 圆圈 / 三角 |
| 下一个来源 | Page Down | X | 方块 |
| 上一个来源 | Page Up | — | — |

- 快进/快退需要在轮盘或支持的扬声器界面中操作；其他歌曲/来源快捷键在附近选中 Custom 时可用；音量键始终调整 Custom。
- 手柄按键需要轮盘或扬声器界面打开。DualSense、DualSense Edge、DualShock 4 无需 DSX / DS4Windows 即可使用；如果被识别为 Xbox 设备，可在 **Appearance → Controller icons** 选择 PlayStation（只改变图标提示，不改变绑定）。
- **上一首**：本地、YouTube、Plex、Subsonic 曲目播放超过 3 秒后再按会先回到本曲开头；在开头附近再按才是上一首。
- **快进/快退**：播放中先松开油门或刹车再按扳机；轻按或键盘步进为 1 秒，完全按下默认 5 秒，可长按连续快进。直播流不能快进。可在 **Controls → Controller - Radio wheel** 调整快进时长。
- **重新绑定**：在 **Controls** 或 **Advanced → Controller - Anytime** 选中操作 → 选择 **Change key / Change button** → 松开所有按键后按新键或组合 → 确认并 **Save**。轮盘绑定不要使用打开轮盘的按键。

### 按键预设

在 **Settings → Controls** 顶部选择 **Controls preset**（或编辑 `radio.ini` 的 `controls_preset`）可以一键替换全部快捷键，**修改后需要重启游戏**。

| 值 | 说明 |
| :--- | :--- |
| `custom` | 默认。使用你自定义的 `key_*` / `pad_*` 绑定。 |
| `auto` | 同时启用键盘和手柄方案；控件框显示你最后使用的设备。 |
| `xbox` / `dualsense` | 只用手柄按键，分别显示 Xbox / PlayStation 名称。 |
| `keyboard` | 只用键盘，不显示手柄按键。 |

手柄预设为游戏默认的“**长按十字键左**打开轮盘”设计，所有操作集中在右摇杆区域：轻按 Menu/View（Options/Create）切歌，长按 4 秒切来源，按住 RS/R3 2 秒**切换随机播放**，按住 X/方块 2 秒重复当前歌曲，Y/B（三角/圆圈）调音量，RT/LT（R2/L2）快进快退。长按/轻按的时长可在 **Controls → Controller - Radio wheel** 调整；控件框会显示类似 **下一个来源（长按 4 秒）** 的提示。

## 游戏内设置

打开 **Pause → Custom Radio Settings**（就在 **Settings** 下方）。高亮任意设置可查看默认值、说明和生效时机。该设置页目前仍为英文（本 fork 只汉化了电台画面与按键提示）。

常见设置：

- **音量匹配**：使用游戏音频时，Custom 约 90% 与内置电台 100% 大致相当；
- **随机 / 顺序播放**：`shuffle` 默认关闭（按顺序播放）。游戏内按原来的暂停键（键盘 Pause / P、轮盘长按 RS/R3，或 `pad_pause`）即可在随机与顺序之间来回切换，并立即保存到 `radio.ini`；切回顺序再切回随机也正常。
- **重复歌曲**：播放时在轮盘长按 X / 方块（键盘 `[`；默认 custom 为 X）2 秒重复，再长按停止；**Repeat times** 控制重复次数；
- **记住进度**：开启 **Sources → Remember song position**，重启后从上次歌曲位置继续；
- **均衡响度**：**Playback → Even out song volume** 默认开启；
- **世界电台**：**World → Genre filter** 设为 **Any taste** 后调整 **Custom Radio chance**，其他车辆/地点也可能播放 Custom；
- **歌词**：**Appearance → Show lyrics**。

滑块和开关会自动保存；文本、精确数字和按键绑定需要选 **Save**；**Restore default** 恢复单项，**Restore all** 只恢复当前标签页。所有配置项（包括只能改 INI 的）见 [SETTINGS.md](SETTINGS.md)。

## 安装、更新与卸载

关闭游戏。安装器首页选择 **[1] Install / Update**，再选择包含 runner 可执行文件的目录（可粘贴路径、按 B 浏览，或把目录/可执行文件拖到安装器上）。Larp 的上层目录也可以。

- 安装器会保留你的设置、按键、音乐、台标、链接以及 `netease-cookies.txt`。
- 手动更新：替换 `plugins\gta6-custom-radio.asi`、电台目录里的 `custom-index.lsix` 和 `dj-index.lsix`，以及新增/更新的文件；保留你自己的 `radio.ini`、`youtube.txt`、`netease.txt`、`netease-cookies.txt`、`plex.txt`、`subsonic.ini`。
- 卸载：安装器首页选择 **[2] Uninstall**；询问“Delete that folder too?”时选 **No** 可保留歌曲、设置和链接。
- 手动卸载：只删除 `plugins\gta6-custom-radio.asi`。

### VISE 选项

- **1 · VISE and Custom Radio**：检查并安装/更新 VISE，再安装电台；
- **2 · Custom Radio only**：不改 VISE，适合已有可用 VISE 的情况；
- **0 · Cancel**：取消。

本 fork **基于 VISE v0.9.1 构建并验证**；如安装器提示不兼容，请先确认 VISE 版本，建议使用 v0.9.1。

### 文件位置

| 安装方式 | 电台目录 |
| :--- | :--- |
| 独立 runner | `<runner EXE 所在目录>\plugins\gta6-custom-radio\` |
| Frontier | `<runner>\bin\script-host\gta6-custom-radio\` |

移动安装前请备份：`music`、`removed-music`、`radio.ini`、`youtube.txt`、`netease.txt`、`netease-cookies.txt`、`plex.txt`、`subsonic.ini`、`logo.png` 和自定义主题文件。

### 缓存与重置

- `cache\youtube-cache`：YouTube / SoundCloud 缓存，上限由 `youtube_cache_mb` 控制（默认 2048 MiB）；
- `cache\netease-cache`：网易云缓存，上限由 `netease_cache_mb` 控制（默认 2048 MiB）；
- `cache\plex`、`cache\subsonic`：Plex / Subsonic 各自缓存；
- `tools`：YouTube 辅助工具（yt-dlp、Deno、FFmpeg）；
- `loudness.txt`：响度测量数据；删除后会重新测量；
- `state.ini`：上次电台与来源。

旧版放在 `cache` 根目录的歌曲会在启动时自动迁移到新的分目录。

## 常见问题与故障排查

| 现象 | 先检查 |
| :--- | :--- |
| 没有 `radio.log` | 确认实际启动的 runner 的电台目录；独立安装时 `gta6-custom-radio.asi` 在 `plugins` 下。也可查看 `vise.log`。 |
| 没有 Custom 电台 | 下车再上车；检查 `radio.log` 里的 `wheel:` 行，确认没有旧版 `gta6-fm.asi`。 |
| 没有声音 | 检查所选来源、Custom 音量、游戏的媒体音量；扬声器还要检查自身音量。 |
| 没有本地音乐来源 | 确认歌曲放在当前配置的 `music` 目录，等待几秒后刷新 **Sources → Local Files**。 |
| 网易云歌单 0 首 / 在线歌单不显示 | 检查网络、链接是否公开；查看 `radio.log` 里 `youtube: reading` 与 `youtube: N song(s)`、是否有 `yt-dlp failed`。若配置了 `netease-cookies.txt`，确认首行是 `# Netscape HTTP Cookie File` 且 `MUSIC_U` 有值。 |
| 网易云歌曲只有 30 秒 | Cookie 未配置或已过期，或账号没有该曲完整播放权限（看广告免费听权益通常不被 yt-dlp 识别）。用 **Check login status** 检查；看 `radio.log` 里是否有 `30-second preview only`。 |
| 刷新列表后链接消失 / 失败 | 打开对应链接条目重试；检查 `youtube_auto_update=1`，重启后再试。 |
| 进度条或控件提示不显示 | 在 **Appearance** 检查 **Show progress bar**、**Show radio controls**；检查 `vise.ini` 的 `enable_overlay` 和日志里的 `radio HUD:`。 |
| 按键不对 / 图标缺失 | 检查按键绑定、`controls_preset`、**Appearance → Controller icons**；用完整安装包补齐主题文件。 |
| 无法在菜单里重新绑定 | 预设会接管全部绑定；把 **Controls → Controls preset** 改为 **Custom** 并重启。 |
| 设置页一直显示英文 | 正常：本 fork 只汉化了电台画面与按键提示，VISE 的 `Custom Radio Settings` 设置页保持英文。 |
| 加载时黑屏 | 关闭游戏，尝试在 `radio.ini` 设置 `custom_text=0` 后重启。 |
| 输入重复触发 | 若 Larp/Vodka 已处理键盘输入，关闭游戏把 `plugins\vise-mnk.asi` 改名为 `vise-mnk.asi.off` 后重启；恢复时改回。 |

遇到问题时，请先**保存日志再重启**：电台目录的 `radio.log` 是本次运行日志，`radio.log.1` 保存上一次非空日志。反馈到本 fork 仓库时请附上 runner、VISE、电台版本、来源、复现步骤和现象；截图请隐藏私人信息。**不要公开 `netease-cookies.txt`、`plex.txt`、`subsonic.ini` 或任何 token。**

## 已知限制

- 游戏版本索引针对 GTA VI **1.0.2.1**，其他版本可能不兼容；
- Linux / Proton 支持不完整；
- 部分播放器可能出现短暂断音或爆音；
- 切换电台瞬间可能听到原曲片段；
- 链接进来的音乐文件夹支持播放，但不支持游戏内移除；
- 控制器轮盘操作需要按住十字键左，游戏若设为“按一下打开轮盘”则暂不支持；
- 部分 runner 可能需要兼容面板而不是原生暂停菜单；
- Spotify / Apple Music / TIDAL 已从本 fork 当前构建中移除（见开头说明）。

## 从源码构建

需要 Visual Studio 2022（C++ 与 Windows SDK）、CMake 3.24+，以及稳定的 Rust/Cargo（`x86_64-pc-windows-msvc`）：

```bat
git clone --branch v0.9.1 --depth 1 https://github.com/letilav0/VISE vise-sdk-src
cmake -S . -B build -A x64 -DVISE_ROOT=vise-sdk-src
cmake --build build --config Release
```

输出为 `build\modules\Release\gta6-custom-radio.asi`。本 fork 的本地验证版本使用的是 zig 交叉构建脚本（见工作区辅助文件），不包含 Spotify / Apple Music / TIDAL 控制模块。请在构建前确认你了解该差异。

## 致谢与许可

本项目的原始创意与绝大部分实现都不属于本 fork，谨此感谢：

- **[mastersword64](https://github.com/mastersword64)**：[GTA6-FM](https://github.com/mastersword64/GTA6-FM) 原作者，原始 PS5 模组、电台轮盘方案和音乐播放器设计的来源；音频解码器（dr_mp3、dr_flac、dr_wav，作者 David Reid；stb_vorbis，作者 Sean Barrett）也来自其项目。
- **[letilav0](https://github.com/letilav0)**：[VISE](https://github.com/letilav0/VISE) 的作者，本项目运行的脚本扩展与 SDK。
- **[kunaiss](https://github.com/kunaiss)**：[GTA-6-Custom-Radio-Station](https://github.com/kunaiss/GTA-6-Custom-Radio-Station) 的作者，完成了 GTA6-FM 的 PC / VISE 移植以及本 fork 所基于的全部功能。
- 原项目贡献者：[gcardoso93](https://github.com/gcardoso93)、[Switchbladd](https://github.com/Switchbladd)、[JaredWogan](https://github.com/JaredWogan)、[Mbappinho](https://github.com/Mbappinho) 等，以及原仓库的所有测试者和反馈者。

本 fork（网易云音乐支持与中文化）由 [bubble9um](https://github.com/bubble9um) 维护，仅在上游基础上做增量修改；如遇本 fork 引入的问题，请反馈到 [本 fork 仓库](https://github.com/bubble9um/GTAVI-NeteaseMusic-Custom-Radio-Station/issues)，上游原版问题请反馈到 [上游仓库](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/issues)。

许可证与第三方组件声明沿用上游仓库；原生设置适配器为 GPL-3.0-or-later，MinHook 许可证见 `third_party/minhook/LICENSE.txt`，数据生成工具说明见 `tools/README.md`。GTA6-FM 按原样提供，仅用于教育和学习用途。
