GTA6 自定义电台（网易云音乐支持版）
====================================

在 GTA VI 里播放你自己的电台：本地音乐、YouTube / YouTube Music、SoundCloud、
网易云音乐、Plex、Subsonic（Navidrome、Gonic 等）。

本包是 kunaiss/GTA-6-Custom-Radio-Station 的第三方 fork，主要面向中文用户，
重点增强网易云音乐体验。原项目的创意与绝大部分实现都来自原作者及贡献者；
本 fork 仅做增量修改。原版中的 Spotify、Apple Music、TIDAL 在线播放控制已从
本 fork 当前构建中移除（使用空实现替代），菜单不再提供这些音源；如需这些功能
请使用上游原版。

本 fork 的主要改动：
- 网易云音乐独立文件 netease.txt、独立菜单入口，旧 youtube.txt 中的网易云
  链接会在启动时自动迁移；
- 支持 netease-cookies.txt（Netscape 格式，含 MUSIC_U）播放 VIP 歌曲，
  菜单可检查登录状态；自动识别并清理 30 秒试听缓存；
- 默认关闭随机播放；移除手动播放/暂停功能，原来的暂停键改为切换随机播放并
  立即写入 radio.ini（键盘 key_pause、手柄 pad_pause、轮盘长按 pad_wheel_pause）；
- 缓存分目录：cache\youtube-cache 与 cache\netease-cache，新增独立限额
  netease_cache_mb；
- 游戏内电台按键提示汉化为中文（字体优先 HarmonyOS Sans SC，缺失时回退
  Microsoft YaHei UI）；
- 自动生成的 youtube.txt、netease.txt、netease-cookies.txt、plex.txt 为中文；
- 修复来电状态残留导致的卡死；
- VISE 的 Custom Radio Settings 设置页保持英文（仅汉化电台画面提示）。

前置条件（必读）
----------------

本模组依赖 VISE 才能加载，不是把 .asi 放进 plugins 就能单独运行：

1. Windows 上的 GTA VI 1.0.2.1；
2. 兼容 VISE 的 runner（例如 Larp、Vodka、Frontier 等）；
3. VISE 脚本扩展/加载器（https://github.com/letilav0/VISE/releases/latest）。
   可以先安装 VISE，或在运行本模组安装器时选择 [1] VISE and Custom Radio
   自动下载/安装/更新。没有 VISE 时插件不会被加载，游戏里不会出现 Custom
   电台。本 fork 基于 VISE v0.9.1 构建和验证；已有可用
   VISE 时可选 [2] Custom Radio only 只更新电台。Frontier 使用内置 host，
   不要重复安装 VISE。

本仓库只保存源码，不直接存放编译好的 gta6-custom-radio.asi。构建好的安装包
发布在 GitHub Releases 页面（GTA6-Custom-Radio.zip 与安装器），请把 ZIP 解压
到游戏目录之外，再运行里面的安装器。如果 Releases 页面暂无附件，请按“从源码
构建”自行编译。仓库里的 GitHub Actions 是上游的 CMake 构建流程，本 fork 暂未
启用。

快速开始
--------

适用于 Windows 上的 GTA VI 1.0.2.1，需要兼容 VISE 的 runner，并请先确认已安装
VISE（见上一节）。

1. 关闭游戏。把整个 ZIP 解压到游戏目录和 runner 目录之外，保持 plugins、
   SOURCE.txt 与 Install-GTA6-Custom-Radio.cmd 在同一目录，然后从解压目录
   运行安装器。
2. 选择 [1] Install / Update，选择 runner 所在目录。遇到 VISE 提示时：
   全新安装选 1，已有可用 VISE 选 2（只更新电台）。
3. 添加音乐：启动一次游戏，打开 Pause > Custom Radio Settings > Sources >
   Local Files > Open Music Folder，放入歌曲或选择其他来源。
4. 收听：坐进车里，在电台轮盘选择 Custom。轮盘打开时，键盘 Page Down、
   Xbox X、PlayStation 方块 可以切换来源；也可在 Controls 里选择按键预设。

游戏内收听
----------

- 车内：关闭电台即可让 Custom 静音。下车时想保持引擎和电台开启，双击下车键。
- 扬声器：把支持的世界扬声器或音响调到 Custom，其低/中/高音量会叠加在
  Custom 音量之上。
