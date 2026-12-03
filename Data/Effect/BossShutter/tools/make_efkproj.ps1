# ボスの扉(ジッパー版)の編集用ファイル(.efkproj)を作る。数値はここで変える。
# 実行: powershell -NoProfile -ExecutionPolicy Bypass -File make_efkproj.ps1 [-In2 0] [-In3 0] [-Out ..\Shutter_gen.efkproj]
#   Tools/EffekseerEq の convert で Shutter.efkefc に保存し、拡大率50で Shutter.efk に書き出す(書き出したら _gen.efkproj は消す)。
#   -In2/-In3 は確認用の入力値(ファイルに保存される既定値)。ゲームではコードが毎フレーム上書きする。
#   ※このファイルはBOM付きUTF-8で保存する(BOMなしだとPowerShell 5.1が日本語のコメントを読み違える)
#
# 約束(前の電子シャッター版と同じ。ゲームのコードは変えない): 扉の中心が原点、扉は XY 平面。
#   DxLibは左手系なので、エディタの +Z がゲームの -Z(プレイヤーが近づいてくる側)。
# 動的パラメーター(コードから毎フレーム渡す。長さはゲーム単位のまま。式の中で ×0.01 / ×0.02 してエディタ単位にする):
#   @In0 = 幅(ゲーム単位、3600)   @In1 = 高さ(ゲーム単位、1000)
#   @In2 = 閉じ具合(0=開、1=閉)   @In3 = 震える強さ(0〜1。ゲームでは閉まった後も1のまま残る)
#   薄れ具合はコードの SetColor のアルファ(全体の色の乗算)。
# 動的パラメーターは「生成した瞬間」にしか計算されないので、扉の層はほぼすべて寿命1Fで毎フレーム出し直す。
# 寿命1Fを毎フレーム出すと2個重なって描かれる(BossNetで確認済み)ので、色の濃さは2枚重ねで決めている。
#
# ジッパー版(12/3): 開いている扉 = 上下の縁に歯が内側を向いた、開いたジッパー。左右の端に引き手が止まっている。
#   震える → 引き手が引っかかりながらガタつき、火花が出る(歯の先の光が紫からオレンジへ)。
#   閉まる → 左右の引き手が真ん中へ走り、通った後ろは閉じたジッパーの壁になる。真ん中で引き手どうしがぶつかって閉まりきる。
#   当たり判定(左右の縁から真ん中へ伸びる板)と同じ形: 引き手の列の歯の先 = 板の先。
# 第3版(12/3、ユーザー「おもちゃっぽい」): 素材を描き直し(gen_zipdoor_tex.ps1)、開いている所の縁から紫の闇がにじみ、
#   闇の中で紫の放電がゆらぐようにした。開いている間の色を緑から紫へ(震えるとオレンジになるのは同じ)。
# 構成: 親 Mirror(None。円周2分割で 0°と180°に回した2個 → 子は左半分を描けば右半分は点対称で出る)
#   Void       (通常) 上下の歯の内側の闇(ZD_Void)
#   WispTop / WispBottom (加算) 闇の中の放電(4コマから1つ)。5Fごとに出て約30Fで薄れて消える(寿命1Fではない)
#   Frame      (通常) 上下の布テープと内側を向いた歯(ZD_Frame)
#   LineCool   (加算) 歯の先の光の線(紫)。暖色度 w が上がるほど出る確率が下がる
#   LineHot    (通常) 歯の先の光の線(オレンジ)。出る確率 = w(通常ブレンドで紫の上に描くので、重なってもオレンジが勝つ)
#   SegRoot    (None) 壁の親。大きさ = (幅/3600, 高さ/1000)。壁は 3600x1000 の大きさで作ってある
#     Seg0〜8  (None) 壁の1枚分(幅200)。位置は左の縁から200ずつ。大きさXの式で、引き手が通った分だけ出る
#       Tile     (通常) 閉じた壁(ZD_Seg)
#       TileGlow (加算) 壁の継ぎ目のオレンジの光
#   ColumnRoot (None) 引き手の列の位置(= 引き手の先)とガタつき(閉まりきったらガタつかない)
#     Column   (通常) 引き手の縦の列(開いている所の縁。歯の先が中心、右に闇。ZD_Column)。閉まりきったら消える
#     Slider   (通常) 引き手(ZD_Slider)。閉まりきると、左右の引き手が真ん中で向かい合って止まる
#   Spark      (加算) 引き手の火花。出る確率 = 震える強さ、閉まっている途中は必ず、閉まりきったら出ない
#   暖色度 w = 1 - (1 - 0.7*In3^2) * (1 - In2)^2  (震え最大でも7割まで。閉まると1)
#   テクスチャは gen_zipdoor_tex.ps1(ZD_*)、火花は gen_shutter_tex.ps1 の SH_Spark
param([double]$In0 = 3600, [double]$In1 = 1000, [double]$In2 = 0, [double]$In3 = 0,
      [string]$Out = (Join-Path (Split-Path $PSScriptRoot -Parent) 'Shutter_gen.efkproj'),
      [string]$TexPrefix = 'Texture/',
      [double]$AlphaScale = 1.0)  # 確認用: 全体の色のアルファ(コードの SetColor)の代わりに、全ノードのアルファに掛ける

