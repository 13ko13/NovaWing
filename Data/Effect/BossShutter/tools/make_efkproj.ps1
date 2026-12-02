# ボスの扉(電子シャッター)の編集用ファイル(.efkproj)を作る。数値はここで変える。
# 実行: powershell -NoProfile -ExecutionPolicy Bypass -File make_efkproj.ps1 [-In2 0] [-In3 0] [-Out ..\Shutter_gen.efkproj]
#   エディタで開いて Shutter.efkefc に保存し、拡大率50で Shutter.efk に書き出す。
#   -In2/-In3 は確認用の入力値(ファイルに保存される既定値)。ゲームではコードが毎フレーム上書きする。
#
# 約束: 扉の中心が原点、扉は XY 平面(プレイヤーは -Z 側から近づく)。
# 動的パラメーター(コードから毎フレーム渡す。長さはゲーム単位のまま。式の中で ×0.01 / ×0.02 してエディタ単位にする):
#   @In0 = 幅(ゲーム単位、3600前後)   @In1 = 高さ(ゲーム単位、1000前後)
#   @In2 = 閉じ具合(0=開、1=閉)       @In3 = 震える強さ(0〜1)
#   薄れ具合はコードの SetColor のアルファ(全体の色の乗算)。
# 動的パラメーターは「生成した瞬間」にしか計算されないので、扉の層はすべて寿命1Fで毎フレーム出し直す。
# 寿命1Fを毎フレーム出すと2個重なって描かれる(BossNetで確認済み)ので、色の濃さは2枚重ねで決めている。
#
# 構成(ノード8): 親 Mirror(None。円周2分割で 0°と180°に回した2個 → 子は左半分を描けば右半分は点対称で出る)
#   FrameDark (通常) 枠の後ろの暗い帯。曇り空で光の枠が埋もれないように
#   PlateDark (通常) 板の暗い面。閉じ具合で左の縁から中央へ伸びる。震えでがたつく
#     PlateGrid (加算) 板の横スラット(オレンジ)
#     Edge      (加算) 板の先の縦の光。閉まると左右が中央で合わさって継ぎ目になる
#   FrameGreen(加算) 光の枠(緑。12/2にシアンから変更)。暖色度 w が上がるほど出る確率が下がる
#   FrameHot  (通常) 光の枠(オレンジ)。出る確率 = w。通常ブレンドで緑の上に描くので、重なってもオレンジが勝つ(加算だと白くなる)
#   Spark     (加算) 縁の火花。出る確率 = 震える強さ
#   暖色度 w = 1 - (1 - 0.7*In3^2) * (1 - In2)^2  (震え最大でも7割まで。閉まると1)
#   色は動的パラメーターで変えられないので、緑とオレンジの枠を確率で出し分けて混ぜている(途中はチラつく=電子ノイズ)。
param([double]$In0 = 3600, [double]$In1 = 1000, [double]$In2 = 0, [double]$In3 = 0,
      [string]$Out = (Join-Path (Split-Path $PSScriptRoot -Parent) 'Shutter_gen.efkproj'),
      [string]$TexPrefix = 'Texture/',
      [double]$AlphaScale = 1.0)  # 確認用: 全体の色のアルファ(コードの SetColor)の代わりに、全ノードのアルファに掛ける

function Rnd([double]$v) { "<Center>$v</Center><Max>$v</Max><Min>$v</Min>" }
function RndR([double]$a, [double]$b) { "<Center>$(($a + $b) / 2)</Center><Max>$b</Max><Min>$a</Min>" }
function EqTag([int]$eq) { if ($eq -ge 0) { "<DynamicEquationMin>$eq</DynamicEquationMin><DynamicEquationMax>$eq</DynamicEquationMax>" } else { '' } }

