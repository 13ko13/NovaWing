# 2ステージ目のボスの死亡エフェクトのテクスチャを作る。実行: powershell -NoProfile -ExecutionPolicy Bypass -File gen_death_tex.ps1 [-OutDir ..\Texture]
# 見た目は扉(BossShutter/tools/gen_zipdoor_tex.ps1)のジッパーと同じ描き方(布・歯・縫い糸の関数はそこからの写し)。
#   DZ_Closed     閉じたジッパー(横長 6000 x 410)。左右の端に止め金具
#   DZ_Mouth      開いた口(6000 x 2000)。レンズ形の闇を内向きの歯と布テープが縁取る。闇は不透明(ボスを隠す)
#   DZ_MouthGlow  口の歯の先の内側の光(白)
#   DZ_Glow       やわらかい丸い光(白)
#   DZ_Streak     吸い込まれる光の筋(白。左が先頭)
#   ※このファイルはBOM付きUTF-8で保存する
param([string]$OutDir = (Join-Path $PSScriptRoot '..\Texture'))
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public delegate bool PixFn(double px, double py, out double r, out double g, out double b, out double a);

public static class Boss2DeathTex {
    static double C01(double v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
    static double Smooth(double e0, double e1, double x) { double t = C01((x - e0) / (e1 - e0)); return t * t * (3 - 2 * t); }
    static Color C(int r, int g, int b) { return Color.FromArgb(255, r, g, b); }
    static Color CA(int a, int r, int g, int b) { return Color.FromArgb(a, r, g, b); }

    // ---- 乱数・ノイズ(period > 0 なら x 方向にその格子数で繰り返す) ----
    static double Hash(int x, int y, int seed) {
        unchecked {
            uint h = (uint)(x * 374761393 + y * 668265263 + seed * 1442695041);
            h = (h ^ (h >> 13)) * 1274126177u;
            h ^= h >> 16;
            return (h & 0xFFFFFF) / 16777215.0;
        }
    }
    static double VNoise(double x, double y, int seed, int period) {
        int xi = (int)Math.Floor(x), yi = (int)Math.Floor(y);
        double fx = x - xi, fy = y - yi;
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        int x0 = xi, x1 = xi + 1;
        if (period > 0) { x0 = ((x0 % period) + period) % period; x1 = ((x1 % period) + period) % period; }
        double a = Hash(x0, yi, seed), b = Hash(x1, yi, seed), c = Hash(x0, yi + 1, seed), d = Hash(x1, yi + 1, seed);
        return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
    }
    static double Noise1(double x, int seed) { return VNoise(x, 0.5, seed, 0); }
    // 雲のようなむら(4オクターブ。オクターブごとに座標を回して、格子のカクつきを目立たなくする)
    static double Fbm(double x, double y, int seed) {
        double sum = 0, amp = 0.5;
        for (int i = 0; i < 4; i++) {
            double rx = x * 0.8 - y * 0.6, ry = x * 0.6 + y * 0.8;
            x = rx * 2.0 + 5.3; y = ry * 2.0 + 1.7;
            sum += amp * VNoise(x * 0.5, y * 0.5, seed + i, 0);
            amp *= 0.5;
        }
        return sum / 0.9375;
    }
    // 闇の色。歯の際(t=0)は黒に近い深い紫、薄くなる所(t=1)ほど鮮やかな紫(灰色のもやに見えないように)。n = むら 0〜1
    static void VoidColor(double t, double n, out double r, out double g, out double b) {
        t = C01(t);
        r = 22 + 70 * t + 18 * n; g = 5 + 20 * t + 6 * n; b = 44 + 112 * t + 30 * n;
    }
    // 闇の濃さ。e = 歯の先から内側への距離(ゲーム単位)
    static double VoidAlpha(double e, double n) {
        if (e < 0) return 0.95;
        return 0.95 * Math.Exp(-e / 105) * (0.78 + 0.5 * (n - 0.5));
    }

    // ---- 1ピクセルずつ塗る(下の色に重ねる) ----
    static void Paint(Bitmap bmp, PixFn f) {
        var rc = new Rectangle(0, 0, bmp.Width, bmp.Height);
        var data = bmp.LockBits(rc, ImageLockMode.ReadWrite, PixelFormat.Format32bppArgb);
        int n = data.Stride * bmp.Height;
        var buf = new byte[n];
        Marshal.Copy(data.Scan0, buf, 0, n);
        for (int y = 0; y < bmp.Height; y++)
            for (int x = 0; x < bmp.Width; x++) {
                double r, g, b, a;
                if (!f(x + 0.5, y + 0.5, out r, out g, out b, out a)) continue;
                a = C01(a);
                if (a <= 0) continue;
                int i = y * data.Stride + x * 4;
                double da = buf[i + 3] / 255.0;
                double oa = a + da * (1 - a);
                double k = da * (1 - a);
                buf[i + 2] = (byte)Math.Round(Math.Min(255, (r * a + buf[i + 2] * k) / oa));
                buf[i + 1] = (byte)Math.Round(Math.Min(255, (g * a + buf[i + 1] * k) / oa));
                buf[i + 0] = (byte)Math.Round(Math.Min(255, (b * a + buf[i + 0] * k) / oa));
                buf[i + 3] = (byte)Math.Round(oa * 255);
            }
        Marshal.Copy(buf, 0, data.Scan0, n);
        bmp.UnlockBits(data);
    }
    static Graphics G(Bitmap bmp) {
        var g = Graphics.FromImage(bmp);
        g.SmoothingMode = SmoothingMode.AntiAlias;
        g.PixelOffsetMode = PixelOffsetMode.HighQuality;
        return g;
    }

    // ---- 布(落ち着いた紫。lum 0=影 0.5=地 1=明るい所) ----
    static void Fabric(double px, double py, double lum, int periodPx, out double r, out double g, out double b) {
        // 0:(20,9,32) 0.5:(58,30,86) 1:(122,82,160)
        double t = C01(lum);
        double br, bg, bb;
        if (t < 0.5) { double u = t / 0.5; br = 20 + 38 * u; bg = 9 + 21 * u; bb = 32 + 54 * u; }
        else { double u = (t - 0.5) / 0.5; br = 58 + 64 * u; bg = 30 + 52 * u; bb = 86 + 74 * u; }
        int ix = (int)px, iy = (int)py;
        if (periodPx > 0) ix = ix % periodPx;
        double twill = 0.5 + 0.5 * Math.Sin((ix + iy) * 2 * Math.PI / 4.0);          // 綾織りの斜めの目
        double grain = Hash(ix, iy, 3) - 0.5;                                          // 細かいむら
        int cell = 11;
        double blotch = VNoise(px / cell, py / cell, 7, periodPx > 0 ? periodPx / cell : 0) - 0.5;  // 大きいむら
        double k = 1 + 0.10 * (twill - 0.5) + 0.10 * grain + 0.12 * blotch;
        r = br * k; g = bg * k; b = bb * k;
    }
    // テープの明るさ。d = 外側の縁からの距離、w = テープの幅(どちらもゲーム単位)
    static double TapeLum(double d, double w) {
        if (d < 14) return 0.78 - 0.25 * Math.Abs(d - 5) / 9;          // 外側の縁の折り返し(丸く明るい)
        double t = (d - 14) / (w - 14);
        double lum = 0.62 - 0.30 * t;                                 // 外側ほど明るく、歯の側ほど暗い
        lum -= 0.25 * Smooth(w - 22, w, d);                           // 歯の付け根の影
        return lum;
    }

    // ---- 歯(原点 = 根元の中心、+y = 先の向き) ----
    static GraphicsPath ToothPath(float w, float l) {
        var p = new GraphicsPath(FillMode.Winding);
        float ws = w * 0.78f;
        p.AddPath(Round(-ws / 2, 0, ws, l * 0.72f, ws * 0.2f), false);   // 軸
        p.AddPath(Round(-w / 2, l * 0.42f, w, l * 0.58f, w * 0.34f), false);  // 頭(広い)
        return p;
    }
    static GraphicsPath Round(float x, float y, float w, float h, float r) {
        var p = new GraphicsPath();
        r = Math.Min(r, Math.Min(w, h) / 2);
        p.AddArc(x, y, r * 2, r * 2, 180, 90);
        p.AddArc(x + w - r * 2, y, r * 2, r * 2, 270, 90);
        p.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0, 90);
        p.AddArc(x, y + h - r * 2, r * 2, r * 2, 90, 90);
        p.CloseFigure();
        return p;
    }
    // (cx,cy)=根元の中心(ピクセル)、angle=先の向き(0 = +y)、W,L=幅と長さ(ゲーム単位)、s=1単位のピクセル数
    static void Tooth(Graphics g, float cx, float cy, float angle, float W, float L, float s) {
        var st = g.Save();
        g.TranslateTransform(cx, cy);
        g.RotateTransform(angle);
        float w = W * s, l = L * s;
        using (var path = ToothPath(w, l)) {
            // テープ・闇に落ちる影(先の向きへ少しずらして2回)
            using (var sh = (GraphicsPath)path.Clone()) {
                var m = new Matrix(); m.Translate(0, 3.0f * s); sh.Transform(m);
                using (var b = new SolidBrush(CA(60, 0, 0, 0))) g.FillPath(b, sh);
                m = new Matrix(); m.Translate(0, 3.0f * s); sh.Transform(m);
                using (var b = new SolidBrush(CA(30, 0, 0, 0))) g.FillPath(b, sh);
            }
            // 縁取り(太い線を先に描いて本体で半分隠す = 外側だけ細く残る)
            using (var pen = new Pen(CA(210, 24, 14, 36), 2.4f)) { pen.LineJoin = LineJoin.Round; g.DrawPath(pen, path); }
            // 本体: 左右に金属の光(真ん中が明るい)
            var rect = new RectangleF(-w / 2 - 1, -1, w + 2, l + 2);
            using (var lg = new LinearGradientBrush(rect, Color.Black, Color.White, 0f)) {
                var cb = new ColorBlend();
                cb.Positions = new float[] { 0f, 0.16f, 0.40f, 0.50f, 0.60f, 0.84f, 1f };
                cb.Colors = new Color[] { C(70, 66, 88), C(138, 134, 160), C(226, 224, 238), C(246, 244, 252), C(226, 224, 238), C(130, 126, 152), C(66, 62, 84) };
                lg.InterpolationColors = cb;
                g.FillPath(lg, path);
            }
            g.SetClip(path, CombineMode.Replace);
            // 根元はテープの影
            using (var lg = new LinearGradientBrush(new RectangleF(-w, 0, 2 * w, l * 0.45f + 1), CA(170, 26, 12, 40), CA(0, 26, 12, 40), 90f))
                g.FillRectangle(lg, -w, 0, 2 * w, l * 0.45f + 1);
            // 先の面取りの影
            using (var lg = new LinearGradientBrush(new RectangleF(-w, l * 0.80f, 2 * w, l * 0.20f + 2), CA(0, 26, 12, 40), CA(120, 26, 12, 40), 90f))
                g.FillRectangle(lg, -w, l * 0.80f, 2 * w, l * 0.20f + 2);
            // 頭のくぼみと、その下の光
            float hy = l * 0.66f;
            using (var b = new SolidBrush(CA(130, 54, 46, 76))) g.FillEllipse(b, -w * 0.22f, hy - l * 0.07f, w * 0.44f, l * 0.14f);
            using (var pen = new Pen(CA(170, 255, 255, 255), Math.Max(1f, 1.1f * s))) g.DrawArc(pen, -w * 0.22f, hy - l * 0.04f, w * 0.44f, l * 0.14f, 25, 130);
            g.ResetClip();
        }
        g.Restore(st);
    }
    // 縫い糸(破線)。y は中心、糸の下に細い影
    static void Stitches(Graphics g, float x0, float x1, float y, float s, bool vertical) {
        float dash = 13 * s, gap = 7 * s, th = Math.Max(1.6f, 2.6f * s);
        using (var shadow = new Pen(CA(140, 12, 5, 20), th)) using (var thread = new Pen(CA(235, 150, 112, 198), th)) {
            shadow.StartCap = thread.StartCap = LineCap.Round;
            shadow.EndCap = thread.EndCap = LineCap.Round;
            for (float t = x0; t < x1; t += dash + gap) {
                float e = Math.Min(t + dash, x1);
                if (vertical) { g.DrawLine(shadow, y + 1.2f * s, t + 1.2f * s, y + 1.2f * s, e + 1.2f * s); g.DrawLine(thread, y, t, y, e); }
                else { g.DrawLine(shadow, t + 1.2f * s, y + 1.2f * s, e + 1.2f * s, y + 1.2f * s); g.DrawLine(thread, t, y, e, y); }
            }
        }
    }

