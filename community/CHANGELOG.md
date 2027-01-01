## 1.1.6

- Added a bilingual workbench guide and a support link to the SWML page.
- Shortened the launcher guide and kept it in English for readability.
- The editor, Drive Hub, vehicle data and default settings are unchanged.

SWML の配布ページに日英の操作ガイドと不具合報告先を追加しました。ランチャーの説明は英語に統一しました。ゲーム内の日本語表示や履帯の動作は従来どおりです。

## 1.1.5

- Load the stock mount as a separate, verified mesh using SWML assets.
  Keep the mesh and script together when installing the mod.
- Simplify the geometry compiler and reduce the JavaScript features it
  initializes. The generated wheel settings and grip model are unchanged.
- Separate Japanese labels with standard spaces. Retain all shortcuts.

Changes since the last SWML Community release (1.0.3)

- Edit an older track to update compatible Drive Hubs on the workbench.
  Back up first. The update takes effect before Apply. Save manually to
  keep it. Linked sides retain their settings, ports and grip choices.
- Move a row of unlocked road wheels together by dragging or typing a
  shift or centre. Switch between linked sides and keep the current page.
- Set droop and bump independently or let spring stiffness determine
  droop. Hold static ride height balances axle support while preserving
  the travel split. Adjust global stiffness and individual damping.
- Set the share of weight carried by tracks, shift the assumed load
  centre and reduce nose lift. Drive load now adjusts in 0.0001 steps.
- Try Vanilla-style track grip under Drive / Grip. Braking and turning
  share traction. Existing tracks keep their selected model.
- Use the blue info buttons for English or Japanese help. Mixed values,
  wheel locks, overlapping wheels and relative shifts are clearer.
- New hubs include a recorded track loop with volume set to zero.
  Older hubs keep their existing audio capabilities.

主な変更点

- 対応する旧版の履帯は編集開始時に作業台上で自動更新。車両の保存は手動です。
- 転輪列の一括移動、静止時の車高維持、伸びと縮みの個別指定に対応しました。
- 履帯の荷重分担、前浮き抑制、駆動負荷の微調整と「純正の履帯に近いグリップ」を追加しました。
- 各項目の説明を日英で表示できます。新しい駆動輪の履帯音は初期音量0です。

## 1.0.3

- Prepared the native C17 and C++20 build for SWML Community.
- Switched to SWML-provided paths and the SDK asset reader.
- Kept the silent Drive Hub, EN/JA panel and existing shortcut settings.
- Rebuilt the Drive Hub with the Stormworks component compiler.

## 1.0.2

- New Drive Hubs are silent. Older hubs retain their audio.

## 1.0.1

- Added language switching and removed the per-session edit quota.
