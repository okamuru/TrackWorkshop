// Included inside the fieldHelp switch. Shared explanations use the target shown above the text.
case TW_WHEEL_Z:
 return english?L"Move the selected axle along Z. Positive is forward. Passing another axle changes its index.":L"選んだ軸を前後に移動します。＋Z は前。軸を追い越すと番号が入れ替わります。";
case TW_WHEEL_Y:
 return english?L"Height of the selected axle centre. Raising it may lift the wheel off the ground. Use group alignment to level the bottoms.":L"選んだ軸の中心の高さです。上げると接地しなくなることがあります。下端を揃えるには一括の接地面を使います。";
case TW_DIAMETER:
 return english?L"Base diameter on this axle. Per-wheel overrides take priority.":L"この軸の標準直径です。複輪で個別に指定した輪は個別値が優先されます。";
case TW_WIDTH:
 return english?L"Default width of one wheel. Check total width including gaps on the Multi page.":L"同軸の輪1枚の標準幅です。複輪で幅とすき間を合わせた全幅を確認できます。";
case TW_TRAVEL: case TW_ROW_TRAVEL:
 return english?L"Total suspension movement equals droop plus bump. Shortening it can limit droop. Check the split on the Travel page.":L"上下に動ける総距離です。伸びと縮みの合計で、短くすると伸びが制限されます。懸架の車高・伸縮で内訳を確認できます。";
case TW_LANE:
 return english?L"Move this axle sideways. Manual positioning turns off automatic staggering.":L"選んだ軸を左右にずらします。手動で位置を変えると千鳥配置の自動調整を解除します。";
case TW_BELT:
 return english?L"Width of the track. Linked drive wheel width and staggered road wheels follow this setting.":L"履帯そのものの幅です。幅連動中の駆動輪と千鳥配置の転輪にも影響します。";
case TW_SAG:
 return english?L"Base sag on the upper run. Increasing tension reduces it. Length control adjusts sag while moving.":L"上側の基準のたるみです。張りを大きくすると減ります。履帯長を維持すると走行中に自動調整されます。";
case TW_ROW_COUNT:
 return english?L"Includes road, guide and support axles in this row. Excludes the main idler and separate return row. Unlock positions before changing count.":L"列の転輪・誘導軸・支持軸の合計です。主誘導輪と独立した支持輪列は含みません。軸数変更にはロック解除が必要です。";
case TW_SPAN: case TW_UPPER_SPAN:
 return english?L"Distance between the end axle centres, excluding radii. To translate the row, move its centre instead.":L"両端の軸の中心間距離です。車輪の直径は含みません。列全体の位置を変えるには中心を移動します。";
case TW_GAP:
 return english?L"Minimum clearance used for automatic fitting. Spacing is based on the largest road wheel.":L"自動で軸数を決めるときの最小すき間です。最大の転輪直径に基づいて配置を計算します。";
case TW_GROUP:
 return english?L"Number of adjacent axles in a group. Use with the extra gap. Grouping is a tool for this editing session.":L"隣り合う何軸を1組にするかを指定します。組間の追加幅と一緒に使います。配置条件は今回の編集用です。";
case TW_EXTRA:
 return english?L"Extra distance between groups. Within a fixed span, gaps inside groups shrink. The resulting geometry is saved.":L"組と組の間だけに加える幅です。列長が一定なら組の中の間隔が狭くなります。適用後は配置が残ります。";
case TW_SYNC:
 return english?L"Fit axle count to span, diameter and gap. Turn off for manual count. The resulting layout is saved.":L"列長・直径・すき間から軸数を決めます。個数を指定したいときはオフ。適用後は実際の配置を保存します。";
case TW_STAGGER:
 return english?L"Alternate the wheels between lateral lanes. Width may shrink to fit. Locked axles stay in place.":L"転輪を左右交互にずらします。必要に応じて輪の幅を狭めます。位置をロックした軸は動きません。";
