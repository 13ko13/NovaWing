# ボスの扉が閉まりきった瞬間の「叩きつけ」(一発)の編集用ファイル(.efkproj)を作る。数値はここで変える。
# 実行: powershell -NoProfile -ExecutionPolicy Bypass -File make_slam_efkproj.ps1 [-Out ..\ShutterSlam_gen.efkproj] [-TexPrefix Texture/]
#   エディタで開いて ShutterSlam.efkefc に保存し、拡大率50で ShutterSlam.efk に書き出す。
#   ゲームでは扉の中心(扉のエフェクトと同じ位置)で、閉まりきったフレームに1回だけ再生する(約35Fで自然に消える)。
#   ※このファイルはBOM付きUTF-8で保存する(BOMなしだとPowerShell 5.1が日本語のコメントを読み違え、次の行まで消える)
#
# 約束は扉(make_efkproj.ps1)と同じ: 扉の中心が原点、扉は XY 平面、プレイヤーは -Z 側から近づく。エディタの1 = ゲームの50。
# 動的パラメーター(既定値は扉の既定の大きさ。扉の大きさを変えたときだけコードから渡す):
#   @In0 = 幅(ゲーム単位、3600)   @In1 = 高さ(ゲーム単位、1000)
#
# 第2版(12/2、ユーザー「もっと派手なエフェクトにしてもいいよ」): 中央の大きな星形の閃光、広がる光の輪(後ろに暗い輪)、
#   プレイヤーへ飛んでくる光の破片を足し、火花を倍にして速くした。第1版はスクラッチパッドの shutter_fx/slam_v1/。
# ジッパー版(12/3): 扉がジッパーになったので、左右の引き手が真ん中でぶつかった瞬間にする。第2版の閃光・輪・破片はそのまま。
#   板のスラットの白熱 → 閉じた壁全体の白熱(ZD_WallFlash)、真ん中の縦の閃光 → 継ぎ目(横)の閃光、
#   外へ走る縦の光 → 継ぎ目に沿って外へ走る光と、あとに残る継ぎ目の光。火花は紫がかった白(ジッパーの放電)。
# 構成(根拠: 桜井『閃光、爆発、残煙』閃光は白だけだと明るい背景で消えるので黒も混ぜる / 『フラッシング』大面積で手応え /
#        『やり過ぎてちょうどよい』):
#   SeamDark  (通常) 継ぎ目(横)の後ろの暗い帯。曇り空の上でも白い閃光が浮くように
#   DarkRing  (通常) 光の輪の少し外側を追う暗い輪
#   Mirror(None。0°と180°の2個。子は左半分を描けば右半分は点対称で出る)
#     PlateFlash (加算) 扉全体が一瞬オレンジに光る
#     WallFlash  (加算) 閉じた壁の縁・縫い目・継ぎ目の歯が白熱する(2枚重ね)
#     SeamLine   (加算) 継ぎ目に残る光。ゆっくり消える
#     Shock      (加算) 真ん中から継ぎ目に沿って外へ走る光(歯が次々に噛み合う)
#   Ring      (加算) 真ん中から広がる光の輪
#   Burst / Burst45 (加算) 中央の星形の閃光(4本の光条を45°ずらして2枚 = 8本)。大きく広がって消える
#   SeamFlash (加算) 継ぎ目(横)の白い閃光。太りながら消える
#   SparkL / SparkR (加算) 真ん中から左右へ飛び散って落ちる火花(重力があるので Mirror に入れない。回すと重力も逆さになる)
#   Debris    (加算) 四角い光の破片(速さZはマイナス。エディタの-Zはゲームでは扉の奥側。第2版のまま)
#   横向きの板は SH_Edge(縦の光)を rotZ 90 で寝かせて使う(大きさXが太さ、Yが長さになる)
param([string]$Out = (Join-Path (Split-Path $PSScriptRoot -Parent) 'ShutterSlam_gen.efkproj'),
      [string]$TexPrefix = 'Texture/',
      [double]$In0 = 3600, [double]$In1 = 1000,
      [int]$EqOffset = 0)  # 確認用: 扉のファイルに混ぜるとき、式の番号をずらす

