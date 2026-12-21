Track Workshop 1.1.5 for SWML Community

Edit wheels and suspension directly in the Stormworks vehicle workbench.
Windows x64. Supported game build for this release: Stormworks 1.15.33
(Steam 27424410). Tested with SWML 5.0.4. The editor checks
the game build and disables workbench access on unrecognized builds.
Client-side mod. Multiplayer compatibility has not been tested.

Getting started
1. Enable Track Workshop in SWML and start the game. No world mod selection
   is required. Keep only one copy of this mod active.
2. At the workbench, press Tab and search for hub under Vehicle Control.
   Place Track Workshop - Drive Hub on each side. Mirror across X.
   This editor works with its own hubs. It cannot convert vanilla tracks.
3. Back up the vehicle XML and matching component folder before editing.
   Press F7 or F6. Choose EN for English or JA for Japanese (default).
   Editing a recognized legacy hub immediately updates it on the workbench.
4. Drag a wheel, hold Shift to lock an axis, or type a value in the panel.
   Check linked sides, then Apply any further changes. Save under a new name.

Automatic hub updates
Opening the panel on a configured track, switching to it, or starting an
Alt-click edit rebuilds compatible older hubs using their own settings.
Matching linked sides are checked together. Only outdated members change.
Viewing a vehicle with the panel closed makes no changes. New, unconfigured
hubs get a version on their first Apply. The update keeps existing ports
and audio capabilities. It does not enable optional grip or add ports.
A failed check leaves the original tracks in place. Newer version stamps
are protected against downgrade. Esc cancels later draft edits only.
Stormworks Undo cannot reverse a hub update or an applied change.
Use the game's vehicle Save to keep changes. Without saving, loading an
old file again will repeat the update when you start editing.

旧版の自動更新
配置済みの履帯の編集を始めると、対応する旧版を作業台上で自動更新します。
左右連動中は両側を確認し、旧版だけを更新します。見るだけでは更新しません。
更新後に仮編集を破棄しても自動更新は残ります。残すには車両を手動で保存してください。
新しい駆動輪は最初の「適用」で版番号を記録します。

Vanilla-style track grip
Drive > Grip > Vanilla-style track grip is an optional approximation of vanilla
Small tracks. Start with both grip controls at 100% and apply both sides.
The model scales both force components before limiting their combined
magnitude. A shared-step guard limits oscillation on light vehicles.
Brake hold resets on saturation or loss of contact to limit rebound.
Stock drive response turns on with this option and remains on when you
disable it. Disabling stock drive also disables this option. Reset grip
resets the percentages only. Existing hubs keep their selected drive model.
This setting affects Track Workshop hubs only.

駆動 → グリップ → 純正の履帯に近いグリップ
純正の小型履帯を基準にしています。前後と横を100%にして左右に適用すると、従来版と比べやすくなります。
軽い車体や多軸の履帯には振動を抑える制限があり、純正と完全には一致しません。
この項目をオンにすると「純正寄せの駆動」も有効になります。オフに戻しても
駆動方式は変わりません。「前後・横グリップを戻す」は数値だけを戻します。

Details and layout
Click the blue circled i next to a setting for its purpose, scope and
input range. Back to editing preserves pending text. Use Shift by for
relative movement and Set centre for absolute coordinates. The number
field resets after each shift. Type an explicit value to level mixed
groups. Position locks cover dragging, typed positions and bulk moves.
Load shows base mass and the resulting mass supported by one track.
The group spacing and automatic fitting tools last for the current edit.
Apply stores the resulting geometry.

Controls and limits
Ctrl+Z undoes up to 40 draft edits. Discard removes the whole draft.
Closing preserves the draft and hides guides. Tracks remain visible.
Change shortcuts in SWML Settings. Use None to disable a shortcut.
When Apply is unbound, Enter outside a number field can spawn the vehicle
and discard a draft. Use the on-screen Apply button.
The editor reads the first 32 supported hubs and draws up to 512 parts
per track. For long tracks, increase pitch or disable split shoes.
New Drive Hubs start muted. Raise track volume in Style to enable the
recorded loop. Older hubs keep their own assets and audio capabilities.
Experimental arms and axles may appear distorted as the vehicle turns.