case TW_EVEN:
 return english?L"Re-space the row with its current group gaps. Use uniform spacing below to remove extra gaps.":L"現在の組間の追加幅を保って並べ直します。組ごとのすき間を消すには下の均等配置を使います。";
case TW_ROW_DIAM:
 return english?L"Set a common base diameter for this row. Automatic fitting may also change the axle count.":L"列の全軸の標準直径を同じ値にします。自動調整が有効なら軸数も再計算します。";
case TW_ROW_WIDTH: case TW_ODD_WIDTH: case TW_EVEN_WIDTH: case TW_UPPER_W:
 return english?L"Set the same width per wheel for the target group. Per-wheel overrides are retained.":L"対象の軸に同じ1枚幅を設定します。個別に指定した輪の幅は残ります。";
case TW_ROW_Y:
 return english?L"Level all unlocked axles at one Y value. To retain height differences, use Layout > Move row and shift vertically.":L"入力した高さに全軸を揃えます。ロック軸は固定です。今の段差を保つには「配置 → 列移動」で上下に動かします。";
case TW_OVERLAP:
 return english?L"Longitudinal overlap in automatic staggered layouts. Wheels in the same lane still need clearance.":L"自動かつ千鳥配置で、隣の転輪と前後方向に重ねる割合です。1つ飛ばした同じ側の輪同士の間隔も確保します。";
case TW_UPPER_ENABLE:
 return english?L"Turn the separate upper return row on or off. Support axles assigned within the road row remain.":L"履帯の上側を支える独立した支持輪列を切り替えます。個別に役割を変えた支持軸は残ります。";
case TW_UPPER_N:
 return english?L"Number of return axles. Both rows together may contain up to 30 axles.":L"上側の支持輪の軸数です。下側の列との合計は30軸までです。";
case TW_UPPER_Z:
 return english?L"Set the midpoint of the return row. The row shifts along Z without changing gaps.":L"支持輪列の端と端の中点を指定します。軸間を保ったまま列全体を前後にずらします。";
case TW_UPPER_Y:
 return english?L"Set the height of return roller 1. Other rollers move by the same amount and keep their offsets.":L"支持輪1番の高さを指定します。他の支持輪も同じ量だけ移動し、段差は残ります。";
case TW_UPPER_D:
 return english?L"Set all return diameters. For one axle use the return wheel size page.":L"独立した支持輪列の直径をすべて同じにします。1軸だけなら支持輪の寸法で指定できます。";
case TW_AXLE_Z: case TW_AXLE_Y:
 return english?L"Main idler centre relative to the drive. With a legacy path, Z changes also redistribute rows set to follow.":L"主誘導輪の中心を駆動輪基準で指定します。従来経路の前後移動では追従中の列も並べ直します。";
case TW_FLIP_Z:
 return english?L"Reverse around the drive, including rows, idler and load bias. Unlock positions first.":L"駆動輪を中心に前後を反転します。列・誘導輪・荷重中心補正の向きも変わります。先に位置ロックを解除してください。";
case TW_HUB_MASS:
 return english?L"Base mass per hub before load sharing. At 400 kg and 75% share, this track supports an estimated 300 kg.":L"履帯とタイヤで分担する前の1基あたりの質量です。400 kg で履帯分担75%なら、この履帯が支える想定は300 kgです。";
case TW_HUB_X: case TW_HUB_Y: case TW_HUB_Z:
 return english?L"Reference centre of mass relative to this mount. Editable when automatic measurement is off.":L"取付点から見た車両重心の参照座標です。自動取得をオフにしたときに手動で指定できます。";
case TW_AUTO_COM:
 return english?L"Estimate mass and centre of mass from vehicle parts. Specify the tyre share separately under Load split.":L"車両の部品から重心と質量を推定します。タイヤが支える割合は「分担と補正」で別に指定します。";
