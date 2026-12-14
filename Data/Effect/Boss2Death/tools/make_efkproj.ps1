# 2ステージ目のボスの死亡エフェクトの編集用ファイル(.efkproj)を作る。数値はここで変える。
# 実行: powershell -NoProfile -ExecutionPolicy Bypass -File make_efkproj.ps1 [-Out ..\Boss2Death_gen.efkproj]
#   Tools/EffekseerEq の convert で Boss2Death.efkefc に保存し、拡大率50で Boss2Death.efk に書き出す(書き出したら _gen.efkproj は消す)。
#   ※このファイルはBOM付きUTF-8で保存する
#
# 約束: 原点 = ボスの原点(胴体の中心)。エディタの1 = ゲームの50。エディタの +Z がゲームの -Z(カメラの側)。
#   ボスの大きさ(ゲーム単位、1.5倍込み): 幅 約4440(x ±2220)・高さ y -560〜+1080。真ん中の高さは +250 = エディタ 5。
#   死亡時のカメラはボスから上に1500・手前に3000(エディタで (0, 30, 60))、縦の画角90°。
#   ボスより手前に描くため、全部のノードで ZTest/ZWrite を切る。
#
# 流れ(フレーム。ゲームは330Fでクリア画面へ切り替わり始める。ボスはコードで250Fから描かない):
#   0      撃破の閃光と火花
#   6〜170 もがく体のあちこちで紫の小爆発(90F・165Fは大きい。死亡アニメーションのはねと合わせる)
#   150    閉じたジッパーが左から伸びて現れる(28F)。178F で左の端に引き手が出る
#   190    引き手が右へ走り、通った後ろがレンズ形に開く(50F)。闇の口がボスを覆う。まわりから光の筋が吸い込まれる
#   240    開ききって止まる(18F)。この間にボスが消える
#   258    引き手が左へ戻り、口が閉じていく(40F)
#   298    閉じたジッパーだけが残る → 308F で継ぎ目が光り、真ん中へ縮んで消える。閃光・輪・火花
# 引き手と口と閉じたジッパーは同じイージング(InOutCubic)で動かして、ずれないようにしている。
param([string]$Out = (Join-Path (Split-Path $PSScriptRoot -Parent) 'Boss2Death_gen.efkproj'))

$CY = 5          # ジッパーの真ん中の高さ(エディタ)
$ZW = 140        # ジッパーの長さ(エディタ。ゲーム7000)
$ZH = 9.6        # 閉じたジッパーの高さ(エディタ。テクスチャ 6000x410 を長さ140に合わせた高さ)
$MH = 48         # 開ききった口の高さ(エディタ)
$SL = 18         # 引き手の大きさ(エディタ)
$SO = 7.9        # 引き手の中心から広い口(歯が入る所)までの距離(エディタ。テクスチャの前の縁は中心から大きさの0.44)
$Ease = 22       # 引き手・口・閉じたジッパーのイージング(EaseInOutCubic)

$tOpen = 190; $nOpen = 50; $tHold = $tOpen + $nOpen; $nHold = 18; $tClose = $tHold + $nHold; $nClose = 40
$tShut = $tClose + $nClose; $tEnd = 308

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
function Render([string]$tex, [string]$blend, [string]$extra = '') {
    $b = @{ Blend = 1; Add = 2 }[$blend]
    "<RendererCommonValues><ColorTexture>Texture/$tex</ColorTexture><AlphaBlend>$b</AlphaBlend><ZWrite>False</ZWrite><ZTest>False</ZTest>$extra</RendererCommonValues>"
}

# start フレームに1個だけ出て life フレームで消える板
function Once([string]$name, [int]$start, [int]$life, $loc, $scl, [string]$tex, [string]$blend, $color,
              [double]$rotZ = 0, [int]$billboard = 0, [string]$children = '', [string]$renderExtra = '') {
    $rot = if ($rotZ -ne 0) { "<RotationValues><Type>1</Type><PVA><Rotation><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Num $rotZ)</Z></Rotation></PVA></RotationValues>" } else { '' }
    @"
<Node>
<CommonValues><MaxGeneration><Value>1</Value></MaxGeneration><Life>$(Num $life)</Life><Generation><GenerationTime>$(Num 1)</GenerationTime><GenerationTimeOffset>$(Num $start)</GenerationTimeOffset></Generation></CommonValues>
$(Loc $loc)
$rot
$(Scl $scl)
$(Render $tex $blend $renderExtra)
<DrawingValues>$(Color $color)<Sprite><Billboard>$billboard</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children>$children</Children>
</Node>
"@
}

