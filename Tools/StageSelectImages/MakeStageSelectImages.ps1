# ステージセレクト用の画像を作るスクリプト
# 使い方: PowerShell で  powershell -ExecutionPolicy Bypass -File Tools\StageSelectImages\MakeStageSelectImages.ps1
# 出力先: Data\Image\StageSelect\
# ステージのプレビューは Data\Movie のボス登場ムービーから切り出したフレーム(Preview_Source_*.png)を使う
# 色は既存の選択肢画像(Game_Start.png など)に合わせてある

Add-Type -AssemblyName System.Drawing

$root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$outDir = Join-Path $root "Data\Image\StageSelect"
New-Item -ItemType Directory -Force $outDir | Out-Null

# 既存UIのミント色
$neon = [Drawing.Color]::FromArgb(255, 96, 233, 164)
# カーソルが乗っているときの下線の色(少し暗いミント)
$neonDark = [Drawing.Color]::FromArgb(255, 55, 190, 125)

# フォント
$privateFonts = [Drawing.Text.PrivateFontCollection]::new()
$privateFonts.AddFontFile((Join-Path $root "Data\Fonts\Orbitron-Black.ttf"))
$orbitron = $privateFonts.Families[0]
$jpFont = [Drawing.FontFamily]::new("Yu Gothic UI Semibold")
$buttonFont = [Drawing.FontFamily]::new("Bahnschrift SemiBold Condensed")

# ---------- 共通処理 ----------