case TW_RIDE_SPRING:
 return english?L"Higher values increase resistance to displacement. With height hold, this applies to all road wheels without changing the captured travel split.":L"値を上げると変位に対する反力が増します。車高維持中は全転輪に共通で、設定済みの伸びと縮みは変えません。";
case TW_RIDE_DAMP:
 return english?L"Resistance to vertical motion. Increase to damp oscillations. Per-axle values take priority.":L"上下の動きに対する抵抗です。上げると揺れが収まりやすくなります。軸別指定が優先されます。";
case TW_RIDE_FORWARD:
 return english?L"Longitudinal grip under power and braking. Increase to reduce slip.":L"加速・制動方向のグリップです。滑りやすいときに増やします。";
case TW_RIDE_SIDE:
 return english?L"Resistance to lateral sliding. Higher values also resist turning.":L"横滑りへの抵抗です。強くすると旋回時の抵抗も大きくなります。";
case TW_RIDE_RESET:
 return english?L"Reset global spring, damping and both drive grip values to 100%. Per-axle overrides remain.":L"共通のばね・減衰と、駆動の前後・横グリップをすべて100%に戻します。軸別指定は残します。";
case TW_HEIGHT_MODE:
 return english?L"Choose whether the drawn position represents static ride height or full extension. Static height enables droop and bump settings.":L"配置した高さを静止時の位置とするか、伸び切った位置とするかを選びます。静止時を選ぶと伸びと縮みを指定できます。";
case TW_STOCK_DRIVE:
 return english?L"Switch the drive model. Turning this off also disables Vanilla-style track grip.":L"駆動方式を切り替えます。オフにすると「純正の履帯に近いグリップ」も解除されます。";
case TW_TRACK_VOLUME:
 return english?L"Running sound on hubs with an audio clip. Set to zero to mute.":L"この履帯の走行音の大きさです。0で消音します。音源を持つ駆動輪で使用できます。";
case TW_ROLL_LOSS:
 return english?L"Rotational loss. Increasing this reduces the proportion of rotation retained.":L"回転の減り方を調整します。値が大きいほど回転保持率が下がります。";
case TW_DRIVE_LOAD_SCALE:
 return english?L"Multiplier for shaft load. Zero gives minimum load. Use direct input or the step buttons for fine changes.":L"駆動軸にかかる負荷の倍率です。0で負荷を最小にします。微調整には数値入力か±ボタンを使います。";
case TW_DRIVE_RESET:
 return english?L"Restore 2.50% resistance and 1.0000 load multiplier. Grip stays unchanged.":L"回転抵抗を2.50%、負荷倍率を1.0000に戻します。グリップには影響しません。";
case TW_DRIVE_D:
 return english?L"Drive wheel diameter. The shaft speed conversion is preserved.":L"駆動輪の直径です。変えても駆動軸の速度換算は維持します。";
case TW_DRIVE_W:
 return english?L"Drive wheel width. When linked, editing this also updates its ratio to track width.":L"駆動輪の全幅です。幅連動中に直接変えると、履帯幅に対する倍率も更新します。";
case TW_DRIVE_X: case TW_IDLER_X: case TW_RETURN_X:
 return english?L"Shift this wheel sideways. Check clearance at the edges of the track.":L"選択した輪の中心を左右にずらします。履帯の端からのはみ出しに注意してください。";
case TW_DRIVE_SYNC:
 return english?L"Preserve the current ratio between drive and track widths. The drive wheel follows changes to track width.":L"現在の駆動輪幅と履帯幅の比率を保ちます。履帯幅を変えると駆動輪幅も変わります。";
case TW_DRIVE_RATIO:
 return english?L"Track width times this ratio gives drive wheel width. Use 1 for equal widths.":L"履帯幅にこの値を掛けて駆動輪幅を決めます。1で履帯と同じ幅です。";
case TW_IDLER_D:
 return english?L"Main idler diameter. All wheels on this axle share it.":L"主誘導輪の直径です。同軸の輪は同じ直径で回転します。";