function Rnd([double]$v) { "<Center>$v</Center><Max>$v</Max><Min>$v</Min>" }
function RndR([double]$a, [double]$b) { "<Center>$(($a + $b) / 2)</Center><Max>$b</Max><Min>$a</Min>" }
function EqTag([int]$eq) { if ($eq -ge 0) { "<DynamicEquationMin>$eq</DynamicEquationMin><DynamicEquationMax>$eq</DynamicEquationMax>" } else { '' } }

# 扉の層(寿命1F)
#   gen: 'Every'(親が持続、毎フレーム) / 'Once'(親の生成と同時に1個)
#   tex = '' なら描かない親
#   loc/scale: 式がないときの値(式があるときは @P として式に渡る)
function Layer([string]$name, [string]$tex, [string]$blend, [int[]]$col, [int]$locEq, [int]$scaleEq,
               [string]$gen = 'Every', [string]$children = '',
               [double[]]$loc = @(0, 0, 0), [double[]]$scale = @(1, 1, 1)) {
    $max = if ($gen -eq 'Every') { '<MaxGeneration><Infinite>True</Infinite></MaxGeneration>' } else { '<MaxGeneration><Value>1</Value></MaxGeneration>' }
    if ($tex -eq '') {
        $draw = '<DrawingValues><Type>0</Type></DrawingValues>'
        $render = ''
    } else {
        $blendNo = @{ Blend = 1; Add = 2 }[$blend]
        $render = "<RendererCommonValues><ColorTexture>$TexPrefix$tex</ColorTexture><Wrap>1</Wrap><AlphaBlend>$blendNo</AlphaBlend></RendererCommonValues>"
        $draw = "<DrawingValues><ColorAll><Fixed><R>$($col[0])</R><G>$($col[1])</G><B>$($col[2])</B><A>$([int]($col[3] * $AlphaScale))</A></Fixed></ColorAll><Sprite><Billboard>2</Billboard></Sprite></DrawingValues>"
    }
    @"
<Node>
<CommonValues>$max<Life>$(Rnd 1)</Life></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rnd $loc[0])</X><Y>$(Rnd $loc[1])</Y><Z>$(Rnd $loc[2])</Z>$(EqTag $locEq)</Location></PVA></LocationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rnd $scale[0])</X><Y>$(Rnd $scale[1])</Y><Z>$(Rnd $scale[2])</Z>$(EqTag $scaleEq)</Scale></PVA></ScalingValues>
$render
$draw
<Name>$name</Name>
<Children>$children</Children>
</Node>
"@
}
# 闇の中の放電: 12Fごとに1枚出し、寿命26〜34F、8Fで現れて12Fで消える(重なって、ゆっくり入れ替わる)。4コマから乱数で1つ
function Wisp([string]$name, [string]$tex, [int]$locEq, [int]$scaleEq) {
    @"
<Node>
<CommonValues><MaxGeneration><Infinite>True</Infinite></MaxGeneration><Life>$(RndR 26 34)</Life><Generation><GenerationTime>$(Rnd 12)</GenerationTime></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rnd 0)</X><Y>$(Rnd 0)</Y><Z>$(Rnd 0)</Z>$(EqTag $locEq)</Location><Velocity><X>$(RndR -0.04 0.04)</X><Y>$(Rnd 0)</Y><Z>$(Rnd 0)</Z></Velocity></PVA></LocationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(Rnd 1)</X><Y>$(Rnd 1)</Y><Z>$(Rnd 1)</Z>$(EqTag $scaleEq)</Scale></PVA></ScalingValues>
<RendererCommonValues><ColorTexture>$TexPrefix$tex</ColorTexture><Wrap>1</Wrap><AlphaBlend>2</AlphaBlend><FadeInType>1</FadeInType><FadeIn><Frame>8</Frame></FadeIn><FadeOutType>1</FadeOutType><FadeOut><Frame>12</Frame></FadeOut><UV>2</UV><UVAnimation><AnimationParams><Size><X>512</X><Y>128</Y></Size><FrameLength><Infinite>True</Infinite></FrameLength><FrameCountX>4</FrameCountX><FrameCountY>1</FrameCountY><StartSheet><Center>1</Center><Max>3</Max><Min>0</Min></StartSheet></AnimationParams></UVAnimation></RendererCommonValues>
<DrawingValues><ColorAll><Fixed><R>185</R><G>120</G><B>255</B><A>$([int](140 * $AlphaScale))</A></Fixed></ColorAll><Sprite><Billboard>2</Billboard></Sprite></DrawingValues>
<Name>$name</Name>
<Children></Children>
</Node>
"@
}