# 火花(SH_Spark)を count 個。every = 0 なら一度に、>0 ならその間隔で出し続ける
function Sparks([string]$name, [int]$start, [int]$count, [double]$every, [double[]]$life, [double]$speed, [double[]]$size,
                [int[]]$cMin, [int[]]$cMax, [double]$spread = 0, [int]$bind = 2) {
    $gt = if ($every -gt 0) { $every } else { 0.0001 }
    @"
<Node>
<CommonValues><MaxGeneration><Value>$count</Value></MaxGeneration><LocationEffectType>$bind</LocationEffectType><RotationEffectType>0</RotationEffectType><ScaleEffectType>0</ScaleEffectType><Life>$(Rng $life[0] $life[1])</Life><Generation><GenerationTime>$(Num $gt)</GenerationTime><GenerationTimeOffset>$(Num $start)</GenerationTimeOffset></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rng (-$spread) $spread)</X><Y>$(Rng (-$spread) $spread)</Y><Z>$(Num 0)</Z></Location><Velocity><X>$(Rng (-$speed) $speed)</X><Y>$(Rng (-$speed) $speed)</Y><Z>$(Rng (-$speed / 2) ($speed / 2))</Z></Velocity><Acceleration><X>$(Num 0)</X><Y>$(Num -0.04)</Y><Z>$(Num 0)</Z></Acceleration></PVA></LocationValues>
<RotationValues><Type>1</Type><PVA><Rotation><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Rng -180 180)</Z></Rotation><Velocity><X>$(Num 0)</X><Y>$(Num 0)</Y><Z>$(Rng -10 10)</Z></Velocity></PVA></RotationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rng $size[0] $size[1])</X><Y>$(Rng $size[0] $size[1])</Y><Z>$(Num 1)</Z></Scale></PVA></ScalingValues>
$(Render 'SH_Spark.png' 'Add' '<FadeOutType>1</FadeOutType><FadeOut><Frame>6</Frame></FadeOut>')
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

# ---- 暗くする(口が開く前から、ボスのまわりを紫がかった闇に沈める) ----
$darkCol = @(22, 6, 40)
$darkScl = @(190, 110, 1)
$dark = (Once 'DarkIn' 150 60 @(0, $CY, 0) $darkScl 'DZ_Glow.png' 'Blend' @{ S = ($darkCol + 0); E = ($darkCol + 150) }) +
        (Once 'DarkHold' 210 98 @(0, $CY, 0) $darkScl 'DZ_Glow.png' 'Blend' ($darkCol + 150)) +
        (Once 'DarkOut' 308 26 @(0, $CY, 0) $darkScl 'DZ_Glow.png' 'Blend' @{ S = ($darkCol + 150); E = ($darkCol + 0) })

# ---- 閉じたジッパー ----
$white = @(255, 255, 255, 255)
$closed = (Once 'ClosedGrow' 150 28 @{ S = @((-$ZW / 2), $CY, 0); E = @(0, $CY, 0); T = 21 } @{ S = @(0, $ZH, 1); E = @($ZW, $ZH, 1); T = 21 } 'DZ_Closed.png' 'Blend' $white) +
          (Once 'ClosedHold' 178 ($tEnd - 178) @(0, $CY, 0) @($ZW, $ZH, 1) 'DZ_Closed.png' 'Blend' $white) +
          (Once 'ClosedShrink' $tEnd 14 @(0, $CY, 0) @{ S = @($ZW, $ZH, 1); E = @(0, 0, 1); T = 20 } 'DZ_Closed.png' 'Blend' @{ S = $white; E = @(255, 255, 255, 120) })
# 閉じきった継ぎ目が光る
$seamFlash = Once 'SeamFlash' ($tShut + 2) 20 @(0, $CY, 0) @{ S = @(($ZW * 1.05), 3, 1); E = @(($ZW * 0.2), 0.5, 1); T = 20 } 'DZ_Glow.png' 'Add' @{ S = @(255, 235, 255, 255); E = @(190, 120, 255, 60) }

# ---- 開いた口(左の端に寄せたまま、長さと高さが引き手に合わせて変わる) ----
$L = -$ZW / 2
function MouthNodes([string]$tex, [string]$blend, $col) {
    (Once "${tex}Open" $tOpen $nOpen @{ S = @($L, $CY, 0); E = @(0, $CY, 0); T = $Ease } @{ S = @(0, 0, 1); E = @($ZW, $MH, 1); T = $Ease } "$tex.png" $blend $col) +
    (Once "${tex}Hold" $tHold $nHold @(0, $CY, 0) @($ZW, $MH, 1) "$tex.png" $blend $col) +
    (Once "${tex}Close" $tClose $nClose @{ S = @(0, $CY, 0); E = @($L, $CY, 0); T = $Ease } @{ S = @($ZW, $MH, 1); E = @(0, 0, 1); T = $Ease } "$tex.png" $blend $col)
}
$mouth = (MouthNodes 'DZ_Mouth' 'Blend' $white) + (MouthNodes 'DZ_MouthGlow' 'Add' @(185, 110, 255, 210))