function Rnd([double]$v) { "<Center>$v</Center><Max>$v</Max><Min>$v</Min>" }
function RndR([double]$a, [double]$b) { "<Center>$(($a + $b) / 2)</Center><Max>$b</Max><Min>$a</Min>" }
function EqTag([int]$eq) { if ($eq -ge 0) { $e = $eq + $EqOffset; "<DynamicEquationMin>$e</DynamicEquationMin><DynamicEquationMax>$e</DynamicEquationMax>" } else { '' } }
function Equation([string]$name, [string]$x, [string]$y, [string]$z) {
    "<DynamicEquation><Name>$name</Name><Code>@O.x = $x
@O.y = $y
@O.z = $z</Code></DynamicEquation>"
}

# 一発の板(扉の面に貼る。Fixed = XY平面のまま)
#   life: 寿命 / fade: 消えるまでのフレーム(寿命の終わりから) / locEq,scaleEq: 式の番号(-1 = 式なし)
#   velX: 横に走る速さ / scale0: 式なしのときの大きさ / scaleVelX,scaleVelY: 太る・広がる速さ / rotZ: 面の中での回転
function Flash([string]$name, [string]$tex, [string]$blend, [int[]]$col, [int]$life, [int]$fade,
               [int]$locEq, [int]$scaleEq, [double]$velX = 0, [double]$scaleVelX = 0, [int]$count = 1,
               [double]$scale0 = 1, [double]$scaleVelY = 0, [double]$rotZ = 0) {
    $blendNo = @{ Blend = 1; Add = 2 }[$blend]
    @"
<Node>
<CommonValues><MaxGeneration><Value>$count</Value></MaxGeneration><Life>$(Rnd $life)</Life><Generation><GenerationTime>$(Rnd 1E-05)</GenerationTime></Generation><ScaleEffectType>0</ScaleEffectType></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rnd 0)</X><Y>$(Rnd 0)</Y><Z>$(Rnd 0)</Z>$(EqTag $locEq)</Location><Velocity><X>$(Rnd $velX)</X><Y>$(Rnd 0)</Y><Z>$(Rnd 0)</Z></Velocity></PVA></LocationValues>
<RotationValues><Type>1</Type><PVA><Rotation><Z>$(Rnd $rotZ)</Z></Rotation></PVA></RotationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rnd $scale0)</X><Y>$(Rnd $scale0)</Y><Z>$(Rnd 1)</Z>$(EqTag $scaleEq)</Scale><Velocity><X>$(Rnd $scaleVelX)</X><Y>$(Rnd $scaleVelY)</Y><Z>$(Rnd 0)</Z></Velocity></PVA></ScalingValues>
<RendererCommonValues><ColorTexture>$TexPrefix$tex</ColorTexture><Wrap>1</Wrap><AlphaBlend>$blendNo</AlphaBlend><FadeOutType>1</FadeOutType><FadeOut><Frame>$fade</Frame></FadeOut></RendererCommonValues>
<DrawingValues><ColorAll><Fixed><R>$($col[0])</R><G>$($col[1])</G><B>$($col[2])</B><A>$($col[3])</A></Fixed></ColorAll><Sprite><Billboard>2</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children></Children>
</Node>
"@
}