case TW_IDLER_W: case TW_RETURN_W:
 return english?L"Width of one wheel. Total width includes all wheels and the gaps between them.":L"同じ軸に並ぶ輪1枚あたりの幅です。全幅は枚数分の幅と輪の間のすき間の合計です。";
case TW_IDLER_COUNT: case TW_DISC_COUNT: case TW_ROW_DISCS: case TW_ODD_DISCS: case TW_EVEN_DISCS: case TW_UPPER_DISCS: case TW_RETURN_DISCS:
 return english?L"Number of wheels side by side on one axle, from 1 to 4. The number of axles stays the same.":L"同じ軸に左右に並べる輪の枚数です。1〜4枚を指定できます。軸の本数は変わりません。";
case TW_IDLER_GAP: case TW_DISC_GAP: case TW_ROW_GAP: case TW_ODD_GAP: case TW_EVEN_GAP: case TW_UPPER_GAP: case TW_RETURN_GAP:
 return english?L"Gap between wheels on one axle. It affects width with two or more wheels and leaves longitudinal spacing unchanged.":L"同軸の隣り合う輪のすき間です。2枚以上で幅に反映されます。前後の軸間は変わりません。";
case TW_EXTEND_FRONT: case TW_EXTEND_REAR:
 return english?L"Choose the direction from drive to main idler. Choosing the opposite direction reverses the layout.":L"駆動輪から主誘導輪に向かう方向を選びます。反対側を選ぶと前後の配置が反転します。";
case TW_TRACK_PITCH:
 return english?L"Spacing between links. Shorter pitch adds links and can raise rendering and simulation cost.":L"隣り合う履板のピッチです。小さくすると枚数が増え、描画や走行の負荷も増えます。";
case TW_ROAD_FOLLOW: case TW_UPPER_FOLLOW:
 return english?L"Reposition this row when moving the main idler along Z in the legacy path.":L"従来経路で主誘導輪を前後に移動したとき、対象の列も合わせて再配置します。";
case TW_AXLE_SPRING:
 return english?L"Override spring stiffness for this axle. Height hold suspends the override and restores it when turned off.":L"選んだ軸だけのばねです。共通値より優先します。車高維持中は休止し、維持を解除すると復帰します。";
case TW_AXLE_DAMP:
 return english?L"Override damping on this axle, including during height hold. Zero removes damping.":L"選んだ軸の減衰です。車高維持中も個別に調整できます。0で減衰をなくします。";
case TW_AXLE_CLEAR:
 return english?L"Clear this axle's spring and damping overrides. During height hold only damping is reset and the suspended spring is kept.":L"選んだ軸のばねと減衰を共通値に戻します。車高維持中は減衰だけを戻し、休止中のばねは残します。";
case TW_AXLE_LOCK:
 return english?L"Fix this axle's X, Y and Z. Bulk moves skip it. You can still edit diameter and suspension.":L"この軸の前後・上下・左右位置を固定します。一括移動の対象から外れます。直径やばねなどは引き続き編集できます。";
case TW_AXLE_REMOVE:
 return english?L"Remove the selected axle. Keep at least two. Unlock the axle before deleting it.":L"選んだ軸を削除します。最低2軸を残してください。固定中の軸は削除できません。";
case TW_AXLE_COPY:
 return english?L"Copy into the nearest available gap. The new axle starts unlocked with no path order.":L"近くの空きに選択軸を複製します。複製先の位置ロックと通過順は解除されます。";
case TW_ALIGN_BASE:
 return english?L"Level road wheel bottoms to the selected wheel. Locked positions, guide and support axles are skipped.":L"選んだ輪の下端を基準に転輪の接地面を揃えます。ロック軸と固定の誘導軸・支持軸は対象外です。";
case TW_ROW_X: case TW_ODD_X: case TW_EVEN_X:
 return english?L"Set a common lateral position for the unlocked target axles. Turns off automatic staggering.":L"対象の軸の左右位置を揃えます。ロック軸は動きません。千鳥配置の自動調整を解除します。";
