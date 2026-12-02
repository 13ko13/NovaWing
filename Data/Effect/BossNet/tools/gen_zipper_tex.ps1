# 網のジッパー用テクスチャを作る。実行: powershell -NoProfile -ExecutionPolicy Bypass -File gen_zipper_tex.ps1
# 出力先: ../Texture/
# 向き: 横(U)=ジッパーの太さ方向、縦(V)=長手方向。下(V=1)が線の始点、上(V=0)が線の終点。
# NB_ZipExtend : 閉じたジッパーが始点から終点へ伸びる連番(横に frames コマ)
# NB_ZipRemain : 開いた分(始点側)が消えていく連番(横に frames コマ)
# NB_ZipHalfL/R: 開いた後の片側の1かけら(歯は内側。L は歯が右の端、R は歯が左の端)
# NB_ZipSlider : 引き手(上=進む向き)
# NB_ZipGlow   : 予告の点滅に使う紫のやわらかい帯(横方向の断面)
Add-Type -AssemblyName System.Drawing

$outDir = Join-Path $PSScriptRoot '..\Texture'
New-Item -ItemType Directory -Force $outDir | Out-Null
$outDir = (Resolve-Path $outDir).Path

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
public static class ZipTex {
    // 色(紫=ジッパー)
    static readonly Color TapeEdge  = Color.FromArgb(255, 178, 92, 255);
    static readonly Color TapeBody  = Color.FromArgb(255, 62, 20, 98);
    static readonly Color TapeInner = Color.FromArgb(255, 30, 8, 50);
    static readonly Color Outline   = Color.FromArgb(255, 18, 4, 32);
    static readonly Color ToothTop  = Color.FromArgb(255, 250, 244, 255);
    static readonly Color ToothSide = Color.FromArgb(255, 186, 158, 228);