# 飛び散る粒(火花・破片)。継ぎ目から一度に出る
#   vx,vy,vz: 速さの範囲 @(最小, 最大) / gravity: 下向きの加速 / size: 大きさの範囲 / life: 寿命の範囲
function Burst([string]$name, [string]$tex, [int]$count, [double[]]$vx, [double[]]$vy, [double[]]$vz,
               [double]$gravity, [double[]]$size, [double[]]$life, [int[]]$gMin, [int[]]$gMax) {
    @"
<Node>
<CommonValues><MaxGeneration><Value>$count</Value></MaxGeneration><Life>$(RndR $life[0] $life[1])</Life><Generation><GenerationTime>$(Rnd 1E-05)</GenerationTime></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rnd 0)</X><Y>$(Rnd 0)</Y><Z>$(Rnd 0)</Z>$(EqTag 5)</Location><Velocity><X>$(RndR $vx[0] $vx[1])</X><Y>$(RndR $vy[0] $vy[1])</Y><Z>$(RndR $vz[0] $vz[1])</Z></Velocity><Acceleration><X>$(Rnd 0)</X><Y>$(Rnd (-$gravity))</Y><Z>$(Rnd 0)</Z></Acceleration></PVA></LocationValues>
<RotationValues><Type>1</Type><PVA><Rotation><Z>$(RndR -180 180)</Z></Rotation><Velocity><Z>$(RndR -14 14)</Z></Velocity></PVA></RotationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(RndR $size[0] $size[1])</X><Y>$(RndR $size[0] $size[1])</Y><Z>$(Rnd 1)</Z></Scale></PVA></ScalingValues>
<RendererCommonValues><ColorTexture>$TexPrefix$tex</ColorTexture><Wrap>1</Wrap><AlphaBlend>2</AlphaBlend><FadeOutType>1</FadeOutType><FadeOut><Frame>10</Frame></FadeOut></RendererCommonValues>
<DrawingValues><ColorAll><Type>1</Type><Random><R><Max>$($gMax[0])</Max><Min>$($gMin[0])</Min></R><G><Max>$($gMax[1])</Max><Min>$($gMin[1])</Min></G><B><Max>$($gMax[2])</Max><Min>$($gMin[2])</Min></B><A><Max>255</Max><Min>220</Min></A></Random></ColorAll><Sprite><Billboard>0</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children></Children>
</Node>
"@
}

# ---- 式(番号 = 並び順)。z はマイナス(扉より少しプレイヤー側)にして、扉の層に埋もれないようにする ----
$eqs = @(
    (Equation 'SlamHalfLoc'    '-@In0 * 0.005' '0' '-0.2'),
    (Equation 'SlamHalfScale'  '@In0 * 0.01' '@In1 * 0.02' '1'),
    (Equation 'SlamSeamScale'  '4' '@In0 * 0.014' '1'),
    (Equation 'SlamDarkScale'  '7' '@In0 * 0.016' '1'),
    (Equation 'SlamShockScale' '2.4' '9' '1'),
    (Equation 'SlamSparkLoc'   '(rand() - 0.5) * 3' '(rand() - 0.5) * 2' '-0.3'),
    (Equation 'SlamSeamLoc'    '0' '0' '-0.25'),
    (Equation 'SlamLineLoc'    '-@In0 * 0.005' '0' '-0.22'),
    (Equation 'SlamLineScale'  '1.6' '@In0 * 0.01' '1')
)
# 式の番号: 0 左半分の中心 / 1 左半分の大きさ / 2 継ぎ目の閃光(長さは扉の幅の0.7倍) / 3 継ぎ目の暗い帯 / 4 外へ走る光
#           5 火花・破片の出る所(真ん中、引き手がぶつかった所) / 6 継ぎ目の真ん中 / 7,8 継ぎ目に残る光(左半分)

# ---- ノード ----
# Shock は真ん中(式6)から継ぎ目に沿って左の縁へ、約7Fで走る(左半分の幅36 ÷ 速さ5.2)
$mirrorChildren = @(
    (Flash 'PlateFlash' 'SH_Flat.png' 'Add' @(255, 110, 30, 120) 8 8 0 1),
    (Flash 'WallFlash' 'ZD_WallFlash.png' 'Add' @(255, 225, 190, 255) 10 9 0 1 -count 2),
    (Flash 'SeamLine' 'SH_Edge.png' 'Add' @(255, 170, 90, 230) 26 20 7 8 -rotZ 90),
    (Flash 'Shock' 'SH_Edge.png' 'Add' @(255, 235, 200, 255) 9 6 6 4 -velX -5.2 -rotZ 90)
) -join "`n"