Static ride height compensation
In Susp. / Travel, use static ride height, then turn on
Hold static ride height. Capture the current travel split before adjusting
the shared spring. Axle-specific spring values resume when hold is off.
Axle damping remains editable. This is a passive static load correction.
Reapply after changing the mass or COM. The target assumes level ground,
enough suspension travel and a COM inside the supported area.

Moving wheels and tuning suspension
Layout / Move row translates unlocked road wheels without re-spacing.
Drag a road wheel with that page open or enter a centre or relative shift.
Shift constrains dragging. Confirm a linked draft on either side before
applying. Switching tabs accepts valid input. Escape cancels input.
Susp. / Travel uses static ride height. New hubs start with nominal
spring droop (150 mm at 100%, progressive above 260 mm). Old hubs retain
load-based droop until switched. The estimate allows 10 mm ground height
variation in spring mode. Manual droop and bump change total travel while
keeping the other value. Restore auto to follow spring or load again.
Spring 10-500%, damping 0-500%. A per-axle override takes priority.
Drive load accepts 0.0001 steps including zero. Half-track settings
allocate 1-100% of supported mass to tracks. Z bias changes the estimated
load distribution and load-based droop. Anti-lift shifts propulsive
force toward COM height. Start at zero and test in small increments.
These are design estimates. The editor cannot measure tyre reactions.

日本語
各設定の左にある水色の i を押すと、対象・意味・入力範囲などを確認できます。
「編集に戻る」で入力途中の数値を残したまま戻れます。× は詳細を閉じます。
列移動の「今の位置から移動」は指定量を足し、入力欄が0に戻ります。
「中心を指定」は移動後の座標です。位置ロックは個別入力、ドラッグ、一括移動に対応します。
高さの混在時は直接入力で揃えます。段差を残す場合は「配置 → 列移動」を使います。
組の条件と自動調整は今回の編集用です。適用時は配置結果を保存します。
懸架 → 車高・伸縮 で「配置基準　静止時の高さ」をオンにし、
「静止時の車高を維持」をオンにします。切替時の各軸の伸びと縮みを保持し、
全体のばねの硬さを変えても設計位置での支持力を維持します。
軸別のばねはオフにすると復帰し、減衰は維持中も軸別に調整できます。
重量や重心を変更したら再適用してください。平地で十分なストロークがあり、
重心を接地範囲内で支えられることが前提です。走行中の姿勢は固定しません。
配置 → 列移動で転輪をドラッグ。Shiftで前後または上下だけ移動します。
列の中心は移動する軸の最小値と最大値の中点です。移動量は毎回加算します。
懸架 → 車高・伸縮で静止時の車高基準をオンにすると伸びと縮みを入力できます。
個別入力すると手動優先になります。ばね追従に戻すにはその軸の自動復帰を押します。
旧車は荷重基準、新設はばね基準です。水色と橙は作業台での推定値です。
荷重 → 分担と補正の履帯で支える割合は左右合計で履帯が支える割合です。
前輪が25%を受け持つ想定なら75%を指定します。タイヤ荷重は自動計測しません。
新設駆動輪は初期音量0です。外観・音から調整できます。

Audio credit
M4 tank recording by craigsmith, CC0, excerpt filtered and looped.
https://freesound.org/people/craigsmith/sounds/438120/

Active suspension
Connect the same composite signal to both Suspension Control ports.
Number channels in metres: 1 lift, 2 front up (+Z), 3 right up.
Zero returns to neutral. Linked editing does not create wiring.

Updates
Use the SWML launcher to install the Community update with the game
closed. If switching from a manual install, back up the old mod folder
outside mods first. Keep only one installation. Restore only your
settings.overrides.ini if needed. Do not mix DLLs or script versions.

Source and support
https://github.com/okamuru/TrackWorkshop
SWML Community source and build instructions
https://github.com/okamuru/TrackWorkshop/tree/swml-community-1.1.5
