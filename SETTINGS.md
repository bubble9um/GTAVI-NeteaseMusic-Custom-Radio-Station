# Custom Radio 设置参考

打开 **Pause → Custom Radio Settings**，高亮某一项即可查看默认值和说明。下表默认值使用 INI 中的写法，不是你的当前值。

开关切换后立即保存；列表滑块松开或停止调整后保存；选项选中即保存；文本、录制的快捷键和精确数值需要选 **Save** 才生效，返回会丢弃草稿。台标文件名只能改 INI，启动时加载。切换窗口不会丢失当前页面和未保存文本。

**Restore default** 立即恢复选中项；**Restore all** 只重置当前标签页。如果设置与手动改文件冲突，不会重置。

**Controls** 分组包含手柄轮盘操作和键盘快捷键；只有快进/快退需要打开 Custom 轮盘或扬声器界面。**Controller icons** 在 **Appearance** 中。想整套替换快捷键请看 [按键预设](#按键预设)。

**Settings** 和 **Advanced** 指游戏内菜单位置；**仅 INI** 表示不在菜单里显示，文件位于游戏 `bin` 目录下的 `plugins/gta6-custom-radio/radio.ini`。自播（own-player）设置只在 mod 自己播放音频时生效；使用游戏音频时，扬声器范围、方向和闷音由游戏处理。

> 说明：本 fork 已移除 Spotify、Apple Music、TIDAL 的播放控制（当前构建使用空实现替代），因此本表不再列出这些音源相关设置。它们不影响本地音乐、YouTube / SoundCloud、网易云音乐、Plex、Subsonic。

## 播放与音量

| 键 | 位置 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `volume` | Settings | `90` | 单独设置 Custom Radio 的音量。使用游戏音频时，Custom 90% 约等于内置电台 100%（因歌曲而异）。 |
| `game_radio_volume` | Settings | `100` | 单独缩放内置电台音量，100% 保持原样。游戏的媒体滑块仍然生效。 |
| `shuffle` | Settings | `0` | 随机播放本地、YouTube、Plex、Subsonic 曲目。默认关闭，按顺序播放。游戏内按原来的暂停键（`key_pause`、`pad_pause`、`pad_wheel_pause`）会切换它并写回本行。 |
| `remember_position` | Settings | `0` | 重启后从上次歌曲和位置继续（音乐文件夹、YouTube / SoundCloud、Plex、Subsonic）。记录在 `state.ini`。 |
| `repeat_count` | Settings | `1` | 重复歌曲时再播放几次（轮盘长按 `pad_wheel_hold_repeat`：默认 R3；预设中为 X / 方块；或 `key_repeat`）。`0` 表示一直重复到再次操作或切歌。 |
| `radio_clock` | Settings | `1` | 切走电台或超出范围时，曲目列表继续推进。直播流和暂停状态下不计时。 |
| `pause_when_unfocused` | Settings | `0` | 切换到其他应用时暂停 Custom；设置窗口本身视为游戏的一部分。 |
| `level_songs` | Settings | `1` | 均衡本地、YouTube、Plex、Subsonic 曲目的响度。优先用 ReplayGain，否则后台测量；从下一首开始生效。 |
| `mode` | 仅 INI | `wheel` | 激活方式：`wheel` 在轮盘添加车站；`hotkey` 需要先绑定开关快捷键；`radio_off` 在选中 Radio Off 时播放 Custom。 |
| `game_sound` | 仅 INI | `1` | 使用游戏扬声器和音效，而不是 mod 自带播放器。需要轮盘模式、音频索引和可用钩子。 |
| `music_boost` | Advanced | `6` | 通过游戏播放 Custom 音乐时增加的增益，范围 -12 到 +18 dB（40% = 0 dB，60% = +6 dB）；引擎会限制峰值。 |
| `level_target` | Advanced | `-12` | 响度均衡目标（数值越大越响），滑块范围 -20 到 -10 LUFS（80% = -12 LUFS）；从下一首开始生效。 |
| `level_mode` | Advanced | `track` | `track` 逐曲均衡；`album` 保留有专辑标签歌曲的相对响度，缺少专辑数据时回退到逐曲。 |
| `silence_clone` | 仅 INI | `1` | 自播模式下移除被复制电台里的原版歌曲。 |
| `long_show` | 仅 INI | `1` | 使用游戏音频时，Custom 的隐藏轨道覆盖 The Vault 的 83 分钟节目，减少换流；设为 `0` 恢复普通歌曲。 |
| `mute_game_radio` | 仅 INI | `1` | 回退播放器在车内选中 Custom 时静音内置电台；游戏音频正常或 Radio Off 模式下无效。 |
| `media_slider` | 仅 INI | `1` | 媒体滑块对应的内部混音通道；设为 `-1` 禁用钩子。除非排查问题，保持默认。 |

## 世界电台

| 键 | 位置 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `world_genre` | Settings | `any` | 哪些世界电台可以选中 Custom。`any` 使用概率滑块；`none` 禁止；具体流派使用游戏口味匹配。需要游戏音频，只影响之后的选择。 |
| `world_share` | Settings | `10` | `any` 模式下可选中 Custom 的世界电台概率（占可选电台的百分比，不是附近全部车辆）。 |
| `car_share` / `place_share` | 仅 radio.ini | 未设置 | `any` 模式下分别为车辆和地点单独设置概率（0–100）；未设置时沿用 `world_share`。 |
| `play_outside_car` | 仅 INI | `1` | 自播模式下下车后仍可听到 Custom（车电台需保持开启并选中 Custom）。 |
| `outside_range` | 仅 INI | `35` | 自播模式下车外传播距离（5–100 米）。 |
| `outside_volume` | 仅 INI | `0.7` | 自播模式下车外紧邻车辆处的音量。 |
| `car_muffle` | 仅 INI | `0.5` | 自播模式下车外听到的车载电台闷音程度。 |
| `play_from_radios` | 仅 INI | `1` | 自播模式下从附近调到 Custom 的扬声器播放。 |
| `radio_range` | 仅 INI | `15` | 自播模式下扬声器传播距离（5–100 米）。 |
| `radio_volume` | 仅 INI | `0.8` | 自播模式下世界扬声器附近的音量。 |
| `spatial_sound` | 仅 INI | `1` | 自播模式下模拟声源方向与额外闷音。 |

## 轮盘与外观

| 键 | 位置 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `station_name` | Settings | `Custom` | 轮盘上的电台名称。需要启用自定义电台文字，重新打开轮盘可见。 |
| `custom_text` | 仅 INI | `1` | 让 Custom 在轮盘上使用自己的名称和歌曲文字。 |
| `station_icon` | 仅 INI | `-1` | 游戏图标回退：`-1` 用隐藏的 Thrillbilly 槽位，`0` 用旧图标，`1-22` 用编号电台；默认 CUSTOM 图标使用隐藏槽位。 |
| `custom_logo` | 仅 INI | `logo.png` | 电台目录中的自定义图片优先；没有 `logo.png` 时使用插件内置 CUSTOM 图。留空则只用游戏图标。`logo-off.png` 在 Custom 未播放时显示（VISE 0.4+），启动时加载。 |
| `song_lines` | Settings | `1` | 在轮盘电台名下方显示歌名和歌手，需要自定义电台文字，重开轮盘生效。 |
| `show_song` | 仅 INI | `1` | 允许通过轮盘文本模板在主标签中显示歌曲信息。 |
| `wheel_text` | 仅 INI | `"{station}"` | 主标签模板，可用 `{station}`、`{title}`、`{artist}`、`{song}`，`~n~` 表示换行。 |
| `song_max_chars` | 仅 INI | `40` | 轮盘歌曲文字最大长度（1-128），0 为不限制。 |
| `song_bar` | Settings | `1` | 在轮盘和扬声器界面显示进度与时长。 |
| `now_playing` | Settings | `1` | 何时弹出“正在播放”卡片：`0` 关闭，`1` 仅切电台/来源/跳过时，`2` 每首新歌都显示。 |
| `now_playing_seconds` | Advanced | `4` | 卡片停留时间（秒，0.5-10；菜单以毫秒显示）。 |
| `now_playing_x` | 仅 INI | `0.0165` | 卡片左边缘位置，按屏幕宽度比例。 |
| `now_playing_y` | 仅 INI | `0.695` | 首选下边缘位置，按屏幕高度比例；会自动上移避开控件或 HUD。 |
| `bar_x` | 仅 INI | `0.4350` | 轮盘进度条水平起点，按屏幕宽度比例。 |
| `bar_y` | 仅 INI | `0.2850` | 轮盘进度条垂直位置，按屏幕高度比例。 |
| `bar_width` | 仅 INI | `0.1220` | 轮盘进度条宽度，按屏幕宽度比例。 |
| `bar_height` | 仅 INI | `0.0055` | 轮盘进度条粗细，按屏幕高度比例。 |
| `bar_text` | 仅 INI | `0.0250` | 进度条时间文字大小，按屏幕高度比例。 |
| `bar_color` | 仅 INI | `FD8AB4` | 进度填充色：`RRGGBB` 或带透明度的 `RRGGBBAA`。 |
| `lyrics` | Settings | `0` | 在屏幕底部显示当前同步歌词（来自 LRCLIB，需联网；无同步歌词则不显示）。 |
| `lyrics_x` | 仅 INI | `0.50` | 歌词水平位置，按窗口宽度比例；0.5 居中。 |
| `lyrics_y` | 仅 INI | `0.94` | 歌词上边缘，按窗口高度比例。 |
| `lyrics_size` | 仅 INI | `0.021` | 歌词文字高度，按窗口高度比例。 |
| `lyrics_color` | 仅 INI | `FFD9A0` | 歌词颜色：`RRGGBB` 或 `RRGGBBAA`。 |
| `lyrics_bg` | 仅 INI | `00000000` | 背景条颜色；alpha 为 `00` 时不画背景条。 |
| `lyrics_shadow` | 仅 INI | `1` | 歌词文字阴影。 |
| `lyrics_italic` | 仅 INI | `1` | 歌词斜体。 |
| `lyrics_weight` | 仅 INI | `400` | 歌词字重（100 细到 900 粗）。 |
| `lyrics_note` | 仅 INI | `1` | 歌词前显示音符。 |
| `lyrics_track` | 仅 INI | `0` | 歌词前显示 `歌名|歌手: `。 |
| `lyrics_title_chars` | 仅 INI | `20` | 前缀中歌名最大字数，0 不限制。 |
| `lyrics_artist_chars` | 仅 INI | `16` | 前缀中歌手最大字数，0 不限制。 |
| `lyrics_font` | 仅 INI | 空 | 字体名；留空时拉丁文字用 Segoe UI，其他文字用中文字体。 |
| `lyrics_offset_ms` | 仅 INI | `0` | 歌词整体提前（负）或延后（正）毫秒数。 |
| `lyrics_max_chars` | 仅 INI | `90` | 歌词最大字数，超出加省略号；0 不限制。 |
| `cover_art` | Settings | `1` | 在“正在播放”卡片显示封面。本地歌曲查找 `cover.jpg` / `folder.jpg` 或标签封面；流媒体应用读取 Windows 媒体控件图片。叠加层需要 VISE 0.6+。 |
| `show_controls` | Settings | `1` | 在轮盘和支持的扬声器界面显示按键提示（仅显示当前预设的设备和动作，长按显示时间如“长按 4 秒”）。 |
| `vol_bar_height` | 仅 INI | `0.085` | 轮盘音量指示条高度，按屏幕高度比例。 |
| `vol_bar_seconds` | 仅 INI | `2` | 音量改变后指示条停留秒数（0-10），之后半秒淡出；0 立即淡出。 |
| `speaker_bar_x` | 仅 INI | `0.4350` | 扬声器界面进度条水平位置。 |
| `speaker_bar_y` | 仅 INI | `0.2800` | 扬声器界面进度条垂直位置。 |

## 控制

### 按键预设

在 **Settings → Controls** 顶部选择 **Controls preset**，或在 `radio.ini` 设置 `controls_preset`。**修改后需要重启游戏**，保存时菜单会提醒。

| 值 | 说明 |
| --- | --- |
| `custom` | 默认，使用下方各自的 `key_*` / `pad_*` 绑定（游戏内菜单可编辑）。 |
| `auto` | 键盘和手柄方案同时启用，控件提示跟随最后使用的设备。 |
| `xbox` | 仅 Xbox 手柄轮盘操作。 |
| `dualsense` | 使用 PlayStation 按键名称的相同手柄方案。 |
| `keyboard` | 仅键盘快捷键，不显示手柄按键。 |

预设会接管除“额外切换随机播放”和“Custom 开关”外的所有绑定；其他未列出的按键会被清空。预设选中时，菜单里对应绑定显示为灰色，其他 `key_*` / `pad_*` 行被忽略；`key_shuffle`、`pad_shuffle`、`key_toggle`、`pad_toggle` 始终来自你自己的设置。原来的暂停键（`key_pause`、`pad_pause`、`pad_wheel_pause`）现在都用于切换随机播放，预设中的对应按键保持不变（RS / R3 / P）。

手柄预设基于“长按十字键左打开轮盘”：左侧十字键、肩键、A/Cross 留给游戏使用，操作集中在右侧：

| 轮盘/扬声器界面操作 | `xbox` | `dualsense` | `keyboard` |
| :--- | :--- | :--- | :--- |
| 下一首 / 上一首 | 轻按 Menu / View | 轻按 Options / Create | `=` / `-` |
| 下一个 / 上一个来源 | 长按 Menu / View（4 秒） | 长按 Options / Create（4 秒） | `.` / `,` |
| 音量升 / 降 | Y / B | 三角 / 圆圈 | `0` / `9` |
| 快进 / 快退 | RT / LT | R2 / L2 | O / U（长按） |
| 切换随机播放 | 长按 RS（2 秒） | 长按 R3（2 秒） | P |
| 重复歌曲 | 长按 X（2 秒） | 长按 方块（2 秒） | `[` |
| Custom 开关、额外随机播放键 | 自定义 | 自定义 | 自定义 |

长按和轻按共用一个按键时，松开才切歌，因此长按不会同时触发切歌。长按时长在 **Controls → Controller - Radio wheel** 修改（`source_hold_seconds`、`pause_hold_seconds`、`repeat_hold_seconds`，0-10 秒，0 表示按下立即生效）；控件提示会显示例如“下一个来源（长按 4 秒）”。

如果游戏设置的是“按一下十字键左打开轮盘”而不是长按，目前只支持按住十字键左期间的手柄轮盘操作。

### 全部绑定

| 键 | 位置 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `controls_preset` | Settings | `custom` | 使用 `auto`、`xbox`、`dualsense` 或 `keyboard` 预设；`custom` 使用下面的单独绑定。修改后重启。 |
| `key_toggle` | Settings | 未分配 | 轮盘模式可选。LarpCity 用 F8 做车辆镜头自动回正，注意避开。 |
| `key_pause` | Settings | `PAUSE` | 切换随机播放开 / 关并保存到 `radio.ini`（原暂停键）。仅在 Custom 被选中时生效。 |
| `key_next_track` | Settings | `END` | 跳到当前来源下一首。 |
| `key_prev_track` | Settings | `HOME` | 回到当前来源上一首。 |
| `key_vol_up` | Settings | `=` | 不打开轮盘，把 Custom 音量提高 5 点。 |
| `key_vol_down` | Settings | `-` | 不打开轮盘，把 Custom 音量降低 5 点。 |
| `pad_toggle` | Advanced | 未分配 | 在车内打开或关闭 Custom。 |
| `pad_pause` | Advanced | 未分配 | 切换随机播放开 / 关并保存到 `radio.ini`（原暂停键）。 |
| `pad_next_track` | Advanced | 未分配 | 跳到当前来源下一首。 |
| `pad_prev_track` | Advanced | 未分配 | 回到当前来源上一首。 |
| `pad_vol_up` | Advanced | 未分配 | 不打开轮盘，提高 Custom 音量 5 点。 |
| `pad_vol_down` | Advanced | 未分配 | 不打开轮盘，降低 Custom 音量 5 点。 |
| `pad_shuffle` | Advanced | 未分配 | 额外随机播放切换键，随时可用，同样保存到 `radio.ini`。 |
| `pad_repeat` | Advanced | 未分配 | 随时重复当前歌曲或停止重复，例如 `LB+DOWN`。仅 `controls_preset=custom` 时生效。 |
| `pad_wheel_hold_repeat` | Settings | `X` | 在打开的轮盘上长按（`repeat_hold_seconds`）重复当前歌曲，再次长按停止（Xbox 为 X，PlayStation 为方块）。与 `pad_wheel_pause` 同键时以其他长按动作为准，请勿把两个长按绑到同一键。 |
| `scrub_step_seconds` | Controls → Radio wheel | `5` | 在轮盘/扬声器界面，完全按下 R2/RT 或 L2/LT 每次快进/快退的秒数（1-20；轻按始终 1 秒；长按连续）。 |
| `key_scrub_fwd` | Settings | `O` | 在轮盘/扬声器界面打开时长按，每次快进 1 秒。 |
| `key_scrub_back` | Settings | `U` | 在轮盘/扬声器界面打开时长按，每次后退 1 秒。 |
| `key_shuffle` | Settings | 未分配 | 额外随机播放切换键，随时可用，同样保存到 `radio.ini`（`key_pause` 是原来的暂停键）。 |
| `key_repeat` | Advanced | 未分配 | 重复当前歌曲或停止重复；键盘/自动预设设为 `[`，Xbox/PS 预设不分配。 |
| `wheel_volume` | Settings | `1` | 允许在轮盘或支持的扬声器界面用音量键。Custom 与内置电台音量分别保存。 |
| `button_names` | Settings | `auto` | 设置页、轮盘和扬声器界面的按键名称；`auto` 跟随最后使用的设备，强制样式不改变绑定。 |
| `pad_wheel_vol_up` | Settings | `Y` | 在轮盘/支持的扬声器界面提高当前电台音量。 |
| `pad_wheel_vol_down` | Settings | `B` | 在轮盘/支持的扬声器界面降低当前电台音量。 |
| `volume_step` | Settings | `5` | 每次轮盘音量按键调整的百分点（1-10）；其他音量快捷键固定为 5 点。 |
| `pad_wheel_next_track` | Settings | `UP` | 在轮盘/扬声器界面下一首。 |
| `pad_wheel_prev_track` | Settings | `DOWN` | 在轮盘/扬声器界面上一首。 |
| `pad_wheel_pause` | Settings | `RS`（R3） | 在轮盘/扬声器界面长按切换随机播放（原暂停键）；PS / Xbox 预设分别为 R3 / RS。 |
| `pad_wheel_hold_next_source` | Settings | 未分配 | 在轮盘/扬声器界面长按切到下一个来源；可与下一首共键，轻按松开切歌。 |
| `pad_wheel_hold_prev_source` | Settings | 未分配 | 在轮盘/扬声器界面长按切到上一个来源；可与上一首共键。 |
| `pause_hold_seconds` | Settings | `2` | `pad_wheel_pause`（长按切换随机播放）的秒数（0-10 秒，0 = 按下立即生效）。 |
| `repeat_hold_seconds` | Settings | `2` | `pad_wheel_hold_repeat` 长按时长（0-10 秒，0 = 按下立即生效）。 |
| `source_hold_seconds` | Settings | `4` | 来源切换长按时长（0-10 秒，0 = 按下立即生效，此时同键轻按切歌不会触发）。 |
| `pad_wheel_source` | Settings | `X` | 在轮盘/扬声器界面切换 Custom 来源。 |
| `pad_next_source` | Advanced | 未分配 | 在 Custom 的可用音乐来源中向后切换。 |
| `pad_prev_source` | Advanced | 未分配 | 在 Custom 的可用音乐来源中向前切换。 |
| `key_next_source` | Settings | `PGDN` | 在可用音乐来源中向后切换。 |
| `key_prev_source` | Settings | `PGUP` | 在可用音乐来源中向前切换。 |

## 音乐来源

**Local Files**（**Sources → Library**）列出 `music` 文件夹及子文件夹中支持的音频文件；可用 **Open Music Folder** 打开资源管理器，外部修改后可用 **Refresh list** 刷新。删除的歌曲会保留原目录结构存放在单独的 `removed-music` 中，恢复时把 `removed-music\{entry}\Album\intro.wav` 移回 `music\Album\intro.wav`。

**Plex** 在 `radio.ini` 旁的 `plex.txt` 配置（服务器、令牌、播放列表/音乐库选择和缓存上限）；编辑后重启重连。游戏菜单不显示令牌。

**Subsonic**（Navidrome、Gonic 等）在 `radio.ini` 旁的 `subsonic.ini` 配置（服务器、用户名、密码、library/shuffle/playlist 选择、码率限制和缓存上限）；编辑后重启重连。游戏菜单不显示登录信息。各项含义见 [README.md](README.md) 的 Subsonic 章节。

| 键 | 位置 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `youtube_auto_download` | 仅 INI | `1` | 自动下载缺失的 YouTube 辅助工具；关闭后需自行把 yt-dlp、Deno、FFmpeg 放入 `tools`。 |
| `youtube_auto_update` | 仅 INI | `1` | 启动时检查 yt-dlp 更新。 |
| `youtube_cache_mb` | Advanced | `2048` | YouTube / SoundCloud 磁盘缓存上限（MiB），位于 `cache\youtube-cache`；0 关闭缓存但可继续播放；超过 16 GiB 时菜单会提示磁盘占用。 |
| `netease_cache_mb` | Advanced | `2048` | 网易云音乐缓存上限（MiB），位于 `cache\netease-cache`，与 YouTube 缓存互不影响；0 关闭缓存但可继续播放；旧缓存会在启动时自动迁移。 |
| `youtube_preload` | Advanced | `off` | 切到 YouTube 来源时后台预存后续歌曲：`off` 只存接下来几首；`songs` 存 `youtube_preload_songs` 首；`size` 最多存 `youtube_preload_mb` MiB。已保存的歌曲计入；需要缓存开启。 |
| `youtube_preload_songs` | Advanced | `50` | `youtube_preload=songs` 时预存歌曲数量（1-1000）；缓存满时提前停止。 |
| `youtube_preload_mb` | Advanced | `500` | `youtube_preload=size` 时预存容量（MiB，最小 50）；不能超过 `youtube_cache_mb`，并会在缓存 95% 处停止。 |

## 故障排查备注

- 本 fork 已移除 Spotify / Apple Music / TIDAL 相关设置与音源，不需要配置 `spotify*`、`apple_music*`、`tidal*`、`soloist*` 等键。
- 正确配置的 `netease-cookies.txt` 第一行必须是 `# Netscape HTTP Cookie File`，并包含非空的 `MUSIC_U`。
- 试听片段提示：日志出现 `netease: 30-second preview only (cookie expired or account has no full-track access)` 时，表示 Cookie 过期或账号无该曲完整播放权限（“看广告免费听”临时权益通常不被 yt-dlp 识别），不一定是文件格式错误。