# 扉の層(寿命1F、毎フレーム出し直す板)
#   gen: 'Every'(親が持続、毎フレーム) / 'Once'(親の生成と同時に1個)
#   scaleNotBind: 大きさは親を無視する(位置と回転だけ親に従う)。板の子は板の大きさの影響を受けないように
function Layer([string]$name, [string]$tex, [string]$blend, [int[]]$col, [int]$locEq, [int]$scaleEq,
               [string]$gen = 'Every', [bool]$scaleNotBind = $false, [string]$children = '') {
    $blendNo = @{ Blend = 1; Add = 2 }[$blend]
    $max = if ($gen -eq 'Every') { '<MaxGeneration><Infinite>True</Infinite></MaxGeneration>' } else { '<MaxGeneration><Value>1</Value></MaxGeneration>' }
    $scaleBind = if ($scaleNotBind) { '<ScaleEffectType>0</ScaleEffectType>' } else { '' }
    @"
<Node>
<CommonValues>$max<Life>$(Rnd 1)</Life>$scaleBind</CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rnd 0)</X><Y>$(Rnd 0)</Y><Z>$(Rnd 0)</Z>$(EqTag $locEq)</Location></PVA></LocationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rnd 1)</X><Y>$(Rnd 1)</Y><Z>$(Rnd 1)</Z>$(EqTag $scaleEq)</Scale></PVA></ScalingValues>
<RendererCommonValues><ColorTexture>$TexPrefix$tex</ColorTexture><Wrap>1</Wrap><AlphaBlend>$blendNo</AlphaBlend></RendererCommonValues>
<DrawingValues><ColorAll><Fixed><R>$($col[0])</R><G>$($col[1])</G><B>$($col[2])</B><A>$([int]($col[3] * $AlphaScale))</A></Fixed></ColorAll><Sprite><Billboard>2</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children>$children</Children>
</Node>
"@
}

function Equation([string]$name, [string]$x, [string]$y, [string]$z) {
    "<DynamicEquation><Name>$name</Name><Code>@O.x = $x
@O.y = $y
@O.z = $z</Code></DynamicEquation>"
}

# ---- 式(番号 = 並び順) ----
$K = '(1 - 0.7 * @In3 * @In3) * (1 - @In2) * (1 - @In2)'  # 1 - 暖色度(震えは2乗: 弱いうちは緑が多く、強くなると急にオレンジへ)
# 出し分けに使う乱数。値は最小/最大の2つの式で別々に計算され、その間の乱数になる(rand() だと半端な大きさになる)ので、
# 同じフレームなら同じ値になる「時間から作る乱数」を使う。緑とオレンジは同じ値で出し分けるので、必ずどちらか一方が出る。
# 掛ける数は、1フレーム(1/60秒)で位相が約2.4ラジアン(黄金角)進むように選んだ(2πの倍数に近いと値がゆっくりしか変わらない)。
$hash = '(0.5 + 0.5 * sin(@GTime * 3913.9))'
$hashSpark = '(0.5 + 0.5 * sin(@GTime * 2107.0 + 1.7))'
$P = '(@In2 + 0.08 * @In3 * (1 - @In2))'                    # 板の幅の割合(半分の幅に対して)。震えると縁から少しのぞく
$shakeX = '(rand() - 0.5) * @In3 * 1.2'                     # 板のがたつき(エディタ単位。1.2 = ゲーム60)
$shakeY = '(rand() - 0.5) * @In3 * 0.5'
$H = '@In1 * 0.02'
$eqs = @(
    (Equation 'ShutterFrameLoc'      '-@In0 * 0.005' '0' '0'),                                   # 0 左半分の中心
    (Equation 'ShutterFrameGreenScale' "@In0 * 0.01 * step($hash, $K)" $H '1'),                  # 1
    (Equation 'ShutterFrameHotScale'  "@In0 * 0.01 * (1 - step($hash, $K))" $H '1'),             # 2
    (Equation 'ShutterFrameDarkScale' '@In0 * 0.01' $H '1'),                                     # 3
    (Equation 'ShutterPlateLoc'   "-@In0 * 0.01 * (1 - 0.5 * $P) + $shakeX" $shakeY '0'),        # 4 板の中心(左の縁から伸びる)
    (Equation 'ShutterPlateScale' "@In0 * 0.01 * $P" $H '1'),                                    # 5
    (Equation 'ShutterEdgeLoc'    "@In0 * 0.005 * $P" '0' '0'),                                  # 6 板の中心から先(内側)へ
    (Equation 'ShutterEdgeScale'  "1.6 * step(0.005, $P)" $H '1'),                               # 7 太さ1.6 = ゲーム80
    (Equation 'ShutterSparkLoc'   '-@In0 * 0.01 + rand() * 0.9' "(rand() - 0.5) * $H" '@P.z'),   # 8 左の柱の内側
    (Equation 'ShutterSparkScale' "@P.x * (1 - step(@In3, $hashSpark))" '@P.y' '1')              # 9 出る確率 = In3
)