# 透明なキャンバスを作る
function New-Canvas([int]$width, [int]$height) {
    $bitmap = [Drawing.Bitmap]::new($width, $height, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $graphics = [Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $graphics.Clear([Drawing.Color]::Transparent)
    return @($bitmap, $graphics)
}

# 点の配列から閉じた図形を作る
function New-Polygon([float[]]$xy) {
    $points = @()
    for ($i = 0; $i -lt $xy.Length; $i += 2) {
        $points += [Drawing.PointF]::new($xy[$i], $xy[$i + 1])
    }
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddPolygon([Drawing.PointF[]]$points)
    return $path
}

# 折れ線(閉じない)を作る
function New-Polyline([float[]]$xy) {
    $points = @()
    for ($i = 0; $i -lt $xy.Length; $i += 2) {
        $points += [Drawing.PointF]::new($xy[$i], $xy[$i + 1])
    }
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddLines([Drawing.PointF[]]$points)
    return $path
}

# 文字の形をパスにする
function New-TextPath([string]$text, $family, [int]$style, [float]$size, [float]$x, [float]$y) {
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddString($text, $family, $style, $size, ([Drawing.PointF]::new($x, $y)), [Drawing.StringFormat]::GenericTypographic)
    return $path
}

# 太いペンを薄く重ねて、ネオンっぽい光のにじみを作る
function Draw-Glow($graphics, $path, [Drawing.Color]$color, [float]$spread) {
    $steps = 10
    for ($i = $steps; $i -ge 1; $i--) {
        $pen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(14, $color), ($spread * $i / $steps) * 2)
        $pen.LineJoin = [Drawing.Drawing2D.LineJoin]::Round
        $graphics.DrawPath($pen, $path)
        $pen.Dispose()
    }
}

# 線を光らせて描く
function Draw-NeonLine($graphics, $path, [Drawing.Color]$color, [float]$width, [float]$spread) {
    Draw-Glow $graphics $path $color $spread
    $pen = [Drawing.Pen]::new($color, $width)
    $pen.LineJoin = [Drawing.Drawing2D.LineJoin]::Miter
    $graphics.DrawPath($pen, $path)
    $pen.Dispose()
}

# 塗りつぶしを光らせて描く
function Fill-Neon($graphics, $path, [Drawing.Color]$color, [float]$spread) {
    Draw-Glow $graphics $path $color $spread
    $brush = [Drawing.SolidBrush]::new($color)
    $graphics.FillPath($brush, $path)
    $brush.Dispose()
}

function Fill-Plain($graphics, $path, [Drawing.Color]$color) {
    $brush = [Drawing.SolidBrush]::new($color)
    $graphics.FillPath($brush, $path)
    $brush.Dispose()
}

function Save-Canvas($canvas, [string]$name) {
    $canvas[1].Dispose()
    $canvas[0].Save((Join-Path $outDir $name), [Drawing.Imaging.ImageFormat]::Png)
    $canvas[0].Dispose()
    Write-Host "作成: $name"
}

# ---------- ステージの情報 ----------
$stages = @(
    @{ No = 1; Name = "海上";     Area = "AREA : OCEAN";       Source = "Preview_Source_Stage1.png" },
    @{ No = 2; Name = "廃墟都市"; Area = "AREA : RUINED CITY"; Source = "Preview_Source_Stage2.png" }
)

# ---------- 選択肢の帯(既存の Game_Start.png と同じ形・同じ 768x512) ----------
$barShape = @(64,204, 704,204, 704,306, 622,306, 602,290, 532,290, 512,306, 64,306)
$underLine = @(70,291, 504,291, 504,299, 70,299)

foreach ($stage in $stages) {
    $title = "STAGE " + $stage.No
    $number = "{0:D2}" -f $stage.No

    # 通常
    $canvas = New-Canvas 768 512
    $g = $canvas[1]
    Fill-Plain $g (New-Polygon $barShape) ([Drawing.Color]::FromArgb(150, 0, 0, 0))
    Draw-NeonLine $g (New-Polygon $barShape) $neon 4 10
    Fill-Neon $g (New-Polygon $underLine) $neon 6
    Fill-Neon $g (New-TextPath $title $orbitron 0 54 84 216) $neon 8
    Fill-Neon $g (New-TextPath $stage.Name $jpFont 0 30 400 232) $neon 6
    Fill-Neon $g (New-TextPath $number $orbitron 0 18 648 278) $neon 4
    Save-Canvas $canvas ("Stage{0}.png" -f $stage.No)

    # カーソルが乗っているとき(塗りつぶし+黒文字)
    $canvas = New-Canvas 768 512
    $g = $canvas[1]
    Fill-Neon $g (New-Polygon $barShape) $neon 12
    Fill-Plain $g (New-Polygon $underLine) $neonDark
    Fill-Plain $g (New-TextPath $title $orbitron 0 54 84 216) ([Drawing.Color]::Black)
    Fill-Plain $g (New-TextPath $stage.Name $jpFont 0 30 400 232) ([Drawing.Color]::Black)
    Fill-Plain $g (New-TextPath $number $orbitron 0 18 648 278) ([Drawing.Color]::Black)
    Save-Canvas $canvas ("Stage{0}_OnCursor.png" -f $stage.No)
}

# ---------- ステージのプレビュー(1040x700) ----------
$frameShape = @(24,48, 48,24, 760,24, 780,8, 1000,8, 1016,24, 1016,652, 992,676, 48,676, 24,652)
$shotLeft = 44; $shotTop = 44; $shotWidth = 952; $shotHeight = 536

foreach ($stage in $stages) {
    $canvas = New-Canvas 1040 700
    $g = $canvas[1]

    # 枠の中を黒く塗ってから光る枠線
    Fill-Plain $g (New-Polygon $frameShape) ([Drawing.Color]::FromArgb(235, 0, 0, 0))
    Draw-NeonLine $g (New-Polygon $frameShape) $neon 4 14

    # ゲーム画面の切り出し(16:9 のまま縮小)
    $source = [Drawing.Image]::FromFile((Join-Path $PSScriptRoot $stage.Source))
    $g.DrawImage($source, ([Drawing.Rectangle]::new($shotLeft, $shotTop, $shotWidth, $shotHeight)))
    $source.Dispose()

    # 画面に薄いスキャンライン
    $linePen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(40, 0, 0, 0), 1)
    for ($y = $shotTop; $y -lt $shotTop + $shotHeight; $y += 3) {
        $g.DrawLine($linePen, $shotLeft, $y, $shotLeft + $shotWidth, $y)
    }
    $linePen.Dispose()

    # 画面のふちを細い線で囲む
    $shotFrame = New-Polygon @($shotLeft,$shotTop, ($shotLeft+$shotWidth),$shotTop, ($shotLeft+$shotWidth),($shotTop+$shotHeight), $shotLeft,($shotTop+$shotHeight))
    $pen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(160, $neon), 2)
    $g.DrawPath($pen, $shotFrame)
    $pen.Dispose()

    # 左上のステージ番号タグ
    $tag = New-Polygon @(44,44, 300,44, 276,96, 44,96)
    Fill-Plain $g $tag $neon
    Fill-Plain $g (New-TextPath ("STAGE {0:D2}" -f $stage.No) $orbitron 0 30 60 54) ([Drawing.Color]::Black)

    # 下の情報欄: ステージ名とエリア名
    Fill-Neon $g (New-TextPath $stage.Name $jpFont 0 46 64 594) $neon 8
    $areaPath = New-TextPath $stage.Area $orbitron 0 22 0 0
    $areaWidth = $areaPath.GetBounds().Width
    Fill-Neon $g (New-TextPath $stage.Area $orbitron 0 22 (980 - $areaWidth) 626) $neon 5
    Fill-Neon $g (New-Polygon @(64,660, 600,660, 600,664, 64,664)) $neon 4

    Save-Canvas $canvas ("Stage{0}_Preview.png" -f $stage.No)
}

# ---------- 画面全体の背景(1920x1080) ----------
$canvas = New-Canvas 1920 1080
$g = $canvas[1]

