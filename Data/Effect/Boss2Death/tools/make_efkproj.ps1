# 2ステージ目のボスの死亡エフェクトの編集用ファイル(.efkproj)を作る。数値はここで変える。
# 実行: powershell -NoProfile -ExecutionPolicy Bypass -File make_efkproj.ps1 [-Out ..\Boss2Death_gen.efkproj]
#   Tools/EffekseerEq の convert で Boss2Death.efkefc に保存し、拡大率50で Boss2Death.efk に書き出す(書き出したら _gen.efkproj は消す)。
#   ※このファイルはBOM付きUTF-8で保存する
#
# 約束: 原点 = ボスの原点(胴体の中心)。エディタの1 = ゲームの50。エディタの +Z がゲームの -Z(カメラの側)。
#   ボスの大きさ(ゲーム単位、1.5倍込み): 幅 約4440(x ±2220)・高さ y -560〜+1080・奥行き z -1195〜+1265。真ん中の高さは +250 = エディタ 5。
#   死亡時のカメラはボスから上に250・手前に3000(エディタで (0, 5, 60))、縦の画角90°。
#   撃破の閃光・体の小爆発はボスより手前に描く(ZTest/ZWriteを切る)。
#   ジッパー・口・闇・光の筋・最後の閃光はボスの後ろ($BZ、ゲームで奥へ2000)に置き、ZTestを入れてボスの後ろに見せる。
#     ボスはプレイヤーの方へ上下左右に傾くので、背中や腕が奥へ1600くらいまで来る。1000だとジッパーの面を突き抜けて重なって見えた。
#     遠くに置いた分小さく見えるので、ジッパーまわりの大きさを $K 倍している(カメラから5000先で、ボスより一回り大きく見える)。
#     手前にある顔ほど画面の下に大きく映るので、口の真ん中を下げ($MY)、縦も大きくして($MH)、開いた口がボス全体を囲むようにしている
#     (口からボスがはみ出すと、ボスがジッパーに埋まって見える)。
#   ボスはコード(GunshipBoss.cpp)で口の真ん中(ボスから下500・奥2000)へ縮みながら吸い込まれる。
#
# 流れ(フレーム。ゲームは330Fでクリア画面へ切り替わり始める):
#   0      撃破の閃光と火花。死亡アニメーション(150F)
#   6〜170 もがく体のあちこちで紫の小爆発(90F・165Fは大きい。死亡アニメーションのはねと合わせる)
#   140    ボスの後ろに閉じたジッパーが左から伸びて現れる(28F)。164F で左の端に引き手が出る
#   176    引き手が右へ走り、通った後ろがレンズ形に開く(50F)。まわりから光の筋が吸い込まれる
#   210〜255 ボスが縮みながら口へ吸い込まれる(コードの death_shrink_start_frame/death_shrink_frame)
#   226    開ききって止まる(36F)
#   262    引き手が左へ戻り、口が閉じていく(40F)
#   302    閉じたジッパーだけが残る → 312F で継ぎ目が光り、真ん中へ縮んで消える。閃光・輪・火花
# 引き手と口と閉じたジッパーは同じイージング(InOutCubic)で動かして、ずれないようにしている。
param([string]$Out = (Join-Path (Split-Path $PSScriptRoot -Parent) 'Boss2Death_gen.efkproj'))

$K = 1.4        # ボスの後ろに置くもの(ジッパー・口・闇・光の筋・最後の閃光)の大きさの倍率
$CY = 5          # 手前に描くもの(撃破の閃光)の真ん中の高さ(エディタ)
$MY = -10        # ボスの後ろに置くもの(ジッパー・口など)の真ん中の高さ(エディタ。-10 = ゲームでボスの下500)
$ZW = 140 * $K   # ジッパーの長さ(エディタ。ゲーム9800)
$ZH = 9.6 * $K   # 閉じたジッパーの高さ(エディタ。テクスチャ 6000x410 をジッパーの長さに合わせた高さ)
$MH = 82 * $K    # 開ききった口の高さ(エディタ)
$SL = 18 * $K    # 引き手の大きさ(エディタ)
$SO = 7.9 * $K   # 引き手の中心から広い口(歯が入る所)までの距離(エディタ。テクスチャの前の縁は中心から大きさの0.44)
$Ease = 22       # 引き手・口・閉じたジッパーのイージング(EaseInOutCubic)
$BZ = -40        # ジッパーを置く奥行き(エディタ。-40 = ゲームでボスの奥へ2000)