# ---- 吸い込まれる光の筋(口のまわりから真ん中へ) ----
# 向きをばらばらに回した描かない親(スポーク)を並べ、子の筋はスポークの +X の先から -X(真ん中)へ進む。
# 子は親の回転を受け継ぐので、筋はいつも真ん中を向く。スポークもゆっくり回して、同じ線ばかりにならないようにする
$suck = @"
<Node>
<CommonValues><MaxGeneration><Infinite>True</Infinite></MaxGeneration><Life>$(Rng 14 20)</Life><Generation><GenerationTime>$(Rng 5 11)</GenerationTime><GenerationTimeOffset>$(Rng 0 10)</GenerationTimeOffset></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rng 50 85)</X><Y>$(Rng -3 3)</Y><Z>$(Num 0)</Z></Location><Velocity><X>$(Rng -4.4 -3.0)</X><Y>$(Num 0)</Y><Z>$(Num 0)</Z></Velocity></PVA></LocationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rng 10 18)</X><Y>$(Rng 1.2 2.0)</Y><Z>$(Num 1)</Z></Scale></PVA></ScalingValues>
$(Render 'DZ_Streak.png' 'Add' '<FadeInType>1</FadeInType><FadeIn><Frame>4</Frame></FadeIn><FadeOutType>1</FadeOutType><FadeOut><Frame>5</Frame></FadeOut>')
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
<LocationValues><Type>1</Type><PVA><Location>$(V3 @(0, $CY, 0))</Location></PVA></LocationValues>
<DrawingValues><Type>0</Type></DrawingValues>
<Name>SuckRoot</Name>
<Children>$spoke</Children>
</Node>
"@
# ---- 引き手(広い口が左を向くように180°回す。中心は歯が入る所より $SO 右) ----
$sx0 = $L + $SO; $sx1 = -$L + $SO
$trail = Sparks 'SliderSparks' 0 60 0.9 @(8, 14) 0.5 @(0.8, 1.6) $sparkMin $sparkMax 1.5 1
$slider = (Once 'SliderIn' 178 12 @($sx0, $CY, 0) @{ S = @(0, 0, 1); E = @($SL, $SL, 1); T = 51 } 'ZD_Slider.png' 'Blend' $white 180) +
          (Once 'SliderOpen' $tOpen $nOpen @{ S = @($sx0, $CY, 0); E = @($sx1, $CY, 0); T = $Ease } @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180 0 $trail) +
          (Once 'SliderHold' $tHold $nHold @($sx1, $CY, 0) @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180) +
          (Once 'SliderClose' $tClose $nClose @{ S = @($sx1, $CY, 0); E = @($sx0, $CY, 0); T = $Ease } @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180 0 $trail) +
          (Once 'SliderStop' $tShut ($tEnd - $tShut) @($sx0, $CY, 0) @($SL, $SL, 1) 'ZD_Slider.png' 'Blend' $white 180) +
          (Once 'SliderShrink' $tEnd 14 @{ S = @($sx0, $CY, 0); E = @(0, $CY, 0); T = 20 } @{ S = @($SL, $SL, 1); E = @(0, 0, 1); T = 20 } 'ZD_Slider.png' 'Blend' $white 180)

# ---- 最後(閉じたジッパーが消える所) ----
$final = (Once 'FinalFlash' ($tEnd + 10) 24 @(0, $CY, 0) @{ S = @(8, 8, 1); E = @(120, 120, 1); T = 21 } 'DZ_Glow.png' 'Add' @{ S = @(255, 245, 255, 255); E = @(160, 80, 255, 0) }) +
         (Once 'FinalRing' ($tEnd + 10) 26 @(0, $CY, 0) @{ S = @(6, 6, 1); E = @(95, 95, 1); T = 21 } 'SH_Ring.png' 'Add' @{ S = @(230, 190, 255, 230); E = @(150, 80, 255, 0) }) +
         (Sparks 'FinalSparks' ($tEnd + 10) 70 0 @(26, 44) 1.8 @(1.2, 2.8) $sparkMin $sparkMax 3)
# 撃破後の火花も位置は原点基準なので、真ん中の高さへ上げる親に入れる
$finalRoot = @"
<Node>
<CommonValues><MaxGeneration><Value>1</Value></MaxGeneration><Life>$(Num 400)</Life></CommonValues>
<LocationValues><Type>1</Type><PVA><Location>$(V3 @(0, 0, 0))</Location></PVA></LocationValues>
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
<StartFrame>0</StartFrame><EndFrame>345</EndFrame><IsLoop>False</IsLoop>
</EffekseerProject>
"@
[IO.File]::WriteAllText($Out, $text, (New-Object Text.UTF8Encoding($false)))
Write-Host "wrote $Out"