- 暂停：音乐随游戏暂停。仅切换窗口默认不暂停；需要的话打开
  Playback > Pause when unfocused。
- 回来续听：Custom 会记住上次的音乐来源；上车若在别的电台，再选一次 Custom。

音乐来源
--------

本地音乐
~~~~~~~~

把歌曲或整个文件夹放进 music。Custom 会扫描子文件夹，几秒内识别改动；
新歌加入队列时不会打乱尚未播放的歌曲。

- 格式：MP3、FLAC、WAV、OGG、MP4、M4A、AAC、WMA。后四种由 Windows 解码，
  Windows N 版可能需要 Media Feature Pack。MP4 视频按音频播放。
- 歌曲名：优先使用标签里的标题和歌手，没有标签时显示文件名。
- 移除歌曲：打开 Sources > Local Files，选中歌曲，选择 Remove song 并确认；
  文件会移到电台目录下的 removed-music。
- 恢复移除：把文件移回 music 即可；需要时保留原专辑子目录，避免覆盖同名文件。
  在资源管理器里直接删除的文件不会进入 removed-music。

YouTube 和 YouTube Music
~~~~~~~~~~~~~~~~~~~~~~~~

视频和播放列表必须公开或不公开列出，私密链接无法播放（播放列表里的歌曲
也一样）。

1. 复制视频或播放列表链接。
2. 打开 Sources > YouTube Links > Add copied link。
3. 等状态变成 Ready，切到 Custom 并切换到新来源；若显示 Failed，打开条目
   选择 Retry link。

同一个视频的不同链接只算一次；不同播放列表各自独立。提示 No free slot
表示来源已满，移除不用的来源并重启游戏。

首次使用会下载 yt-dlp、Deno 和 FFmpeg 到 tools（约 150 MB）。在 radio.log
里看 youtube: 开头的行。新歌可能需要几秒才开始播放。默认会自动下载并检测
yt-dlp 更新。移除链接不会删除已下载缓存。

YouTube 默认缓存上限为 2 GiB，位于 cache\youtube-cache，可在
Advanced > YouTube 修改。Preload 可在大播放列表时提前保存后续歌曲，可按
歌曲数量或总大小（如 500 MiB）设置：每个来源每局只运行一次，已保存的歌曲
计入，大小不能超过缓存，缓存满时提前停止。

也可以直接编辑 youtube.txt，每行一条链接，可在前面写名称，例如：
  Chill Mix=https://music.youtube.com/playlist?list=...

网易云音乐链接请写在 netease.txt。请只下载你有权使用的音乐，并遵守
YouTube 的服务条款。

SoundCloud
~~~~~~~~~~

SoundCloud 链接的添加方式与 YouTube 相同（Sources > YouTube Links >
Add copied link，或写入 youtube.txt）。单曲、歌单（set）、艺人的曲目或喜欢
页面都可以作为 Custom 的来源，歌曲保存在同一个 YouTube 缓存目录。

- 第一次读取大型歌单可能较慢：SoundCloud 只提供曲目编号，mod 需要逐首查询名称。
- SoundCloud Go+ 曲目可能只播放 30 秒试听，部分地区可能无法播放；不支持带私密
  token 的链接。
- 请遵守 SoundCloud 的服务条款。

网易云音乐
~~~~~~~~~~

网易云音乐有独立文件和菜单：Sources > NetEase Cloud Music > Add copied link，
或直接编辑 netease.txt。music.163.com 的歌曲或歌单会成为 Custom 的来源；
切歌、随机播放和缓存逻辑与其他来源一致。youtube.txt 只用于 YouTube /
SoundCloud，启动时会自动把里面的网易云链接迁移到 netease.txt。

- 支持 https://music.163.com/song?id=... 与 https://music.163.com/#/song?id=...
  （包括 y.music.163.com）；歌单为 .../playlist?id=...。