$tGrow = 140; $tSlider = 164
$tOpen = 176; $nOpen = 50; $tHold = $tOpen + $nOpen; $nHold = 36; $tClose = $tHold + $nHold; $nClose = 40
$tShut = $tClose + $nClose; $tEnd = 312

function Num([double]$v) { "<Center>$v</Center><Max>$v</Max><Min>$v</Min>" }
function Rng([double]$a, [double]$b) { "<Center>$(($a + $b) / 2)</Center><Max>$b</Max><Min>$a</Min>" }
function V3([double[]]$v) { "<X>$(Num $v[0])</X><Y>$(Num $v[1])</Y><Z>$(Num $v[2])</Z>" }

# 位置・大きさ: 固定なら @(x,y,z)、イージングなら @{ S = @(...); E = @(...); T = 種類 }
function Loc($v) {
    if ($v -is [hashtable]) { return "<LocationValues><Type>2</Type><Easing><Start>$(V3 $v.S)</Start><End>$(V3 $v.E)</End><Type>$($v.T)</Type></Easing></LocationValues>" }
    "<LocationValues><Type>1</Type><PVA><Location>$(V3 $v)</Location></PVA></LocationValues>"
}
function Scl($v) {
    if ($v -is [hashtable]) { return "<ScalingValues><Type>2</Type><Easing><Start>$(V3 $v.S)</Start><End>$(V3 $v.E)</End><Type>$($v.T)</Type></Easing></ScalingValues>" }
    "<ScalingValues><Type>1</Type><PVA><Scale>$(V3 $v)</Scale></PVA></ScalingValues>"
}
function Col([int[]]$c) { "<R>$(Num $c[0])</R><G>$(Num $c[1])</G><B>$(Num $c[2])</B><A>$(Num $c[3])</A>" }
# 色: 固定なら @(r,g,b,a)、だんだん変えるなら @{ S = @(r,g,b,a); E = @(r,g,b,a) }
function Color($c) {
    if ($c -is [hashtable]) { return "<ColorAll><Type>2</Type><Easing><Start>$(Col $c.S)</Start><End>$(Col $c.E)</End></Easing></ColorAll>" }
    "<ColorAll><Fixed><R>$($c[0])</R><G>$($c[1])</G><B>$($c[2])</B><A>$($c[3])</A></Fixed></ColorAll>"
}
# behind = $true ならZTestを入れる(ボスの後ろに置くもの。ボスに隠れる)
function Render([string]$tex, [string]$blend, [string]$extra = '', [bool]$behind = $false) {
    $b = @{ Blend = 1; Add = 2 }[$blend]
    $zTest = if ($behind) { 'True' } else { 'False' }
    "<RendererCommonValues><ColorTexture>Texture/$tex</ColorTexture><AlphaBlend>$b</AlphaBlend><ZWrite>False</ZWrite><ZTest>$zTest</ZTest>$extra</RendererCommonValues>"
}