$mirror = @"
<Node>
<CommonValues><MaxGeneration><Value>2</Value></MaxGeneration><Life>$(Rnd 50)</Life><Generation><GenerationTime>$(Rnd 1E-05)</GenerationTime></Generation></CommonValues>
<GenerationLocationValues><EffectsRotation>True</EffectsRotation><Type>3</Type><Circle><Division>2</Division><Type>1</Type></Circle></GenerationLocationValues>
<DrawingValues><Type>0</Type></DrawingValues>
<Name>Mirror</Name>
<Children>
$mirrorChildren
</Children>
</Node>
"@

# 輪: 大きさ4から1Fに5ずつ広がる(輪の半径は大きさの0.42倍。12Fで約27 = ゲームの1350)
# 星形の閃光: 大きさ12から1Fに2.2ずつ広がり、8Fで消える
$nodes = @(
    (Flash 'SeamDark' 'SH_Edge.png' 'Blend' @(0, 0, 0, 180) 12 10 6 3 -rotZ 90),
    (Flash 'DarkRing' 'SH_Ring.png' 'Blend' @(0, 0, 0, 120) 12 10 6 -1 -scale0 5 -scaleVelX 4.8 -scaleVelY 4.8),
    $mirror,
    (Flash 'Ring' 'SH_Ring.png' 'Add' @(255, 180, 90, 240) 12 10 6 -1 -scale0 4 -scaleVelX 5 -scaleVelY 5),
    (Flash 'Burst' 'SH_Spark.png' 'Add' @(255, 235, 185, 255) 8 7 6 -1 -scale0 12 -scaleVelX 2.2 -scaleVelY 2.2),
    (Flash 'Burst45' 'SH_Spark.png' 'Add' @(255, 200, 120, 200) 8 7 6 -1 -scale0 9 -scaleVelX 1.8 -scaleVelY 1.8 -rotZ 45),
    (Flash 'SeamFlash' 'SH_Edge.png' 'Add' @(255, 245, 220, 255) 11 10 6 2 -scaleVelX 2.0 -count 2 -rotZ 90),
    (Burst 'SparkL' 'SH_Spark.png' 28 @(-3.0, -0.4) @(-0.4, 1.4) @(-0.8, 0.2) 0.08 @(1.6, 3.6) @(16, 34) @(205, 150, 255) @(255, 235, 255)),
    (Burst 'SparkR' 'SH_Spark.png' 28 @(0.4, 3.0) @(-0.4, 1.4) @(-0.8, 0.2) 0.08 @(1.6, 3.6) @(16, 34) @(205, 150, 255) @(255, 235, 255)),
    (Burst 'Debris' 'SH_Flat.png' 30 @(-1.6, 1.6) @(-0.8, 1.6) @(-1.6, -0.4) 0.05 @(0.35, 0.9) @(18, 30) @(255, 120, 40) @(255, 220, 150))
) -join "`n"

$inp = (@($In0, $In1, 0, 0) | ForEach-Object { "<DynamicInput><Input>$_</Input></DynamicInput>" }) -join ''
$text = @"
<?xml version="1.0" encoding="utf-8"?>
<EffekseerProject>
<Root><Name>Root</Name><Children>
$nodes
</Children></Root>
<Dynamic><Inputs>$inp</Inputs><Equations>
$($eqs -join "`n")
</Equations></Dynamic>
<ProceduralModel><ProceduralModels></ProceduralModels></ProceduralModel>
<ToolVersion>1.80.7</ToolVersion><Version>3</Version>
<StartFrame>0</StartFrame><EndFrame>50</EndFrame><IsLoop>True</IsLoop>
</EffekseerProject>
"@
[IO.File]::WriteAllText($Out, $text, (New-Object Text.UTF8Encoding($false)))
Write-Host "wrote $Out"