case TW_UPPER_X:
 return english?L"Set the same lateral position for the entire return row.":L"支持輪列の左右位置を同じ値に揃えます。";
case TW_RETURN_INDEX:
 return english?L"Select one return roller. You can also click the roller in the side view.":L"個別に操作する支持輪の番号です。側面図の支持輪をクリックしても選択できます。";
case TW_RETURN_Z: case TW_RETURN_Y:
 return english?L"Move the selected return roller. For the whole row, use the return layout page.":L"選択した支持輪だけを移動します。全体をずらす場合は支持輪の配置で列の位置を指定します。";
case TW_RETURN_D:
 return english?L"Change only the selected return roller diameter.":L"選んだ支持輪の直径だけを変えます。他の軸の直径は保ちます。";
case TW_ROUTE_AUTO:
 return english?L"Wrap around the outside of the placed wheels. Turns off automatic axle fitting.":L"配置した車輪の外周を自動で通します。列の軸数自動調整は解除されます。";
case TW_ROUTE_MANUAL:
 return english?L"Follow numbered wheels in order. Give the drive and at least one other axle distinct nonzero numbers.":L"通過順に指定した輪を番号順につなぎます。駆動輪とほかの軸に0以外の異なる番号が必要です。";
case TW_ROUTE_LEGACY:
 return english?L"Arrange road wheels between the end wheels. Convert extra guide and support axles back to road wheels first.":L"両端の車輪の間に転輪列を並べる方式です。列に追加の誘導軸や支持軸がある場合は転輪に戻してください。";
case TW_TRIANGLE:
 return english?L"Reposition the row below the drive, add a guide axle, disable the return row and switch to automatic routing.":L"駆動輪を頂点にして転輪列を再配置し、誘導軸を追加します。独立した支持輪列をオフにし、自動外周に切り替えます。";
case TW_DRIVE_REL_Z: case TW_DRIVE_REL_Y:
 return english?L"The drive mount stays fixed. Other wheels move in the opposite direction. Z references the end wheels' midpoint and Y uses the first road wheel.":L"駆動輪の取付点を固定して、他の輪を逆向きに動かします。Zは列の両端の転輪の中点、Yは先頭の転輪が基準です。";
case TW_ADD_GUIDE:
 return english?L"Add a rigid guide axle. Legacy routing changes to automatic and automatic axle fitting turns off.":L"固定の誘導軸を追加します。従来経路は自動外周に変わり、軸数の自動調整は解除されます。";
case TW_AS_ROAD: case TW_AS_GUIDE: case TW_AS_TOP:
 return english?L"Road wheels have suspension. Guide axles contact the ground. Support axles do not. Changing roles leaves legacy routing and disables automatic fitting.":L"転輪は懸架付き、誘導軸は接地する固定軸、支持軸は非接地です。役割変更で従来経路は自動外周になり、軸数自動調整は解除されます。";
case TW_AXIS_ANGLE:
 return english?L"Compression direction in linear mode. Zero is straight up. Positive angles lean forward.":L"直動式で懸架が縮む向きです。0°は真上、正の角度で前方に傾けます。";
case TW_LINK_GROUP:
 return english?L"Matching numbers share load. Zero is independent, except bogies pair adjacent matching axles including zero.":L"同じ番号の接地軸で荷重を分担します。0は独立です。ボギーでは0を含め同番号の隣接2軸を組にします。";
case TW_PATH_NUMBER: case TW_DRIVE_NUMBER: case TW_IDLER_NUMBER: case TW_UPPER_NUMBER:
 return english?L"Manual path order. Zero excludes a wheel. Use unique positive numbers on the drive and at least one other axle.":L"手動経路で輪を通る順番です。0は経路外。番号の重複を避け、駆動輪を含む2軸以上を指定します。";
