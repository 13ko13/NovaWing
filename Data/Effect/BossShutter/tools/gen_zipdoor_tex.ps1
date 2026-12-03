# ボスの扉(ジッパー版)のテクスチャを作る。実行: powershell -NoProfile -ExecutionPolicy Bypass -File gen_zipdoor_tex.ps1 [-OutDir ..\Texture]
# 色はテクスチャに持たせる(ノードは白)。光(Line/Glow/Wisp/Flash)だけ白で作り、ノードの色で着色する。
# 扉は「左半分」を描き、親(Mirror)の180度回転で右半分を作る。目安の大きさ W=3600, H=1000(ゲーム単位)で設計する。
# 180度回すと光の向きも逆さになるので、陰影は「外側の縁/内側(歯の先)」を基準にし、左右は対称にしてある。
#
# 第3版(12/3、ユーザー「なんかおもちゃっぽく見える」→「2Dのまま描き直す」「縁から紫の闇がにじむ」):
#   平らな塗りと太い黒い縁取り・丸い粒の歯・蛍光の緑をやめた。歯は頭の広い金属の歯(左右に金属の光、根元はテープの影、
#   先は面取りの影、頭にくぼみ)を間隔を詰めて並べ、テープに影を落とす。テープは落ち着いた紫に綾織りの目とむら、縫い糸に影。
#   開いている所は歯の内側から紫の闇がにじみ、紫の放電がゆらぐ(ムービーの裂け目)。根拠: 桜井『素材を描かず、光を描く』
#   『タッチを合わせる』、『モヤっとさせるな』(加算に頼らず暗い色を混ぜる)。
#   ZD_Frame     左半分の枠: 上下の布テープと、内側を向いた金属の歯(歯の先は縁から180)
#   ZD_Void      左半分の枠の内側の闇(紫がかった黒。歯の先から内側へ薄れる)
#   ZD_WispTop / ZD_WispBottom  闇の中の紫の放電(白。4コマ。上の縁用/下の縁用。歯の先から内側へ450)
#   ZD_EdgeLine  歯の先の細い光の線(白。開いている間は紫、震えるとオレンジ)
#   ZD_Column    引き手の縦の列(320x1000)。左がテープ、歯は右(開いている側)を向き、歯の先が中心。右に闇
#   ZD_Slider    引き手(420x420)。右(+X)が進む向き。前の縁は中心から +184
#   ZD_Seg       閉じた壁の1枚(200x1000)。布と縫い目、真ん中に噛み合った金属の歯。横に並べてつながる
#   ZD_SegGlow   閉じた壁の継ぎ目の光(白)
#   ZD_WallFlash 叩きつけで壁全体が光る(白。左半分)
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

public static class ZipDoorTex {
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

    const float Tape = 130f, ToothBase = 114f, ToothLen = 66f, ToothW = 54f, Pitch = 72f;   // 枠(歯の先 = 180)