    // ---- 閉じたジッパー(横長。2048 x 140 = 6000 x 410)。上下の布テープと、真ん中で噛み合った金属の歯。左右の端は止め金具 ----
    public static void Closed(string path) {
        int W = 2048, H = 140; float s = W / 6000f; float mid = H / 2f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Abs(py - mid) / s;          // 継ぎ目からの距離
                double e = 200 - d;                          // 外側の縁からの距離
                r = g = b = a = 0;
                if (e < 0) return false;
                double x = px / s;
                double ends = Smooth(0, 30, x) * Smooth(0, 30, 6000 - x);   // 左右の端は透明へ(引き伸ばしても切れない)
                a = ends;
                if (d < 26) { double n = VNoise(px / 6.0, py / 6.0, 41, 0); VoidColor(0, n, out r, out g, out b); return true; }
                double lum = e < 14 ? 0.78 - 0.25 * Math.Abs(e - 5) / 9 : 0.34 + 0.26 * Smooth(26, 190, d);
                lum -= 0.18 * (1 - Smooth(26, 80, d));
                Fabric(px, py, lum, 0, out r, out g, out b);
                return true;
            });
            using (var g = G(bmp)) {
                foreach (float e in new[] { 50f }) { Stitches(g, 40 * s, W - 40 * s, e * s, s, false); Stitches(g, 40 * s, W - 40 * s, H - e * s, s, false); }
                float p = 70f;
                for (int k = 0; k < 84; k++) {
                    float xt = (120 + p * k) * s, xb = (120 + p * (k + 0.5f)) * s;
                    Tooth(g, xt, mid - 40 * s, 0, 44, 62, s);
                    Tooth(g, xb, mid + 40 * s, 180, 44, 62, s);
                }
                // 左右の止め金具
                foreach (float cx in new[] { 70f * s, W - 70f * s }) {
                    using (var stop = Round(cx - 34 * s, mid - 92 * s, 68 * s, 184 * s, 16 * s)) {
                        using (var pen = new Pen(CA(220, 24, 14, 36), 2.4f)) g.DrawPath(pen, stop);
                        using (var lg = new LinearGradientBrush(new RectangleF(cx - 35 * s, mid - 93 * s, 70 * s, 186 * s), Color.Black, Color.White, 0f)) {
                            var cb = new ColorBlend();
                            cb.Positions = new float[] { 0f, 0.3f, 0.5f, 0.7f, 1f };
                            cb.Colors = new Color[] { C(80, 76, 98), C(190, 186, 208), C(244, 242, 252), C(180, 176, 200), C(74, 70, 92) };
                            lg.InterpolationColors = cb;
                            g.FillPath(lg, stop);
                        }
                    }
                }
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }

    // ---- 開いた口(1536 x 512 = 6000 x 2000)。レンズ形の闇を、内側を向いた歯と布テープが縁取る ----
    // 歯の先の線の半分の高さ h(u) = Hv * (1 - u^2)^0.7 (u = -1〜1)。右の先(u=1)は引き手、左の先は止め金具の所
    const double MouthW = 6000, MouthH = 2000, Hv = 790, ToothL = 66, TapeW = 130, Margin = 0.985;
    static double LensH(double x) {
        double u = x / (MouthW / 2 * Margin);
        if (Math.Abs(u) >= 1) return -1;
        return Hv * Math.Pow(1 - u * u, 0.7);
    }
    public static void Mouth(string path, bool glowOnly) {
        int W = 1536, H = 512; float s = W / (float)MouthW; float mid = H / 2f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double x = px / s - MouthW / 2, y = Math.Abs(py - mid) / s;
                double h = LensH(x);
                r = g = b = a = 0;
                double xe = MouthW / 2 * Margin - Math.Abs(x);          // 左右の先からの距離
                double d = (h < 0 ? y : y - h);                          // 歯の先の線からの距離(外向きが+)
                if (glowOnly) {
                    // 歯の先の内側の光(白。ノードの色で紫にする)
                    if (h < 0) return false;
                    double inside = -d;
                    a = 0.9 * Math.Exp(-Math.Pow((inside - 8) / 16, 2)) + (inside > 0 ? 0.35 * Math.Exp(-inside / 120) : 0);
                    a *= Smooth(0, 120, xe);
                    r = g = b = 255;
                    return true;
                }
                if (h < 0 && xe < -40) return false;
                if (d > ToothL + TapeW) return false;
                if (d < ToothL) {
                    // 闇: 歯のまわりは紫に光り、奥ほど黒い。ボスを隠すので不透明
                    double n = Fbm(px / 50.0, py / 30.0, 21);
                    double inside = Math.Max(0, -d);
                    double t = Math.Exp(-inside / 140);
                    r = 8 + 110 * t + 30 * n; g = 2 + 40 * t + 10 * n; b = 20 + 190 * t + 50 * n;
                    // 奥のゆらぎ(楕円の帯がむらでゆがむ)
                    double rr = Math.Sqrt(Math.Pow(x / 3.2, 2) + y * y);
                    double band = 0.5 + 0.5 * Math.Sin(rr / 45.0 + n * 9);
                    double core = 1 - Math.Exp(-inside / 300);
                    r += 22 * band * core; g += 5 * band * core; b += 44 * band * core;
                    a = 1;
                    if (h < 0) a = Smooth(-40, 0, xe);
                    return true;
                }
                double e = ToothL + TapeW - d;                           // テープの外側の縁からの距離
                Fabric(px, py, TapeLum(e, TapeW), 0, out r, out g, out b);
                a = 1;
                if (h < 0) a = Smooth(-40, 0, xe);
                return true;
            });
            if (!glowOnly) {
                using (var g = G(bmp)) {
                    double pitch = 72;
                    for (double x = -MouthW / 2 * Margin + 60; x < MouthW / 2 * Margin - 60; x += pitch) {
                        double h = LensH(x);
                        if (h < 30) continue;
                        double dh = (LensH(x + 1) - LensH(x - 1)) / 2;
                        double L = Math.Sqrt(1 + dh * dh);
                        foreach (int side in new[] { -1, 1 }) {
                            // side=-1 が上の縁(画像の上)。歯は内側(継ぎ目の方)を向く
                            double nx = (side < 0 ? dh : dh) / L, ny = (side < 0 ? 1 : -1) / L;
                            double tipX = x, tipY = side * h;
                            double baseX = tipX - nx * ToothL, baseY = tipY - ny * ToothL;
                            float ang = (float)(side < 0 ? -Math.Atan(dh) * 180 / Math.PI : 180 + Math.Atan(dh) * 180 / Math.PI);
                            Tooth(g, (float)((baseX + MouthW / 2) * s), (float)(mid + baseY * s), ang, 50, (float)ToothL, s);
                        }
                    }
                }
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }

    // ---- やわらかい丸い光(白、256 x 256) ----
    public static void Glow(string path) {
        int S = 256;
        using (var bmp = new Bitmap(S, S, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Sqrt(Math.Pow(px / S - 0.5, 2) + Math.Pow(py / S - 0.5, 2)) * 2;
                a = Math.Exp(-d * d * 9) * 0.85 + Math.Exp(-d * d * 60) * 0.5;
                a *= 1 - Smooth(0.85, 1.0, d);
                r = g = b = 255; return true;
            });
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // ---- 吸い込まれる光の筋(白、256 x 32)。左(-X)が先頭で明るい ----
    public static void Streak(string path) {
        int W = 256, H = 32;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double u = px / W, v = (py / H - 0.5) * 2;
                double len = Math.Pow(1 - u, 1.6) * Smooth(0, 0.06, u);
                double th = 0.18 + 0.5 * (1 - u);
                a = len * Math.Exp(-Math.Pow(v / th, 2) * 2.5) * (1 - Smooth(0.8, 1.0, Math.Abs(v)));
                r = g = b = 255; return true;
            });
            bmp.Save(path, ImageFormat.Png);
        }
    }
}
'@

[Boss2DeathTex]::Closed((Join-Path $OutDir 'DZ_Closed.png'))
[Boss2DeathTex]::Mouth((Join-Path $OutDir 'DZ_Mouth.png'), $false)
[Boss2DeathTex]::Mouth((Join-Path $OutDir 'DZ_MouthGlow.png'), $true)
[Boss2DeathTex]::Glow((Join-Path $OutDir 'DZ_Glow.png'))
[Boss2DeathTex]::Streak((Join-Path $OutDir 'DZ_Streak.png'))
Write-Host "boss2 death textures -> $OutDir"