case TW_PICK_DISC:
 return english?L"Select one wheel on this axle. It appears orange in the cross section.":L"同じ軸のどの輪を個別調整するか選びます。断面図の橙色が選択中の輪です。";
case TW_DISC_DIA: case TW_DISC_WIDTH:
 return english?L"Size override for just this wheel. It takes priority over axle and group settings.":L"選んだ輪1枚だけの寸法です。軸の標準値や一括変更よりも優先されます。";
case TW_DISC_RESET:
 return english?L"Clear this wheel's diameter and width overrides to use the axle defaults.":L"選んだ輪の直径と幅の個別指定を解除して、軸の標準寸法に戻します。";
case TW_PLATE_DEPTH:
 return english?L"Thickness of each link. Track width and link pitch are separate settings.":L"履板の厚さです。履帯幅や履板同士の間隔は別の項目で調整します。";
case TW_TIGHTNESS:
 return english?L"Reduce the upper run's sag. At 100% all base sag is taken up.":L"上側のたるみを減らします。100%で基準のたるみを使い切ります。";
case TW_MOTION_SAG:
 return english?L"How much sag changes while moving. Length control takes over when enabled.":L"走行に伴うたるみの変化量です。履帯長の維持がオンのときは自動計算されます。";
case TW_PLATE_STYLE:
 return english?L"Cycle link appearance. Split links use two parts per link.":L"履板の外観を順に切り替えます。2分割は1枚につき部品を2個使います。";
case TW_RIM_STYLE:
 return english?L"Cycle the road wheel hub between standard, outer and inner styles.":L"転輪のハブ形状を標準・外側・内側の順で切り替えます。";
case TW_RESET_ORDER:
 return english?L"Clear all path numbers and switch to automatic routing. Undo restores the draft.":L"全輪の通過順を消し、自動外周に戻します。仮編集中は1手戻すで復元できます。";
case TW_MOTION_LINEAR: case TW_MOTION_ARC: case TW_MOTION_BOGIE:
 return english?L"Linear travels in a straight line. Arc rotates around a pivot. Bogies pair adjacent axles with matching group numbers.":L"直動は直線、円弧は支点まわりに動きます。ボギーは隣接する同じ連動番号の2軸を組にします。";
case TW_SHOW_ARMS:
 return english?L"Experimental arm and axle visuals can distort when the body rotates. Suspension still works when hidden.":L"実験中のアームと車軸を表示します。車体回転時に歪む場合があります。非表示でも懸架は動作します。";
case TW_ARM_LENGTH:
 return english?L"Nominal arm length. The effective radius for arc motion is adjusted to the available travel.":L"アームの基準長です。円弧動作の実効半径は可動域に合わせて調整されます。";
case TW_REVERSE_ARM:
 return english?L"Move the arm pivot to the opposite side. Unused for bogies.":L"アームの支点を反対側に移します。ボギーでは使用しません。";
case TW_BOGIE_LIMIT:
 return english?L"Maximum bogie angle for pairs of adjacent axles with the same group number.":L"ボギーの傾きの上限です。同じ連動番号の隣り合う2軸に作用します。";
case TW_HOLD_LENGTH:
 return english?L"Maintain track length while moving. Once sag runs out the idler retracts. This adds simulation cost.":L"たるみを調整して走行中の履帯長を保ちます。たるみを使い切ると主誘導輪を引き込みます。計算負荷が増えます。";
case TW_ACTUATOR:
 return english?L"Limit for active correction. Input signals always use metres. Channels 1, 2 and 3 control height, pitch and roll.":L"姿勢入力による補正量の上限です。信号の単位は常にmで、数値1は車高、2はピッチ、3はロールです。";
case TW_TAKE_UP:
 return english?L"Maximum idler retraction during length control. Boolean diagnostic 13 reports insufficient retraction.":L"履帯長の維持中、主誘導輪が内側へ動ける距離です。診断のオンオフ13で引き込み不足を確認できます。";