    static Graphics Begin(Bitmap bmp) {
        var g = Graphics.FromImage(bmp);
        g.SmoothingMode = SmoothingMode.AntiAlias;
        g.PixelOffsetMode = PixelOffsetMode.HighQuality;
        g.Clear(Color.FromArgb(0, 62, 20, 98));
        return g;
    }
    static void Fill(Graphics g, Color c, float x, float y, float w, float h) {
        using (var b = new SolidBrush(c)) g.FillRectangle(b, x, y, w, h);
    }
    static GraphicsPath Round(float x, float y, float w, float h, float r) {
        var p = new GraphicsPath();
        p.AddArc(x, y, r * 2, r * 2, 180, 90);
        p.AddArc(x + w - r * 2, y, r * 2, r * 2, 270, 90);
        p.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0, 90);
        p.AddArc(x, y + h - r * 2, r * 2, r * 2, 90, 90);
        p.CloseFigure();
        return p;
    }
    // 歯1つ(横長の角丸。上半分を明るく)
    static void Tooth(Graphics g, float x, float y, float w, float h) {
        using (var outline = Round(x - 2, y - 2, w + 4, h + 4, 4))
        using (var b = new SolidBrush(Outline)) g.FillPath(b, outline);
        using (var body = Round(x, y, w, h, 3))
        using (var b = new LinearGradientBrush(new RectangleF(x, y - 1, w, h + 2), ToothTop, ToothSide, 90f))
            g.FillPath(b, body);
    }
    // 布テープ。outerX = 外側の端、dir = 内側へ向かう向き(+1/-1)
    static void Tape(Graphics g, float outerX, float dir, float width, float height) {
        float x0 = dir > 0 ? outerX : outerX - width;
        Fill(g, TapeBody, x0, -4, width, height + 8);
        float edge = dir > 0 ? outerX : outerX - 5;
        Fill(g, TapeEdge, edge, -4, 5, height + 8);
        float inner = dir > 0 ? outerX + width - 5 : outerX - width;
        Fill(g, TapeInner, inner, -4, 5, height + 8);
    }
    // 閉じたジッパー全体(w x h)
    static Bitmap Closed(int w, int h, float pitch) {
        var bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb);
        using (var g = Begin(bmp)) {
            float tape = w * 0.30f;
            Tape(g, w * 0.03f, +1, tape, h);
            Tape(g, w * 0.97f, -1, tape, h);
            // 中の闇
            Fill(g, Outline, w * 0.03f + tape, -4, w * 0.94f - tape * 2, h + 8);
            // かみ合う歯(左右で半ピッチずらす)
            float toothW = w * 0.34f, toothH = pitch * 0.38f;
            for (float y = 0; y < h; y += pitch) {
                Tooth(g, w * 0.5f - toothW * 0.78f, y, toothW, toothH);
                Tooth(g, w * 0.5f - toothW * 0.22f, y + pitch * 0.5f, toothW, toothH);
            }
        }
        return bmp;
    }
    // 連番。reveal=true: 下(始点)から現れる / false: 下(始点)から消える
    public static void SaveSheet(string path, int w, int h, int frames, float pitch, bool reveal) {
        using (var full = Closed(w, h, pitch))
        using (var sheet = new Bitmap(w * frames, h, PixelFormat.Format32bppArgb)) {
            using (var g = Graphics.FromImage(sheet)) {
                g.Clear(Color.FromArgb(0, 62, 20, 98));
                g.CompositingMode = CompositingMode.SourceCopy;
                g.InterpolationMode = InterpolationMode.NearestNeighbor;
                g.PixelOffsetMode = PixelOffsetMode.Half;
                for (int f = 0; f < frames; f++) {
                    // reveal: f=0 で少しだけ、最後のコマで全部。消える側: f=0 は全部残り、1Fごとに 1/frames ずつ消える(ゲームの線の伸びと合わせる)
                    int cut = (int)Math.Round((double)h * (reveal ? f + 1 : f) / frames);
                    var src = reveal ? new Rectangle(0, h - cut, w, cut) : new Rectangle(0, 0, w, h - cut);
                    if (src.Height <= 0) continue;
                    var dst = new Rectangle(f * w, src.Y, w, src.Height);
                    g.DrawImage(full, dst, src, GraphicsUnit.Pixel);
                }
            }
            sheet.Save(path, ImageFormat.Png);
        }
    }
    // 開いた後の片側。teethOnRight=true なら歯が右の端
    public static void SaveHalf(string path, int w, int h, float pitch, bool teethOnRight) {
        using (var bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb)) {
            using (var g = Begin(bmp)) {
                // 歯が右の形を作り、左右の反対側は反転して作る
                if (!teethOnRight) { g.TranslateTransform(w, 0); g.ScaleTransform(-1, 1); }
                float margin = 8;                       // 上下を少し空けて、かけらの切れ目にする
                float tape = w * 0.58f;
                float x0 = w * 0.04f;
                Fill(g, TapeBody, x0, margin, tape, h - margin * 2);
                Fill(g, TapeEdge, x0, margin, 8, h - margin * 2);
                Fill(g, TapeInner, x0 + tape - 8, margin, 8, h - margin * 2);
                float toothW = w * 0.40f, toothH = pitch * 0.40f;
                for (float y = margin; y + toothH <= h - margin; y += pitch)
                    Tooth(g, x0 + tape - 4, y, toothW, toothH);
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // 引き手。上が進む向き
    public static void SaveSlider(string path, int size) {
        using (var bmp = new Bitmap(size, size, PixelFormat.Format32bppArgb)) {
            using (var g = Begin(bmp)) {
                float s = size / 256f;
                // まわりの紫の光
                using (var glowPath = new GraphicsPath()) {
                    glowPath.AddEllipse(8 * s, 8 * s, 240 * s, 240 * s);
                    using (var glow = new PathGradientBrush(glowPath)) {
                        glow.CenterColor = Color.FromArgb(190, 190, 110, 255);
                        glow.SurroundColors = new[] { Color.FromArgb(0, 150, 60, 255) };
                        g.FillPath(glow, glowPath);
                    }
                }
                // 本体(前が広い台形)
                var body = new[] {
                    new PointF(74 * s, 40 * s), new PointF(182 * s, 40 * s),
                    new PointF(160 * s, 150 * s), new PointF(96 * s, 150 * s) };
                using (var pen = new Pen(Outline, 16 * s) { LineJoin = LineJoin.Round }) g.DrawPolygon(pen, body);
                using (var b = new LinearGradientBrush(new RectangleF(74 * s, 39 * s, 108 * s, 113 * s), ToothTop, ToothSide, 90f))
                    g.FillPolygon(b, body);
                // 持ち手(後ろに垂れる輪)
                using (var tab = Round(100 * s, 112 * s, 56 * s, 112 * s, 24 * s)) {
                    using (var pen = new Pen(Outline, 28 * s)) g.DrawPath(pen, tab);
                    using (var pen = new Pen(ToothTop, 14 * s)) g.DrawPath(pen, tab);
                }
                // 中央の紫の石
                using (var b = new SolidBrush(Outline)) g.FillEllipse(b, 104 * s, 62 * s, 48 * s, 48 * s);
                using (var b = new SolidBrush(TapeEdge)) g.FillEllipse(b, 112 * s, 70 * s, 32 * s, 32 * s);
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // 点滅用のやわらかい帯(端で0)
    public static void SaveGlow(string path, int w, int h) {
        using (var bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb)) {
            for (int x = 0; x < w; x++) {
                double t = Math.Abs((x + 0.5) / w - 0.5) * 2;
                int a = (int)Math.Round(255 * Math.Max(0, (1 - t * t)) * (1 - t));
                for (int y = 0; y < h; y++) bmp.SetPixel(x, y, Color.FromArgb(a, 255, 255, 255));
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }
}
'@

# 線の長さは約7071(ゲーム単位)。縦2048pxなので歯の間隔 44px ≒ 152ユニット
$sheetWidth = 64
$length = 2048
$pitch = 44
[ZipTex]::SaveSheet((Join-Path $outDir 'NB_ZipExtend.png'), $sheetWidth, $length, 20, $pitch, $true)
[ZipTex]::SaveSheet((Join-Path $outDir 'NB_ZipRemain.png'), $sheetWidth, $length, 20, $pitch, $false)
# かけら1つ = 線の 1/14(≒505ユニット)。縦256px に歯3〜4個 → 閉じた状態の歯の間隔にそろえて 77px
[ZipTex]::SaveHalf((Join-Path $outDir 'NB_ZipHalfL.png'), 64, 256, 76, $true)
[ZipTex]::SaveHalf((Join-Path $outDir 'NB_ZipHalfR.png'), 64, 256, 76, $false)
[ZipTex]::SaveSlider((Join-Path $outDir 'NB_ZipSlider.png'), 256)
[ZipTex]::SaveGlow((Join-Path $outDir 'NB_ZipGlow.png'), 64, 4)
Write-Host 'saved zipper textures'