# start フレームに1個だけ出て life フレームで消える板
function Once([string]$name, [int]$start, [int]$life, $loc, $scl, [string]$tex, [string]$blend, $color,
              [double]$rotZ = 0, [int]$billboard = 0, [string]$children = '', [string]$renderExtra = '', [bool]$behind = $false) {
    $rot = if ($rotZ -ne 0) { "<RotationValues><Type>1</Type><PVA><Rotation><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Num $rotZ)</Z></Rotation></PVA></RotationValues>" } else { '' }
    @"
<Node>
<CommonValues><MaxGeneration><Value>1</Value></MaxGeneration><Life>$(Num $life)</Life><Generation><GenerationTime>$(Num 1)</GenerationTime><GenerationTimeOffset>$(Num $start)</GenerationTimeOffset></Generation></CommonValues>
$(Loc $loc)
$rot
$(Scl $scl)
$(Render $tex $blend $renderExtra $behind)
<DrawingValues>$(Color $color)<Sprite><Billboard>$billboard</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children>$children</Children>
</Node>
"@
}

# 火花(SH_Spark)を count 個。every = 0 なら一度に、>0 ならその間隔で出し続ける
function Sparks([string]$name, [int]$start, [int]$count, [double]$every, [double[]]$life, [double]$speed, [double[]]$size,
                [int[]]$cMin, [int[]]$cMax, [double]$spread = 0, [int]$bind = 2, [bool]$behind = $false) {
    $gt = if ($every -gt 0) { $every } else { 0.0001 }
    @"
<Node>
<CommonValues><MaxGeneration><Value>$count</Value></MaxGeneration><LocationEffectType>$bind</LocationEffectType><RotationEffectType>0</RotationEffectType><ScaleEffectType>0</ScaleEffectType><Life>$(Rng $life[0] $life[1])</Life><Generation><GenerationTime>$(Num $gt)</GenerationTime><GenerationTimeOffset>$(Num $start)</GenerationTimeOffset></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rng (-$spread) $spread)</X><Y>$(Rng (-$spread) $spread)</Y><Z>$(Num 0)</Z></Location><Velocity><X>$(Rng (-$speed) $speed)</X><Y>$(Rng (-$speed) $speed)</Y><Z>$(Rng (-$speed / 2) ($speed / 2))</Z></Velocity><Acceleration><X>$(Num 0)</X><Y>$(Num -0.04)</Y><Z>$(Num 0)</Z></Acceleration></PVA></LocationValues>
<RotationValues><Type>1</Type><PVA><Rotation><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Rng -180 180)</Z></Rotation><Velocity><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Rng -10 10)</Z></Velocity></PVA></RotationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rng $size[0] $size[1])</X><Y>$(Rng $size[0] $size[1])</Y><Z>$(Num 1)</Z></Scale></PVA></ScalingValues>
$(Render 'SH_Spark.png' 'Add' '<FadeOutType>1</FadeOutType><FadeOut><Frame>6</Frame></FadeOut>' $behind)
<DrawingValues><ColorAll><Type>1</Type><Random><R><Max>$($cMax[0])</Max><Min>$($cMin[0])</Min></R><G><Max>$($cMax[1])</Max><Min>$($cMin[1])</Min></G><B><Max>$($cMax[2])</Max><Min>$($cMin[2])</Min></B><A><Max>$($cMax[3])</Max><Min>$($cMin[3])</Min></A></Random></ColorAll><Sprite><Billboard>3</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children></Children>
</Node>
"@
}
$sparkMin = @(190, 120, 255, 200); $sparkMax = @(255, 230, 255, 255)

# ---- 撃破の閃光 ----
$impact = (Once 'ImpactFlash' 0 18 @(0, $CY, 0) @{ S = @(40, 40, 1); E = @(150, 150, 1); T = 21 } 'DZ_Glow.png' 'Add' @{ S = @(255, 240, 255, 255); E = @(170, 90, 255, 0) }) +
          (Sparks 'ImpactSparks' 0 46 0 @(22, 36) 1.4 @(1.2, 2.6) $sparkMin $sparkMax 6)