    // ---- 左半分の枠 (2048 x 1136 = 1800 x 1000) ----
    public static void Frame(string path) {
        int W = 2048, H = 1136; float s = W / 1800f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Min(py, H - py) / s;
                r = g = b = a = 0;
                if (d > Tape) return false;
                Fabric(px, py, TapeLum(d, Tape), 0, out r, out g, out b);
                a = 1; return true;
            });
            using (var g = G(bmp)) {
                foreach (float d in new[] { 40f, 74f }) { Stitches(g, 0, W, d * s, s, false); Stitches(g, 0, W, H - d * s, s, false); }
                using (var pen = new Pen(CA(150, 14, 6, 24), 1.6f)) { g.DrawLine(pen, 0, 14 * s, W, 14 * s); g.DrawLine(pen, 0, H - 14 * s, W, H - 14 * s); }
                using (var pen = new Pen(CA(120, 190, 150, 235), 1.4f)) { g.DrawLine(pen, 0, 4 * s, W, 4 * s); g.DrawLine(pen, 0, H - 4 * s, W, H - 4 * s); }
                for (int k = 0; k < 25; k++) {
                    float cx = (36 + Pitch * k) * s;
                    Tooth(g, cx, ToothBase * s, 0, ToothW, ToothLen, s);
                    Tooth(g, cx, H - ToothBase * s, 180, ToothW, ToothLen, s);
                }
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // ---- 枠の内側の闇(左半分 512 x 284)。紫がかった黒、歯の先から内側へ薄れる ----
    public static void Void(string path) {
        int W = 512, H = 284; float s = W / 1800f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Min(py, H - py) / s;
                double tip = ToothBase + ToothLen;
                double n = Fbm(px / 40.0, py / 24.0, 21);
                n += (0.5 - n) * Smooth(0.9, 1.0, px / W);     // 右の端(扉の真ん中)は、むらをなくして右半分とつなぐ
                a = VoidAlpha(d - tip, n);
                VoidColor((d - tip) / 160, n, out r, out g, out b);
                return true;
            });
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // ---- 闇の中の放電(4コマ。1コマ 512 x 128 = 1800 x 450)。y=0 が歯の先、下へ(内側へ)。flip で上下を反転 ----
    public static void Wisp(string path, bool flip) {
        int CW = 512, CH = 128, F = 4; float s = CW / 1800f;
        using (var bmp = new Bitmap(CW * F, CH, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                int f = (int)(px / CW);
                double lx = (px - f * CW) / s;                       // ゲーム単位
                double ly = (flip ? (CH - py) : py) / s;
                double acc = 0;
                for (int i = 0; i < 3; i++) {
                    int seed = 100 + f * 10 + i;
                    double yc = 30 + 70 * i + 110 * (Noise1(lx / 260.0, seed) - 0.5) + 30 * (Noise1(lx / 60.0, seed + 50) - 0.5);
                    double th = 4 + 5 * Noise1(lx / 120.0, seed + 70);
                    double env = Smooth(0.42, 0.62, Noise1(lx / 330.0, seed + 90));
                    acc += env * Math.Exp(-Math.Pow((ly - yc) / th, 2)) * (0.6 + 0.4 * Noise1(lx / 25.0, seed + 30));
                }
                double haze = 0.22 * Math.Exp(-ly / 110) * VNoise(lx / 90.0, ly / 60.0, 300 + f, 0);
                a = C01(acc * Math.Exp(-ly / 280) + haze);
                r = g = b = 255;
                return true;
            });
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // ---- 歯の先の細い光の線(白、左半分 512 x 284) ----
    public static void EdgeLine(string path) {
        int W = 512, H = 284; float s = W / 1800f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Min(py, H - py) / s;
                double tip = ToothBase + ToothLen;
                a = 0.85 * Math.Exp(-Math.Pow((d - tip + 4) / 9, 2)) + (d > tip - 6 ? 0.30 * Math.Exp(-(d - tip + 6) / 45) : 0);
                r = g = b = 255;
                return true;
            });
            bmp.Save(path, ImageFormat.Png);
        }
    }

    // ---- 縦の列(352 x 1100 = 320 x 1000)。テープ 0〜92、歯の根元 88・先 160(= 中心)、160 から右に闇 ----
    public static void Column(string path) {
        int W = 352, H = 1100; float s = W / 320f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double x = px / s;
                r = g = b = a = 0;
                if (x <= 92) {
                    Fabric(px, py, TapeLum(x, 92), 0, out r, out g, out b);
                    a = 1; return true;
                }
                double n = Fbm(px / 30.0, py / 50.0, 31);
                a = VoidAlpha((x - 160) * 1.5, n) * (1 - Smooth(300, 320, x));
                VoidColor((x - 160) / 110, n, out r, out g, out b);
                return true;
            });
            using (var g = G(bmp)) {
                Stitches(g, 0, H, 36 * s, s, true);
                Stitches(g, 0, H, 62 * s, s, true);
                using (var pen = new Pen(CA(150, 14, 6, 24), 1.6f)) g.DrawLine(pen, 14 * s, 0, 14 * s, H);
                using (var pen = new Pen(CA(120, 190, 150, 235), 1.4f)) g.DrawLine(pen, 4 * s, 0, 4 * s, H);
                for (int k = 0; k < 14; k++) Tooth(g, 88 * s, (36 + Pitch * k) * s, -90, ToothW, 72, s);
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }

    // ---- 引き手(512 x 512 = 420 x 420)。右(+X)が進む向き。前の縁は x=480px ----
    public static void Slider(string path) {
        int S = 512;
        using (var bmp = new Bitmap(S, S, PixelFormat.Format32bppArgb)) {
            using (var g = G(bmp)) {
                float cy = 256;
                // 影(下へ少し)
                var bodyPts = new[] { new PointF(480, cy - 124), new PointF(480, cy + 124), new PointF(262, cy + 74), new PointF(262, cy - 74) };
                using (var sh = new GraphicsPath()) {
                    sh.AddPolygon(bodyPts);
                    var m = new Matrix(); m.Translate(4, 7); sh.Transform(m);
                    using (var b = new SolidBrush(CA(80, 0, 0, 0))) g.FillPath(b, sh);
                }
                // 持ち手: 本体につながる輪と、後ろへ伸びる板(紫の溝が光る)
                using (var ring = Round(196, cy - 34, 96, 68, 30)) {
                    using (var pen = new Pen(CA(230, 24, 14, 36), 26)) g.DrawPath(pen, ring);
                    using (var pen = new Pen(C(150, 146, 170), 18)) g.DrawPath(pen, ring);
                    using (var pen = new Pen(C(226, 224, 238), 6)) g.DrawPath(pen, ring);
                }
                using (var tab = Round(34, cy - 40, 180, 80, 36)) {
                    using (var pen = new Pen(CA(230, 24, 14, 36), 5)) g.DrawPath(pen, tab);
                    using (var lg = new LinearGradientBrush(new RectangleF(34, cy - 41, 180, 82), Color.Black, Color.White, 90f)) {
                        var cb = new ColorBlend();
                        cb.Positions = new float[] { 0f, 0.2f, 0.45f, 0.55f, 0.8f, 1f };
                        cb.Colors = new Color[] { C(80, 76, 98), C(170, 166, 188), C(238, 236, 246), C(222, 220, 236), C(150, 146, 170), C(76, 72, 94) };
                        lg.InterpolationColors = cb;
                        g.FillPath(lg, tab);
                    }
                }
                using (var groove = Round(58, cy - 9, 130, 18, 9)) {
                    using (var b = new SolidBrush(C(36, 14, 60))) g.FillPath(b, groove);
                }
                using (var inlay = Round(64, cy - 5, 118, 10, 5)) {
                    using (var b = new SolidBrush(C(196, 130, 255))) g.FillPath(b, inlay);
                }
                // 本体(前が広い台形)。面取り: 外側の台形 → 内側の面
                using (var pen = new Pen(CA(230, 24, 14, 36), 5)) { pen.LineJoin = LineJoin.Round; g.DrawPolygon(pen, bodyPts); }
                using (var lg = new LinearGradientBrush(new RectangleF(250, cy - 130, 240, 260), Color.Black, Color.White, 90f)) {
                    var cb = new ColorBlend();
                    cb.Positions = new float[] { 0f, 0.15f, 0.5f, 0.85f, 1f };
                    cb.Colors = new Color[] { C(96, 92, 116), C(176, 172, 194), C(206, 204, 222), C(150, 146, 170), C(84, 80, 104) };
                    lg.InterpolationColors = cb;
                    g.FillPolygon(lg, bodyPts);
                }
                var face = new[] { new PointF(462, cy - 100), new PointF(462, cy + 100), new PointF(280, cy + 56), new PointF(280, cy - 56) };
                using (var lg = new LinearGradientBrush(new RectangleF(270, cy - 110, 200, 220), Color.Black, Color.White, 0f)) {
                    var cb = new ColorBlend();
                    cb.Positions = new float[] { 0f, 0.5f, 1f };
                    cb.Colors = new Color[] { C(150, 146, 172), C(214, 212, 230), C(238, 236, 248) };
                    lg.InterpolationColors = cb;
                    g.FillPolygon(lg, face);
                }
                using (var pen = new Pen(CA(120, 60, 52, 84), 2)) g.DrawPolygon(pen, face);
                // 真ん中の稜線(明るい線)
                using (var pen = new Pen(CA(200, 255, 255, 255), 3)) g.DrawLine(pen, 290, cy - 2, 452, cy - 2);
                using (var pen = new Pen(CA(110, 70, 62, 96), 2)) g.DrawLine(pen, 290, cy + 3, 452, cy + 3);
                // 前の口(歯が入る所)
                using (var b = new SolidBrush(C(26, 10, 44))) g.FillRectangle(b, 468, cy - 70, 12, 140);
                // 鋲
                foreach (float yy in new[] { cy - 48f, cy + 48f }) {
                    using (var b = new SolidBrush(C(70, 66, 90))) g.FillEllipse(b, 296, yy - 9, 18, 18);
                    using (var b = new SolidBrush(C(230, 228, 242))) g.FillEllipse(b, 299, yy - 7, 9, 8);
                }
                // 光る石(まわりに紫のにじみ)
                using (var halo = new GraphicsPath()) {
                    halo.AddEllipse(330, cy - 52, 104, 104);
                    using (var pb = new PathGradientBrush(halo)) {
                        pb.CenterColor = CA(170, 200, 130, 255);
                        pb.SurroundColors = new[] { CA(0, 160, 80, 255) };
                        g.FillPath(pb, halo);
                    }
                }
                using (var b = new SolidBrush(C(30, 12, 50))) g.FillEllipse(b, 354, cy - 28, 56, 56);
                using (var gem = new GraphicsPath()) {
                    gem.AddEllipse(359, cy - 23, 46, 46);
                    using (var pb = new PathGradientBrush(gem)) {
                        pb.CenterPoint = new PointF(376, cy - 8);
                        pb.CenterColor = C(250, 230, 255);
                        pb.SurroundColors = new[] { C(140, 60, 230) };
                        g.FillPath(pb, gem);
                    }
                }
                using (var b = new SolidBrush(CA(230, 255, 255, 255))) g.FillEllipse(b, 368, cy - 17, 11, 9);
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }

    // ---- 閉じた壁の1枚(220 x 1100 = 200 x 1000)。横に並べてつながる ----
    public static void Seg(string path) {
        int W = 220, H = 1100; float s = W / 200f; float mid = H / 2f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Abs(py - mid) / s;          // 継ぎ目からの距離
                double e = 500 - d;                          // 外側の縁からの距離
                a = 1;
                if (d < 34) { double n = VNoise(px / 10.0, py / 10.0, 41, W / 10); VoidColor(0, n, out r, out g, out b); return true; }
                double lum = e < 14 ? 0.78 - 0.25 * Math.Abs(e - 5) / 9 : 0.30 + 0.30 * Smooth(34, 470, d);
                lum -= 0.18 * (1 - Smooth(34, 110, d));      // 継ぎ目のまわりの影
                Fabric(px, py, lum, W, out r, out g, out b);
                return true;
            });
            using (var g = G(bmp)) {
                foreach (float e in new[] { 80f, 170f, 260f }) { Stitches(g, 0, W, e * s, s, false); Stitches(g, 0, W, H - e * s, s, false); }
                using (var pen = new Pen(CA(150, 14, 6, 24), 1.6f)) { g.DrawLine(pen, 0, 14 * s, W, 14 * s); g.DrawLine(pen, 0, H - 14 * s, W, H - 14 * s); }
                using (var pen = new Pen(CA(120, 190, 150, 235), 1.4f)) { g.DrawLine(pen, 0, 4 * s, W, 4 * s); g.DrawLine(pen, 0, H - 4 * s, W, H - 4 * s); }
                float p = 200f / 3f;
                for (int wrap = -1; wrap <= 1; wrap++)
                    for (int k = 0; k < 3; k++) {
                        float xt = (p * (k + 0.25f) + 200 * wrap) * s;
                        float xb = (p * (k + 0.75f) + 200 * wrap) * s;
                        Tooth(g, xt, mid - 44 * s, 0, 40, 64, s);
                        Tooth(g, xb, mid + 44 * s, 180, 40, 64, s);
                    }
            }
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // 閉じた壁の継ぎ目の光(白)。継ぎ目の溝の上下の縁が線で光り、まわりへ少しにじむ。上下の縁も少し
    public static void SegGlow(string path) {
        int W = 64, H = 320;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Abs(py / H - 0.5) * 1000;
                a = 0.8 * Math.Exp(-Math.Pow((d - 38) / 9, 2)) + (d > 32 ? 0.25 * Math.Exp(-(d - 32) / 120) : 0) + 0.2 * Math.Exp(-Math.Pow((500 - d) / 12, 2));
                r = g = b = 255; return true;
            });
            bmp.Save(path, ImageFormat.Png);
        }
    }
    // 叩きつけで壁全体が光る(白、左半分 512 x 284 = 1800 x 1000)。縁・縫い目・継ぎ目
    public static void WallFlash(string path) {
        int W = 512, H = 284; float s = W / 1800f;
        using (var bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            Paint(bmp, (double px, double py, out double r, out double g, out double b, out double a) => {
                double d = Math.Abs(py - H / 2.0) / s, e = 500 - d;
                a = 0.12 + 0.9 * Math.Exp(-Math.Pow(e / 8, 2)) + 0.85 * Math.Exp(-Math.Pow(d / 40, 2));
                foreach (double st in new[] { 80.0, 170.0, 260.0 })
                    if (Math.Abs(e - st) < 3 && ((int)(px / 5) % 2 == 0)) a += 0.6;
                r = g = b = 255; return true;
            });
            bmp.Save(path, ImageFormat.Png);
        }
    }
}
'@

[ZipDoorTex]::Frame((Join-Path $OutDir 'ZD_Frame.png'))
[ZipDoorTex]::Void((Join-Path $OutDir 'ZD_Void.png'))
[ZipDoorTex]::Wisp((Join-Path $OutDir 'ZD_WispTop.png'), $false)
[ZipDoorTex]::Wisp((Join-Path $OutDir 'ZD_WispBottom.png'), $true)
[ZipDoorTex]::EdgeLine((Join-Path $OutDir 'ZD_EdgeLine.png'))
[ZipDoorTex]::Column((Join-Path $OutDir 'ZD_Column.png'))
[ZipDoorTex]::Slider((Join-Path $OutDir 'ZD_Slider.png'))
[ZipDoorTex]::Seg((Join-Path $OutDir 'ZD_Seg.png'))
[ZipDoorTex]::SegGlow((Join-Path $OutDir 'ZD_SegGlow.png'))
[ZipDoorTex]::WallFlash((Join-Path $OutDir 'ZD_WallFlash.png'))
Write-Host "zipper door textures -> $OutDir"