case TW_TAKE_RATE:
 return english?L"Tension spring rate during length control. Numeric diagnostic 32 reports estimated tension in newtons.":L"履帯長の維持中に働く張りばねの強さです。診断の数値32で推定張力をN単位で確認できます。";
case TW_SPRING_RESET:
 return english?L"Reset global spring and damping to 100%. Grip and axle overrides stay unchanged.":L"共通のばねと減衰を100%に戻します。グリップと軸別の設定はそのままです。";
case TW_GRIP_RESET:
 return english?L"Reset both grip directions to 100%. Spring and damping stay unchanged.":L"前後と横のグリップを両方100%に戻します。ばねや減衰は変更しません。";
case TW_ROW_CENTER_Z: case TW_ROW_CENTER_Y:
 return english?L"Set the midpoint of the minimum and maximum movable road wheel coordinates. Repeating the same target leaves the row in place.":L"移動できる転輪の中心を指定します。中心は最小値と最大値の中点です。同じ座標を再入力しても位置は変わりません。";
case TW_ROW_SHIFT_Z: case TW_ROW_SHIFT_Y:
 return english?L"Add to the current position. Positive Z moves forward and positive Y moves up. The input resets to zero. Offsets, spacing and locked axles are preserved.":L"今の位置に指定量を足します。＋Zは前、＋Yは上です。確定後は入力が0に戻ります。段差と軸間、固定軸はそのままです。";
case TW_SPRING_HEIGHT:
 return english?L"Choose spring or estimated load for automatic droop. Manual axle values take priority.":L"伸びの自動計算をばね基準と荷重基準で切り替えます。個別に手入力した軸は手動指定が優先されます。";
case TW_DROOP: case TW_BUMP:
 return english?L"Droop goes down from rest and bump goes up. Editing one keeps the other and changes total travel. Maximum total 1500 mm, minimum bump 20 mm.":L"静止位置から下が伸び、上が縮みです。片方を変えるともう片方を保って総ストロークが変わります。合計1500 mm以内、縮み20 mm以上です。";
case TW_TRAVEL_AUTO:
 return english?L"Clear manual droop on this axle. During height hold it returns to the captured droop. Total travel stays at its current value.":L"この軸の手動の伸びを解除します。車高維持中は維持開始時の伸びに戻します。総ストロークは現在の値を使います。";
case TW_TRACK_SHARE:
 return english?L"Estimated share carried by the tracks. Enter 75% if the front wheels carry 25%. Tyre forces are not measured.":L"左右の履帯が支えると見込む割合です。前輪で25%支えるなら75%に設定します。タイヤの荷重は自動計測されません。";
case TW_LOAD_CENTER:
 return english?L"Shift the estimated centre of supported load. Positive is forward. The vehicle's own centre of mass stays in place.":L"履帯が支える荷重中心を前後に補正します。＋は前です。車両自体の重心は動きません。";
case TW_ANTI_PITCH:
 return english?L"Raise the drive force toward the centre of mass to reduce nose lift under power. Increase gradually from zero.":L"駆動力の作用点を重心の高さに近づけ、加速時の前浮きを抑えます。0から少しずつ増やして試してください。";
case TW_HOLD_HEIGHT:
 return english?L"Compensate each axle's support force at the current travel split. Global spring and individual damping remain adjustable. Reapply after mass or centre of mass changes.":L"今の伸びと縮みを基に軸ごとの支持力を補正します。全体のばねと個別減衰を調整できます。重量や重心の変更後は再適用してください。";
case TW_SMALL_GRIP:
 return english?L"Start with both grips at 100% to approximate small vanilla tracks. Acceleration and braking leave less grip for turning. Enabling this also enables stock drive. Disabling it keeps stock drive on.":L"前後・横とも100%が純正の小型履帯に近い設定です。前後と横でグリップを分け合うので、旋回中に強く加速・制動すると横滑りしやすくなります。オンにすると純正寄せの駆動も有効になり、オフに戻しても駆動方式は残ります。";