# ---- もがく体の小爆発(位置は体の範囲で乱数)。子に火花 ----
function Pops([string]$name, [int]$start, [int]$count, [double]$every, [double[]]$size, [int]$sparkCount) {
    $child = Sparks "${name}Sparks" 0 $sparkCount 0 @(12, 22) 0.7 @(0.8, 1.8) $sparkMin $sparkMax 0 1
    @"
<Node>
<CommonValues><MaxGeneration><Value>$count</Value></MaxGeneration><Life>$(Num 20)</Life><Generation><GenerationTime>$(Num $every)</GenerationTime><GenerationTimeOffset>$(Num $start)</GenerationTimeOffset></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rng -40 40)</X><Y>$(Rng -6 18)</Y><Z>$(Rng -8 8)</Z></Location></PVA></LocationValues>
<ScalingValues><Type>2</Type><Easing><Start><X>$(Rng ($size[0] * 0.4) ($size[1] * 0.4))</X><Y>$(Rng ($size[0] * 0.4) ($size[1] * 0.4))</Y><Z>$(Num 1)</Z></Start><End><X>$(Rng $size[0] $size[1])</X><Y>$(Rng $size[0] $size[1])</Y><Z>$(Num 1)</Z></End><Type>21</Type></Easing></ScalingValues>
$(Render 'DZ_Glow.png' 'Add')
<DrawingValues>$(Color @{ S = @(255, 225, 255, 255); E = @(150, 70, 255, 0) })<Sprite><Billboard>0</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children>$child</Children>
</Node>
"@
}
$pops = (Pops 'Pops' 6 16 10 @(36, 58) 8) + (Pops 'BigPops' 90 2 75 @(85, 105) 24)

# ---- 暗くする(ジッパーが出る時から、ボスの後ろを紫がかった闇に沈める。ボスは闇の手前に残る) ----
$darkCol = @(22, 6, 40)
$darkScl = @((190 * $K), (110 * $K), 1)
$tDarkHold = $tGrow + 60
$dark = (Once 'DarkIn' $tGrow 60 @(0, $MY, $BZ) $darkScl 'DZ_Glow.png' 'Blend' @{ S = ($darkCol + 0); E = ($darkCol + 150) } -behind $true) +
        (Once 'DarkHold' $tDarkHold ($tEnd - $tDarkHold) @(0, $MY, $BZ) $darkScl 'DZ_Glow.png' 'Blend' ($darkCol + 150) -behind $true) +
        (Once 'DarkOut' $tEnd 26 @(0, $MY, $BZ) $darkScl 'DZ_Glow.png' 'Blend' @{ S = ($darkCol + 150); E = ($darkCol + 0) } -behind $true)

# ---- 閉じたジッパー ----
$white = @(255, 255, 255, 255)
$closed = (Once 'ClosedGrow' $tGrow 28 @{ S = @((-$ZW / 2), $MY, $BZ); E = @(0, $MY, $BZ); T = 21 } @{ S = @(0, $ZH, 1); E = @($ZW, $ZH, 1); T = 21 } 'DZ_Closed.png' 'Blend' $white -behind $true) +
          (Once 'ClosedHold' ($tGrow + 28) ($tEnd - $tGrow - 28) @(0, $MY, $BZ) @($ZW, $ZH, 1) 'DZ_Closed.png' 'Blend' $white -behind $true) +
          (Once 'ClosedShrink' $tEnd 14 @(0, $MY, $BZ) @{ S = @($ZW, $ZH, 1); E = @(0, 0, 1); T = 20 } 'DZ_Closed.png' 'Blend' @{ S = $white; E = @(255, 255, 255, 120) } -behind $true)
# 閉じきった継ぎ目が光る
$seamFlash = Once 'SeamFlash' ($tShut + 2) 20 @(0, $MY, $BZ) @{ S = @(($ZW * 1.05), 3, 1); E = @(($ZW * 0.2), 0.5, 1); T = 20 } 'DZ_Glow.png' 'Add' @{ S = @(255, 235, 255, 255); E = @(190, 120, 255, 60) } -behind $true