- VIP 歌曲：没有登录 Cookie 时，网易云会把 VIP 歌曲只播放 30 秒试听。
  用浏览器登录 music.163.com 并导出该站点的 Netscape 格式 cookies.txt
  （必须包含 MUSIC_U，通常还包含 __csrf），用它整体替换电台目录里的
  netease-cookies.txt。注意保留第一行 "# Netscape HTTP Cookie File"，
  不要把 Cookie 行追加在模板注释后面。插件只对网易云请求把该文件传给
  yt-dlp，绝不会用于 YouTube 或 SoundCloud。
- 在游戏里用 Sources > NetEase Cloud Music > Check login status 查看：
  未配置 / 已登录（昵称与 VIP 类型）/ Cookie 过期。配置 Cookie 并重启游戏后，
  会自动清理一次旧的 30 秒试听缓存。
- 如果仍只有 30 秒试听：可能是 Cookie 过期，或该账号没有这首歌的完整播放
  权限（例如“看广告免费听”的临时权益目前不会被 yt-dlp 识别）。日志中会写
  "30-second preview only"。
- 请妥善保管 netease-cookies.txt：它等同于你的网易云登录凭证，不要发给别人
  或上传到网上。Cookie 过期后重新导出覆盖并重启游戏即可。
- 歌曲由内置 yt-dlp 解析；可用性、地区限制和 VIP 权限取决于账号与 yt-dlp
  的能力，部分歌曲可能不可用或音质较低。请遵守网易云音乐用户协议。

注：本 fork 已移除 Spotify、Apple Music、TIDAL 播放控制，不提供相应音源。

Plex
~~~~

先启动一次游戏，再打开电台目录里的 plex.txt：

- server=：Plex 地址和端口，例如 http://127.0.0.1:32400（本机）；
- token=：你的 Plex 令牌。可在 Plex Web 打开歌曲的 ... > Get Info >
  View XML，在页面地址中查找 X-Plex-Token。

请保管好 plex.txt 与令牌。选择要放到轮盘上的内容后重启游戏：
- *：所有音乐播放列表，每个播放列表一个来源；
- library：整个音乐库作为一个来源；
- 每行写一个播放列表名称：只显示这些播放列表。

Custom 会边播边下载并预取下一首。Plex 缓存在 cache\plex，大小由 plex.txt
的 cache_mb 控制（默认 2048 MiB）。

Subsonic（Navidrome、Gonic 等）
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

先启动一次游戏，再编辑电台目录里的 subsonic.ini：填写 server=（如
http://192.168.1.20:4533）、username=、password=，重启游戏。

- library=1：添加 Subsonic Library（服务器全部音乐）；
- shuffle=1：添加 Subsonic Shuffle（每次启动由服务器随机选 500 首）；
- playlist=*：所有播放列表各自成为来源；也可写多行 playlist=名称；留空则不加；
- max_bitrate=：让服务器把高于该码率（32–320 kbit/s）的歌曲转成 MP3；0 保持原样；
- cache_mb=：缓存在 cache\subsonic 的大小，默认 2048 MiB。

列表会缓存到 cache\subsonic-lists.json，下次启动立即可用，服务器离线时也能
播放已缓存歌曲，后台再向服务器刷新；该文件只保存歌名和 ID，不保存登录信息。

每次请求使用由密码和随机值生成的令牌，不发送明文密码，也不会把登录信息写入
radio.log。但 subsonic.ini 里的密码可读，请保管好该文件，能单独建账号就单独建。
外网访问请使用 https:// 并确保 Windows 信任服务器证书。

不播放时在 radio.log 搜索 subsonic:。服务器离线时每 30 秒重试；用户名或密码
错误后会停止重试直到重启，避免账号被锁。LDAP 账号可能无法使用令牌，请改用
服务器本地账号。不支持的格式（如 Opus）由服务器转 MP3，需要服务器端 FFmpeg；
Gonic 需要在网页后台为客户端 GTA6CustomRadio 添加 MP3 转码配置。

界面与提示
----------

- 游戏内电台按键提示（左下角控件框）已汉化为中文，显示如：自定义电台按键、
  切换随机播放（长按 2 秒）、下一首、上一首、快进、快退、音量增加、音量降低、
  下一个来源（长按 4 秒）等。
- 字体优先使用系统安装的 HarmonyOS Sans SC；未安装时回退 Microsoft YaHei UI。
- VISE 的 Custom Radio Settings 设置页仍为英文，本 fork 只汉化电台画面提示。
- 自动生成的模板文件 youtube.txt、netease.txt、netease-cookies.txt、plex.txt
  均为中文说明。