function Equation([string]$name, [string]$x, [string]$y, [string]$z) {
    "<DynamicEquation><Name>$name</Name><Code>@O.x = $x
@O.y = $y
@O.z = $z</Code></DynamicEquation>"
}
# 0〜1に収める(動的パラメーターの式には sin/cos/rand/step しかない)
function Clamp01([string]$v) { "(($v) * step(0, $v) * (1 - step(1, $v)) + step(1, $v))" }

# ---- 式(番号 = 並び順) ----
$K = '(1 - 0.7 * @In3 * @In3) * (1 - @In2) * (1 - @In2)'  # 1 - 暖色度(震えは2乗: 弱いうちは紫が多く、強くなると急にオレンジへ)
# 出し分けに使う乱数。同じフレームなら同じ値になる「時間から作る乱数」(前の版と同じ)。
$hash = '(0.5 + 0.5 * sin(@GTime * 3913.9))'
$hashSpark = '(0.5 + 0.5 * sin(@GTime * 2107.0 + 1.7))'
$P = '(@In2 + 0.06 * @In3 * (1 - @In2))'                    # 引き手が進んだ割合(半分の幅に対して)。震えると引っかかりながら少し出る
$B = "(-@In0 * 0.01 * (1 - $P))"                            # 引き手の先(= 当たり判定の板の先)の x。エディタ単位
$Open = '(1 - step(0.999, @In2))'                          # 閉まりきったら0(ガタつきと火花を止める)
$R = "((@In3 + (1 - @In3) * step(0.001, @In2)) * $Open)"   # 火花の出る確率(震える強さ。閉まっている途中は必ず)
$H = '@In1 * 0.02'
# 放電の帯: 歯の先(縁から180)から内側へ450。帯の中心は縁から405 = エディタ8.1
$eqs = @(
    (Equation 'ZipDoorFrameLoc'       '-@In0 * 0.005' '0' '0'),                                      # 0 左半分の中心
    (Equation 'ZipDoorFrameScale'     '@In0 * 0.01' $H '1'),                                         # 1
    (Equation 'ZipDoorLineCoolScale'  "@In0 * 0.01 * step($hash, $K)" $H '1'),                       # 2
    (Equation 'ZipDoorLineHotScale'   "@In0 * 0.01 * (1 - step($hash, $K))" $H '1'),                 # 3
    (Equation 'ZipDoorSegRootScale'   '@In0 / 3600' '@In1 / 1000' '1'),                              # 4
    (Equation 'ZipDoorSegScale'       (Clamp01 "9 * $P - @P.x") '1' '1'),                            # 5 @P.x = 何枚目か
    (Equation 'ZipDoorColumnLoc'      "$B + (rand() - 0.35) * @In3 * $Open * 1.6" "(rand() - 0.5) * @In3 * $Open * 0.6" '0.02'),  # 6 歯の先が引き手の先
    (Equation 'ZipDoorColumnScale'    "6.4 * $Open" $H '1'),                                         # 7 閉まりきったら消える
    (Equation 'ZipDoorSparkLoc'       "$B + (rand() - 0.5) * 1.6" '(rand() - 0.5) * 2.4' '@P.z'),    # 8 引き手のまわり
    (Equation 'ZipDoorSparkScale'     "@P.x * (1 - step($R, $hashSpark))" '@P.y' '1'),               # 9
    (Equation 'ZipDoorWispTopLoc'     '-@In0 * 0.005' '@In1 * 0.01 - 8.1' '0'),                      # 10
    (Equation 'ZipDoorWispBottomLoc'  '-@In0 * 0.005' '-@In1 * 0.01 + 8.1' '0'),                     # 11
    (Equation 'ZipDoorWispScale'      '@In0 * 0.01' '9' '1')                                         # 12
)