# ---- 開いた口(左の端に寄せたまま、長さと高さが引き手に合わせて変わる) ----
$L = -$ZW / 2
function MouthNodes([string]$tex, [string]$blend, $col) {
    (Once "${tex}Open" $tOpen $nOpen @{ S = @($L, $MY, $BZ); E = @(0, $MY, $BZ); T = $Ease } @{ S = @(0, 0, 1); E = @($ZW, $MH, 1); T = $Ease } "$tex.png" $blend $col -behind $true) +
    (Once "${tex}Hold" $tHold $nHold @(0, $MY, $BZ) @($ZW, $MH, 1) "$tex.png" $blend $col -behind $true) +
    (Once "${tex}Close" $tClose $nClose @{ S = @(0, $MY, $BZ); E = @($L, $MY, $BZ); T = $Ease } @{ S = @($ZW, $MH, 1); E = @(0, 0, 1); T = $Ease } "$tex.png" $blend $col -behind $true)
}
$mouth = (MouthNodes 'DZ_Mouth' 'Blend' $white) + (MouthNodes 'DZ_MouthGlow' 'Add' @(185, 110, 255, 210))

# ---- 吸い込まれる光の筋(口のまわりから真ん中へ) ----
# 向きをばらばらに回した描かない親(スポーク)を並べ、子の筋はスポークの +X の先から -X(真ん中)へ進む。
# 子は親の回転を受け継ぐので、筋はいつも真ん中を向く。スポークもゆっくり回して、同じ線ばかりにならないようにする
$suck = @"
<Node>
<CommonValues><MaxGeneration><Infinite>True</Infinite></MaxGeneration><Life>$(Rng 14 20)</Life><Generation><GenerationTime>$(Rng 5 11)</GenerationTime><GenerationTimeOffset>$(Rng 0 10)</GenerationTimeOffset></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rng (50 * $K) (85 * $K))</X><Y>$(Rng (-3 * $K) (3 * $K))</Y><Z>$(Num 0)</Z></Location><Velocity><X>$(Rng (-4.4 * $K) (-3.0 * $K))</X><Y>$(Num 0)</Y><Z>$(Num 0)</Z></Velocity></PVA></LocationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rng (10 * $K) (18 * $K))</X><Y>$(Rng (1.2 * $K) (2.0 * $K))</Y><Z>$(Num 1)</Z></Scale></PVA></ScalingValues>
$(Render 'DZ_Streak.png' 'Add' '<FadeInType>1</FadeInType><FadeIn><Frame>4</Frame></FadeIn><FadeOutType>1</FadeOutType><FadeOut><Frame>5</Frame></FadeOut>' $true)
<DrawingValues><ColorAll><Type>1</Type><Random><R><Max>255</Max><Min>170</Min></R><G><Max>200</Max><Min>100</Min></G><B><Max>255</Max><Min>255</Min></B><A><Max>255</Max><Min>190</Min></A></Random></ColorAll><Sprite><Billboard>2</Billboard></Sprite></DrawingValues>
<Name>Suck</Name>
<Children></Children>
</Node>
"@
$spoke = @"
<Node>
<CommonValues><MaxGeneration><Value>28</Value></MaxGeneration><Life>$(Num 78)</Life><Generation><GenerationTime>$(Num 0.0001)</GenerationTime><GenerationTimeOffset>$(Num ($tOpen + 8))</GenerationTimeOffset></Generation></CommonValues>
<RotationValues><Type>1</Type><PVA><Rotation><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Rng -180 180)</Z></Rotation><Velocity><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Rng -0.6 0.6)</Z></Velocity></PVA></RotationValues>
<DrawingValues><Type>0</Type></DrawingValues>
<Name>SuckSpoke</Name>
<Children>$suck</Children>
</Node>
"@
$suckRoot = @"
<Node>
<CommonValues><MaxGeneration><Value>1</Value></MaxGeneration><Life>$(Num 400)</Life></CommonValues>
<LocationValues><Type>1</Type><PVA><Location>$(V3 @(0, $MY, $BZ))</Location></PVA></LocationValues>
<DrawingValues><Type>0</Type></DrawingValues>
<Name>SuckRoot</Name>
<Children>$spoke</Children>
</Node>
"@
# ---- 引き手(広い口が左を向くように180°回す。中心は歯が入る所より $SO 右) ----
$sx0 = $L + $SO; $sx1 = -$L + $SO
$trail = Sparks 'SliderSparks' 0 60 0.9 @(8, 14) 0.5 @(0.8, 1.6) $sparkMin $sparkMax 1.5 1 $true
$slider = (Once 'SliderIn' $tSlider 12 @($sx0, $MY, $BZ) @{ S = @(0, 0, 1); E = @($SL, $SL, 1); T = 51 } 'ZD_Slider.png' 'Blend' $white 180 -behind $true) +
          (Once 'SliderOpen' $tOpen $nOpen @{ S = @($sx0, $MY, $BZ); E = @($sx1, $MY, $BZ); T = $Ease } @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180 0 $trail -behind $true) +
          (Once 'SliderHold' $tHold $nHold @($sx1, $MY, $BZ) @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180 -behind $true) +
          (Once 'SliderClose' $tClose $nClose @{ S = @($sx1, $MY, $BZ); E = @($sx0, $MY, $BZ); T = $Ease } @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180 0 $trail -behind $true) +
          (Once 'SliderStop' $tShut ($tEnd - $tShut) @($sx0, $MY, $BZ) @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180 -behind $true) +
          (Once 'SliderShrink' $tEnd 14 @{ S = @($sx0, $MY, $BZ); E = @(0, $MY, $BZ); T = 20 } @{ S = @($SL, $SL, 1); E = @(0, 0, 1); T = 20 } 'ZD_Slider.png' 'Blend' $white 180 -behind $true)