# ---- ノード ----
# 色(2枚重ねで描かれる前提の値)
$plateChildren = (Layer 'PlateGrid' 'SH_Slats.png' 'Add' @(255, 90, 20, 170) -1 5 -gen 'Once' -scaleNotBind $true) +
                 (Layer 'Edge' 'SH_Edge.png' 'Add' @(255, 215, 160, 230) 6 7 -gen 'Once' -scaleNotBind $true)
$spark = @"
<Node>
<CommonValues><MaxGeneration><Infinite>True</Infinite></MaxGeneration><Life>$(RndR 6 11)</Life><Generation><GenerationTime>$(Rnd 0.34)</GenerationTime></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rnd 0)</X><Y>$(Rnd 0)</Y><Z>$(RndR -0.3 0.3)</Z>$(EqTag 8)</Location><Velocity><X>$(RndR 0.05 0.5)</X><Y>$(RndR -0.3 0.3)</Y><Z>$(Rnd 0)</Z></Velocity></PVA></LocationValues>
<RotationValues><Type>1</Type><PVA><Rotation><Z>$(RndR -180 180)</Z></Rotation><Velocity><Z>$(RndR -8 8)</Z></Velocity></PVA></RotationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(RndR 1.6 3.2)</X><Y>$(RndR 1.6 3.2)</Y><Z>$(Rnd 1)</Z>$(EqTag 9)</Scale></PVA></ScalingValues>
<RendererCommonValues><ColorTexture>${TexPrefix}SH_Spark.png</ColorTexture><Wrap>1</Wrap><AlphaBlend>2</AlphaBlend><FadeOutType>1</FadeOutType><FadeOut><Frame>4</Frame></FadeOut></RendererCommonValues>
<DrawingValues><ColorAll><Type>1</Type><Random><R><Max>255</Max><Min>255</Min></R><G><Max>230</Max><Min>140</Min></G><B><Max>170</Max><Min>50</Min></B><A><Max>$([int](255 * $AlphaScale))</Max><Min>$([int](200 * $AlphaScale))</Min></A></Random></ColorAll><Sprite><Billboard>0</Billboard></Sprite></DrawingValues>
<Name>Spark</Name>
<Children></Children>
</Node>
"@
$mirrorChildren = @(
    (Layer 'FrameDark' 'SH_FrameDark.png' 'Blend' @(4, 18, 8, 150) 0 3),
    (Layer 'PlateDark' 'SH_Flat.png' 'Blend' @(55, 4, 2, 150) 4 5 -children $plateChildren),
    (Layer 'FrameGreen' 'SH_Frame.png' 'Add' @(60, 255, 110, 210) 0 1),
    (Layer 'FrameHot' 'SH_Frame.png' 'Blend' @(255, 115, 30, 215) 0 2),
    $spark
) -join "`n"

$mirror = @"
<Node>
<CommonValues><MaxGeneration><Value>2</Value></MaxGeneration><Life>$(Rnd 100000)</Life><Generation><GenerationTime>$(Rnd 1E-05)</GenerationTime></Generation></CommonValues>
<GenerationLocationValues><EffectsRotation>True</EffectsRotation><Type>3</Type><Circle><Division>2</Division><Type>1</Type></Circle></GenerationLocationValues>
<DrawingValues><Type>0</Type></DrawingValues>
<Name>Mirror</Name>
<Children>
$mirrorChildren
</Children>
</Node>
"@

$inp = (@($In0, $In1, $In2, $In3) | ForEach-Object { "<DynamicInput><Input>$_</Input></DynamicInput>" }) -join ''
$text = @"
<?xml version="1.0" encoding="utf-8"?>
<EffekseerProject>
<Root><Name>Root</Name><Children>
$mirror
</Children></Root>
<Dynamic><Inputs>$inp</Inputs><Equations>
$($eqs -join "`n")
</Equations></Dynamic>
<ProceduralModel><ProceduralModels></ProceduralModels></ProceduralModel>
<ToolVersion>1.80.7</ToolVersion><Version>3</Version>
<StartFrame>0</StartFrame><EndFrame>120</EndFrame><IsLoop>True</IsLoop>
</EffekseerProject>
"@
[IO.File]::WriteAllText($Out, $text, (New-Object Text.UTF8Encoding($false)))
Write-Host "wrote $Out"