# ---- ノード ----
# 壁: 9枚(幅200 = エディタ4)。Seg の大きさXの値(@P.x)に「何枚目か」を入れておき、式で 9*P - 何枚目か を0〜1に収める
$segs = for ($i = 0; $i -lt 9; $i++) {
    $tile = (Layer 'Tile' 'ZD_Seg.png' 'Blend' @(255, 255, 255, 215) -1 -1 -gen 'Once' -loc @(2, 0, 0) -scale @(4, 20, 1)) +
            (Layer 'TileGlow' 'ZD_SegGlow.png' 'Add' @(255, 110, 30, 110) -1 -1 -gen 'Once' -loc @(2, 0, 0) -scale @(4, 20, 1))
    Layer "Seg$i" '' '' $null -1 5 -gen 'Once' -children $tile -loc @((-36 + 4 * $i), 0, 0) -scale @($i, 1, 1)
}
$segRoot = Layer 'SegRoot' '' '' $null -1 4 -children ($segs -join "`n")

# 引き手の列: 描かない親(位置とガタつき)の下に、列と引き手を置く(列を大きさ0で消しても引き手は残る)
# 列(幅320 = 6.4)は歯の先が中心。引き手は大きさ8.4(ゲーム420)、前の縁は中心から +184 = 3.68 なので -3.68
$colChildren = (Layer 'Column' 'ZD_Column.png' 'Blend' @(255, 255, 255, 215) -1 7 -gen 'Once') +
               (Layer 'Slider' 'ZD_Slider.png' 'Blend' @(255, 255, 255, 235) -1 -1 -gen 'Once' -loc @(-3.68, 0, 0.02) -scale @(8.4, 8.4, 1))
$column = Layer 'ColumnRoot' '' '' $null 6 -1 -children $colChildren

$spark = @"
<Node>
<CommonValues><MaxGeneration><Infinite>True</Infinite></MaxGeneration><Life>$(RndR 6 11)</Life><Generation><GenerationTime>$(Rnd 0.34)</GenerationTime></Generation></CommonValues>
<LocationValues><Type>1</Type><PVA><Location><X>$(Rnd 0)</X><Y>$(Rnd 0)</Y><Z>$(RndR 0.1 0.3)</Z>$(EqTag 8)</Location><Velocity><X>$(RndR 0.05 0.5)</X><Y>$(RndR -0.3 0.3)</Y><Z>$(Rnd 0)</Z></Velocity></PVA></LocationValues>
<RotationValues><Type>1</Type><PVA><Rotation><Z>$(RndR -180 180)</Z></Rotation><Velocity><Z>$(RndR -8 8)</Z></Velocity></PVA></RotationValues>
<ScalingValues><Type>1</Type><PVA><Scale><X>$(RndR 1.6 3.2)</X><Y>$(RndR 1.6 3.2)</Y><Z>$(Rnd 1)</Z>$(EqTag 9)</Scale></PVA></ScalingValues>
<RendererCommonValues><ColorTexture>${TexPrefix}SH_Spark.png</ColorTexture><Wrap>1</Wrap><AlphaBlend>2</AlphaBlend><FadeOutType>1</FadeOutType><FadeOut><Frame>4</Frame></FadeOut></RendererCommonValues>
<DrawingValues><ColorAll><Type>1</Type><Random><R><Max>255</Max><Min>200</Min></R><G><Max>235</Max><Min>150</Min></G><B><Max>255</Max><Min>255</Min></B><A><Max>$([int](255 * $AlphaScale))</Max><Min>$([int](200 * $AlphaScale))</Min></A></Random></ColorAll><Sprite><Billboard>0</Billboard></Sprite></DrawingValues>
<Name>Spark</Name>
<Children></Children>
</Node>
"@
$mirrorChildren = @(
    (Layer 'Void' 'ZD_Void.png' 'Blend' @(255, 255, 255, 225) 0 1),
    (Wisp 'WispTop' 'ZD_WispTop.png' 10 12),
    (Wisp 'WispBottom' 'ZD_WispBottom.png' 11 12),
    (Layer 'Frame' 'ZD_Frame.png' 'Blend' @(255, 255, 255, 215) 0 1),
    (Layer 'LineCool' 'ZD_EdgeLine.png' 'Add' @(170, 105, 255, 150) 0 2),
    (Layer 'LineHot' 'ZD_EdgeLine.png' 'Blend' @(255, 120, 35, 180) 0 3),
    $segRoot,
    $column,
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