# ---- 最後(閉じたジッパーが消える所) ----
$final = (Once 'FinalFlash' ($tEnd + 10) 24 @(0, $MY, 0) @{ S = @((8 * $K), (8 * $K), 1); E = @((120 * $K), (120 * $K), 1); T = 21 } 'DZ_Glow.png' 'Add' @{ S = @(255, 245, 255, 255); E = @(160, 80, 255, 0) } -behind $true) +
         (Once 'FinalRing' ($tEnd + 10) 26 @(0, $MY, 0) @{ S = @((6 * $K), (6 * $K), 1); E = @((95 * $K), (95 * $K), 1); T = 21 } 'SH_Ring.png' 'Add' @{ S = @(230, 190, 255, 230); E = @(150, 80, 255, 0) } -behind $true) +
         (Sparks 'FinalSparks' ($tEnd + 10) 70 0 @(26, 44) (1.8 * $K) @((1.2 * $K), (2.8 * $K)) $sparkMin $sparkMax 3 2 $true)
# 最後の閃光・輪・火花はジッパーと同じ奥行き($BZ)の親に入れる
$finalRoot = @"
<Node>
<CommonValues><MaxGeneration><Value>1</Value></MaxGeneration><Life>$(Num 400)</Life></CommonValues>
<LocationValues><Type>1</Type><PVA><Location>$(V3 @(0, 0, $BZ))</Location></PVA></LocationValues>
<DrawingValues><Type>0</Type></DrawingValues>
<Name>FinalRoot</Name>
<Children>$final</Children>
</Node>
"@

$children = $dark + $impact + $pops + $closed + $mouth + $seamFlash + $suckRoot + $slider + $finalRoot
$text = @"
<?xml version="1.0" encoding="utf-8"?>
<EffekseerProject>
<Root><Name>Root</Name><Children>
$children
</Children></Root>
<ToolVersion>1.80.7</ToolVersion><Version>3</Version>
<StartFrame>0</StartFrame><EndFrame>350</EndFrame><IsLoop>False</IsLoop>
</EffekseerProject>
"@
[IO.File]::WriteAllText($Out, $text, (New-Object Text.UTF8Encoding($false)))
Write-Host "wrote $Out"