歌词
----

在 Appearance > Show lyrics 打开。Custom 当前歌曲的同步歌词会显示在屏幕底部
（单行），适用于所有来源。歌词来自 LRCLIB（https://lrclib.net），缓存在
radio.ini 旁的 lyrics 目录：首次播放需要联网，没有同步歌词的歌曲或直播流不显示。
歌词绘制在独立的点击穿透窗口中，不会出现在游戏自带录制或截图中。

更多选项在 radio.ini（修改后重启）：
  lyrics_x, lyrics_y        水平位置与上边缘，按窗口比例（0.5 为居中）
  lyrics_size               文字高度，按窗口高度比例
  lyrics_color, lyrics_bg   RRGGBB 或 RRGGBBAA；lyrics_bg 的 alpha 为 00 不画背景条
  lyrics_shadow             1 = 文字阴影
  lyrics_italic, lyrics_weight  斜体与字重（100–900）
  lyrics_note               显示歌词前的音符
  lyrics_track              显示 "歌名|歌手: " 前缀，由 lyrics_title_chars /
                            lyrics_artist_chars 截断
  lyrics_font               字体名；留空时英文用 Segoe UI，其他文字用中文字体
  lyrics_offset_ms          负值提前显示，正值延后显示
  lyrics_max_chars          最大字数（0 = 不限制）

电台图标与字体
--------------

内置 CUSTOM 图案。把正方形 logo.png（建议 256×256）放在 radio.ini 旁并重启
即可使用自己的图标；恢复内置图案时移走图片，保持 custom_logo=logo.png 和
station_icon=-1 后重启。custom_logo= 留空则只用游戏原生图标。

把 logo-off.png 放在 logo.png 旁，当 Custom 不是当前播放电台（电台关闭或选中
其他电台）时显示该图标；需要 VISE 0.4+。

电台目录的 radio-menu-theme 可替换 body.ttf、heading.ttf 或 prompts 下的 PNG
（文件名见 src/menu_prompts.hpp），重启生效。字体不会安装到 Windows。

操作与按键预设
--------------

全新安装默认 controls_preset=custom，更新不会覆盖已有绑定。轮盘会显示已分配
快捷键，横线表示未分配。

  操作              键盘       Xbox        PlayStation
  下一首/上一首     End/Home   十字键上/下  十字键上/下
  切换随机播放      Pause      —           —
  快退/快进         U / O      LT / RT     L2 / R2
  音量降/升         - / =      B / Y       圆圈 / 三角
  下一个来源        Page Down  X           方块
  上一个来源        Page Up    —           —

- 快进/快退需要在轮盘或支持的扬声器界面中操作；歌曲和来源快捷键在附近选中
  Custom 时可用；音量键始终调整 Custom。
- 手柄按键需要轮盘或扬声器界面打开。DualSense、DualSense Edge、DualShock 4
  无需 DSX / DS4Windows；若被识别为 Xbox 设备，可在 Appearance >
  Controller icons 选择 PlayStation（只改图标提示）。
- 上一首：本地、YouTube、Plex、Subsonic 曲目播放超过 3 秒后先回本曲开头，
  在开头附近再按才是上一首。
- 快进/快退：播放中先松开油门或刹车再按扳机；轻按或键盘步进 1 秒，完全按下
  默认 5 秒，可长按连发；直播流不能快进。可在 Controls > Controller - Radio
  wheel 调整。
- 重新绑定：在 Controls 或 Advanced > Controller - Anytime 选择操作，选
  Change key / Change button，松开所有按键后按新键或组合，确认并 Save。
  轮盘绑定不要使用打开轮盘的按键。

按键预设
~~~~~~~~

在 Settings > Controls 顶部选择 Controls preset（或编辑 radio.ini 的
controls_preset），修改后需要重启游戏。

  custom    默认，使用你自己的 key_* / pad_* 绑定。
  auto      同时启用键盘和手柄方案，控件框显示最后使用的设备。
  xbox      只用手柄，显示 Xbox 按键名。
  dualsense 只用手柄，显示 PlayStation 按键名。
  keyboard  只用键盘，不显示手柄按键。