# 後ろのタイトル画面を暗くする半透明の黒
$g.Clear([Drawing.Color]::FromArgb(228, 0, 0, 2))

# 横方向のうっすらした走査線
$linePen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(10, $neon), 1)
for ($y = 0; $y -lt 1080; $y += 6) { $g.DrawLine($linePen, 0, $y, 1920, $y) }
$linePen.Dispose()

# 見出し
Fill-Neon $g (New-TextPath "STAGE SELECT" $orbitron 0 64 120 64) $neon 12
# 見出しの下の線(既存の選択肢枠と同じく途中に段差)
Draw-NeonLine $g (New-Polyline @(120,170, 1460,170, 1480,152, 1600,152, 1620,170, 1800,170)) $neon 3 8

# 四隅のかぎかっこ
$corner = 60
$margin = 40
$corners = @(
    @($margin, ($margin + $corner), $margin, $margin, ($margin + $corner), $margin),
    @((1920 - $margin - $corner), $margin, (1920 - $margin), $margin, (1920 - $margin), ($margin + $corner)),
    @($margin, (1080 - $margin - $corner), $margin, (1080 - $margin), ($margin + $corner), (1080 - $margin)),
    @((1920 - $margin - $corner), (1080 - $margin), (1920 - $margin), (1080 - $margin), (1920 - $margin), (1080 - $margin - $corner))
)
foreach ($points in $corners) { Draw-NeonLine $g (New-Polyline $points) $neon 4 8 }

Save-Canvas $canvas "StageSelect_BackGround.png"

# ---------- Bボタンと「戻る」(既存の Button_A.png / Decide.png に合わせる) ----------
$canvas = New-Canvas 128 128
$g = $canvas[1]
$circle = [Drawing.Drawing2D.GraphicsPath]::new()
$circle.AddEllipse(20, 20, 88, 88)
Fill-Plain $g $circle $neon
$letter = New-TextPath "B" $buttonFont 0 72 0 0
$bounds = $letter.GetBounds()
$letter = New-TextPath "B" $buttonFont 0 72 (64 - $bounds.Width / 2 - $bounds.X) (64 - $bounds.Height / 2 - $bounds.Y)
Fill-Plain $g $letter ([Drawing.Color]::Black)
Save-Canvas $canvas "Button_B.png"

$canvas = New-Canvas 128 64
$g = $canvas[1]
$text = New-TextPath "戻る" $jpFont 0 60 0 0
$bounds = $text.GetBounds()
$text = New-TextPath "戻る" $jpFont 0 60 (64 - $bounds.Width / 2 - $bounds.X) (32 - $bounds.Height / 2 - $bounds.Y)
Fill-Plain $g $text $neon
Save-Canvas $canvas "Back.png"

# ---------- チュートリアルありのバッジ(400x160) ----------
# 文字を読まなくても分かるように、コントローラーの絵 + TUTORIAL
$canvas = New-Canvas 400 160
$g = $canvas[1]

# 少し斜めに切ったタグの形
$badge = New-Polygon @(36,30, 372,30, 372,104, 348,130, 28,130, 28,38)
Fill-Neon $g $badge $neon 14
# 内側の細い黒線(枠っぽく見せる)
$innerPen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(200, 0, 0, 0), 2)
$g.DrawPath($innerPen, (New-Polygon @(42,38, 364,38, 364,100, 344,122, 36,122, 36,44)))
$innerPen.Dispose()

# コントローラーの形(本体 + 左右のグリップ)
$pad = [Drawing.Drawing2D.GraphicsPath]::new()
$pad.AddEllipse(46, 62, 44, 56)
$pad.AddEllipse(110, 62, 44, 56)
$pad.AddRectangle([Drawing.RectangleF]::new(62, 56, 76, 36))
$pad.AddEllipse(54, 52, 30, 30)
$pad.AddEllipse(116, 52, 30, 30)
$pad.FillMode = [Drawing.Drawing2D.FillMode]::Winding
Fill-Plain $g $pad ([Drawing.Color]::Black)
# 十字キー
Fill-Plain $g (New-Polygon @(64,72, 72,72, 72,64, 80,64, 80,72, 88,72, 88,80, 80,80, 80,88, 72,88, 72,80, 64,80)) $neon
# 4つのボタン
$buttons = [Drawing.Drawing2D.GraphicsPath]::new()
$buttons.AddEllipse(124, 63, 9, 9)
$buttons.AddEllipse(124, 81, 9, 9)
$buttons.AddEllipse(115, 72, 9, 9)
$buttons.AddEllipse(133, 72, 9, 9)
Fill-Plain $g $buttons $neon

# 文字
Fill-Plain $g (New-TextPath "TUTORIAL" $orbitron 0 29 168 65) ([Drawing.Color]::Black)

Save-Canvas $canvas "Tutorial_Badge.png"