# ポーズ画面の「オプション」と、オプション画面の選択肢の画像を作るスクリプト
# 使い方: PowerShell で  powershell -ExecutionPolicy Bypass -File Tools\PauseOptionImages\MakePauseOptionImages.ps1
# 出力先: Data\Image\SelectFrame\ の下の、下の $options に書いた名前(普段 / _OnCursor)
# 既存の Back_Game(_OnCursor).png から文字を消した枠に、同じフォント(BIZ UDPGothic)で文字を入れる
# (元の文字は BIZ UDPGothic 約54pt・番号は約20pt。チャージの文字は長いので50ptにしている)

Add-Type -AssemblyName System.Drawing

$root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$dir = Join-Path $root "Data\Image\SelectFrame"

# 既存UIのミント色
$neon = [Drawing.Color]::FromArgb(255, 96, 233, 164)
$font = [Drawing.FontFamily]::new("BIZ UDPGothic")

# 消す範囲(左の大きい文字 / 右下の番号) x1,y1,x2,y2
$eraseRects = @(@(68, 208, 702, 289), @(628, 260, 702, 303))

# 文字: 左端x=87、縦の中心y=255.5(元の「ゲームに戻る」と同じ)
$textLeft = 87
$textCenterY = 255.5
# 番号: 左上(649,277)(元の「01」と同じ)
$numberSize = 19.6
$numberLeft = 649
$numberTop = 277

# 縦の中心をそろえるための基準の文字(「BGM」のように低い文字だけだと上にずれるため、高さはこの文字で測る)
$heightProbeText = "ゲームに戻る"

$options = @(
    # ポーズ画面
    @{ Name = "Option";            Text = "オプション";               Size = 54; Number = "03" },
    # オプション画面
    @{ Name = "Option_Release";    Text = "チャージ：離して撃つ";     Size = 50; Number = "01" },
    @{ Name = "Option_PressAgain"; Text = "チャージ：押し直して撃つ"; Size = 50; Number = "01" },
    @{ Name = "Option_SEVolume";   Text = "効果音";                   Size = 54; Number = "02" },
    @{ Name = "Option_BGMVolume";  Text = "BGM";                      Size = 54; Number = "03" },
    @{ Name = "Option_Back";       Text = "ポーズに戻る";             Size = 54; Number = "04" }
)

# 文字の形を、見た目の左端がleftに来るように作り、縦はoffsetYだけずらす
function New-TextPath([string]$text, [float]$size, [float]$left, [float]$offsetY) {
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddString($text, $font, 0, $size, ([Drawing.PointF]::new(0, 0)), [Drawing.StringFormat]::GenericTypographic)
    $bounds = $path.GetBounds()
    $matrix = [Drawing.Drawing2D.Matrix]::new()
    $matrix.Translate($left - $bounds.X, $offsetY)
    $path.Transform($matrix)
    return $path
}

# 基準の文字の見た目の上端と高さ(文字の大きさごと)
function Get-LineBounds([float]$size) {
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddString($heightProbeText, $font, 0, $size, ([Drawing.PointF]::new(0, 0)), [Drawing.StringFormat]::GenericTypographic)
    $bounds = $path.GetBounds()
    $path.Dispose()
    return $bounds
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

function Fill-Path($graphics, $path, [Drawing.Color]$color) {
    $brush = [Drawing.SolidBrush]::new($color)
    $graphics.FillPath($brush, $path)
    $brush.Dispose()
}

# 元の画像を読み込んで、文字の範囲を塗りつぶす(onCursorなら枠の色、普段は透明)
function New-Frame([string]$sourceName, [bool]$onCursor) {
    $source = [Drawing.Bitmap]::FromFile((Join-Path $dir $sourceName))
    $bitmap = [Drawing.Bitmap]::new($source)
    $source.Dispose()
    $fill = if ($onCursor) { $neon } else { [Drawing.Color]::FromArgb(0, $neon) }
    foreach ($r in $eraseRects) {
        for ($y = $r[1]; $y -le $r[3]; $y++) {
            for ($x = $r[0]; $x -le $r[2]; $x++) { $bitmap.SetPixel($x, $y, $fill) }
        }
    }
    return $bitmap
}

foreach ($option in $options) {
    foreach ($onCursor in $false, $true) {
        $sourceName = if ($onCursor) { "Back_Game_OnCursor.png" } else { "Back_Game.png" }
        $bitmap = New-Frame $sourceName $onCursor
        $g = [Drawing.Graphics]::FromImage($bitmap)
        $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality

        # 基準の文字の高さで、縦の中心をそろえる
        $line = Get-LineBounds $option.Size
        $textOffsetY = $textCenterY - $line.Height / 2 - $line.Y
        $textPath = New-TextPath $option.Text $option.Size $textLeft $textOffsetY
        # 番号は数字だけなので、数字の見た目の上端をそろえる
        $numberProbe = New-TextPath $option.Number $numberSize 0 0
        $numberPath = New-TextPath $option.Number $numberSize $numberLeft ($numberTop - $numberProbe.GetBounds().Y)

        if ($onCursor) {
            # カーソルが乗っているとき: 塗りつぶした枠の上に黒い文字
            Fill-Path $g $textPath ([Drawing.Color]::Black)
            Fill-Path $g $numberPath ([Drawing.Color]::Black)
        }
        else {
            # 普段: ミント色の光る文字
            Draw-Glow $g $textPath $neon 8
            Fill-Path $g $textPath $neon
            Draw-Glow $g $numberPath $neon 4
            Fill-Path $g $numberPath $neon
        }

        $g.Dispose()
        $outName = if ($onCursor) { $option.Name + "_OnCursor.png" } else { $option.Name + ".png" }
        $bitmap.Save((Join-Path $dir $outName), [Drawing.Imaging.ImageFormat]::Png)
        $bitmap.Dispose()
        Write-Host "作成: $outName"
    }
}