手柄预设为“长按十字键左打开轮盘”设计：轻按 Menu/View 切歌，长按 4 秒切来源，
长按 RS/R3 2 秒切换随机播放，长按 X/方块 2 秒重复当前歌曲，Y/B（三角/圆圈）调音量，
RT/LT（R2/L2）快进快退。长按时长可在 Controls > Controller - Radio wheel 调整；
控件框会显示“下一个来源（长按 4 秒）”这类提示。

游戏内设置
----------

打开 Pause > Custom Radio Settings（在 Settings 下方）。高亮设置可查看默认值、
说明和生效时机。该设置页仍为英文。

常用技巧：
- 音量匹配：使用游戏音频时，Custom 90% 约等于内置电台 100%（因歌而异）。
- 随机 / 顺序播放：shuffle 默认关闭（顺序播放）。游戏内按原来的暂停键（键盘
  Pause / P、轮盘长按 RS/R3 或 pad_pause）即可在随机和顺序之间来回切换，
  并立即保存到 radio.ini。
- 重复歌曲：播放时在轮盘长按 X / 方块（键盘 [，默认 custom 为 X）2 秒重复，
  再长按停止；Repeat times 设置重复次数（0 = 直到手动停止）。
- 记住进度：开启 Sources > Remember song position，重启后继续上次歌曲位置。
- 均衡响度：Playback > Even out song volume 默认开启。
- 世界电台：World > Genre filter 设为 Any taste 后调整 Custom Radio chance，
  其他车辆和地点也可能播放 Custom。
- 歌词：Appearance > Show lyrics。
- 滑块和开关自动保存；文本、精确数字、按键需要 Save；Restore default 恢复
  单项，Restore all 只恢复当前标签页。
所有配置项（含只能改 INI 的）见项目 SETTINGS.md。

安装、更新与卸载
----------------

关闭游戏。安装器首页选择 [1] Install / Update，再选择包含 runner 可执行文件
的目录（可粘贴路径、按 B 浏览或拖拽）。Larp 的上层目录也可以。

- 安装器会保留你的设置、按键、音乐、台标、youtube.txt、netease.txt、
  netease-cookies.txt、plex.txt、subsonic.ini。
- 手动更新：替换 plugins\gta6-custom-radio.asi、电台目录里的 custom-index.lsix
  和 dj-index.lsix，并同步 fonts、radio-menu-theme（不要覆盖个人文件）。
- 卸载：安装器首页选择 [2] Uninstall；问 "Delete that folder too?" 时选 No
  可保留歌曲、设置和链接。
- 手动卸载：只删除 plugins\gta6-custom-radio.asi。

VISE 选项：1 = 同时检查/安装 VISE，再安装电台；2 = 只更新电台，不动 VISE；
0 = 取消。本 fork 基于 VISE v0.9.1 构建并验证，建议使用 v0.9.1。

文件位置：
  独立 runner：<runner EXE 目录>\plugins\gta6-custom-radio\
  Frontier：   <runner>\bin\script-host\gta6-custom-radio\

移动安装前备份：music、removed-music、radio.ini、youtube.txt、netease.txt、
netease-cookies.txt、plex.txt、subsonic.ini、logo.png 以及自定义主题文件。

缓存与重置：
  cache\youtube-cache   YouTube / SoundCloud 缓存（youtube_cache_mb，默认 2048 MiB）
  cache\netease-cache   网易云缓存（netease_cache_mb，默认 2048 MiB）
  cache\plex            Plex 缓存
  cache\subsonic        Subsonic 缓存
  tools                 yt-dlp、Deno、FFmpeg 等工具
  loudness.txt          响度测量数据，删除后重新测量
  state.ini             上次电台与来源
旧版放在 cache 根目录的歌曲会在启动时自动迁移到新目录。

常见问题与故障排查
------------------

没有 radio.log：确认实际启动的 runner 的电台目录；独立安装时
gta6-custom-radio.asi 在 plugins 下；也可查看 vise.log。

没有 Custom 电台：下车再上车；检查 radio.log 的 wheel: 行，确认没有旧版
gta6-fm.asi。

没有声音：检查所选来源、Custom 音量、游戏媒体音量；扬声器还要检查自身音量。

没有本地音乐来源：确认歌曲在当前配置的 music 目录，等待几秒后刷新
Sources > Local Files。

网易云歌单 0 首 / 在线歌单不显示：检查网络、链接是否公开，查看 radio.log
里的 youtube: reading、youtube: N song(s) 或 yt-dlp failed。若配置了
netease-cookies.txt，确认首行是 "# Netscape HTTP Cookie File" 且 MUSIC_U
有非空值。

网易云歌曲只有 30 秒：Cookie 未配置/已过期，或账号没有完整播放权限（看广告
免费听权益通常不被 yt-dlp 识别）。用 Check login status 检查；日志中会出现
30-second preview only。

YouTube 无法播放：检查链接可见性和网络，查看日志 youtube: 行；确认
youtube_auto_update=1，重启后重试链接。

进度条或控件提示不显示：在 Appearance 检查 Show progress bar、Show radio
controls；检查 vise.ini 的 enable_overlay 和日志 radio HUD:。

按键不对 / 图标缺失：检查按键绑定、controls_preset、Appearance >
Controller icons；用完整安装包补齐主题文件。

无法在菜单重新绑定：预设会接管全部绑定；把 Controls > Controls preset 改为
Custom 并重启。

设置页一直英文：正常。本 fork 只汉化了电台画面提示，VISE 的 Custom Radio
Settings 设置页保持英文。

加载时黑屏：关闭游戏，尝试在 radio.ini 设置 custom_text=0 后重启。

输入重复触发：若 Larp/Vodka 已处理键盘输入，关闭游戏把 plugins\vise-mnk.asi
改名为 vise-mnk.asi.off 后重启；恢复时改回。

反馈问题时请先保存日志再重启：电台目录的 radio.log 是本次运行日志，
radio.log.1 保存上一次非空日志。请附上 runner、VISE、电台版本、来源、
复现步骤和现象，截图请隐藏私人信息。不要公开 netease-cookies.txt、
plex.txt、subsonic.ini 或任何 token。

已知限制
--------

- 游戏版本索引针对 GTA VI 1.0.2.1，其他版本可能不兼容；
- Linux / Proton 支持不完整；
- 部分播放器可能出现短暂断音或爆音；
- 切换电台瞬间可能听到原曲片段；
- 链接进入的音乐文件夹支持播放，但不支持游戏内移除；
- 控制器轮盘操作需要按住十字键左；游戏若设为“按一下打开轮盘”暂不支持；
- 部分 runner 可能需要兼容面板而不是原生暂停菜单；
- Spotify / Apple Music / TIDAL 已从本 fork 当前构建中移除。

致谢与许可
----------

原始创意与绝大部分实现均来自以下项目与作者，本 fork 仅做增量修改：

- mastersword64：GTA6-FM（https://github.com/mastersword64/GTA6-FM），原始
  PS5 模组、电台轮盘方案和播放器设计；音频解码器 dr_mp3/dr_flac/dr_wav
  （David Reid）与 stb_vorbis（Sean Barrett）也来自其项目。
- letilav0：VISE（https://github.com/letilav0/VISE），脚本扩展与 SDK。
- kunaiss：GTA-6-Custom-Radio-Station
  （https://github.com/kunaiss/GTA-6-Custom-Radio-Station），PC/VISE 移植与
  本 fork 所基于的全部功能。
- 原项目贡献者：gcardoso93、Switchbladd、JaredWogan、Mbappinho 等，以及
  所有测试与反馈者。

本 fork 由 bubble9um 维护，仅在上游基础上增加网易云音乐支持与中文化。
本 fork 引入的问题请反馈到本 fork 仓库，原版问题请反馈到上游仓库。

帮助与链接
----------

本 fork：https://github.com/bubble9um/GTAVI-NeteaseMusic-Custom-Radio-Station
上游原版：https://github.com/kunaiss/GTA-6-Custom-Radio-Station
设置参考：https://github.com/kunaiss/GTA-6-Custom-Radio-Station/blob/main/SETTINGS.md
源代码见 SOURCE.txt；第三方组件许可证见 LICENSE-NativeUI.txt 与
LICENSE-MinHook.txt。
