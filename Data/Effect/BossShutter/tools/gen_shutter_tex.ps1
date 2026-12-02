# ボスの扉(電子シャッター)のテクスチャを作る。実行: powershell -NoProfile -ExecutionPolicy Bypass -File gen_shutter_tex.ps1
# 出力先: ../Texture/ 。色はすべて白(ノードの色で着色)、形は alpha だけで持つ。
# 扉は「左半分」を1枚の板で描き、親(Mirror)の180度回転で右半分を作る。
#   SH_Frame / SH_FrameDark は、扉の左半分(幅W/2×高さH)に引き伸ばす前提。U=0 が外側(左の縁)、U=1 が扉の中心。
#   距離は目安の大きさ(W=3600, H=1000 のゲーム単位)で測る。
Add-Type -AssemblyName System.Drawing
$outDir = Join-Path $PSScriptRoot '..\Texture'
New-Item -ItemType Directory -Force $outDir | Out-Null
$outDir = (Resolve-Path $outDir).Path

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
public static class ShutterTex {
    static double C01(double v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
    static double Smooth(double e0, double e1, double x) { double t = C01((x - e0) / (e1 - e0)); return t * t * (3 - 2 * t); }
    static void Save(string path, int w, int h, Func<double, double, double> f) {
        var bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                double a = C01(f((x + 0.5) / w, (y + 0.5) / h));
                bmp.SetPixel(x, y, Color.FromArgb((int)Math.Round(a * 255), 255, 255, 255));
            }
        bmp.Save(path, ImageFormat.Png);
        bmp.Dispose();
    }
    const double HalfW = 1800, H = 1000;

    // 光の枠(左半分): 縦の柱(左の縁) + 上下の細い線 + 角の金具 + 柱の内側の二重線と、たたまれたシャッターの薄い面
    public static void Frame(string path) {
        Save(path, 256, 128, (u, v) => {
            double dx = u * HalfW;                    // 左の縁からの距離
            double dy = Math.Min(v, 1 - v) * H;       // 上下の縁からの距離
            double pillar = 1 - Smooth(18, 40, dx);
            double pillarGlow = 0.42 * Math.Exp(-dx / 70);
            double inner = 0.7 * Math.Exp(-Math.Pow((dx - 68) / 9, 2));
            // たたまれた板(柱の内側 85〜170): 横の細いすじ(高さ方向に 8 本/扉)
            double fold = 0;
            if (dx > 80 && dx < 180) {
                double p = (v * 8) % 1.0;
                fold = 0.20 * (1 - Smooth(80, 180, dx) * 0.6) * (p < 0.12 ? 1 : 0.35);
            }
            double edge = 1 - Smooth(12, 26, dy);
            double edgeGlow = 0.30 * Math.Exp(-dy / 40);
            // 角の金具: 角から 260 までは上下の線を太く、柱を明るく
            double bracket = 0;
            if (dx < 260 && dy < 60) bracket = 0.8 * (1 - Smooth(26, 52, dy)) * (1 - Smooth(220, 260, dx));
            if (dy < 260 && dx < 70) bracket = Math.Max(bracket, 0.8 * (1 - Smooth(40, 70, dx)) * (1 - Smooth(220, 260, dy)));
            return pillar + pillarGlow + inner + fold + edge + edgeGlow + bracket;
        });
    }
    // 枠の後ろの暗い層(通常ブレンド)。柱と上下の線の帯だけ。中央は透明(通れる)
    public static void FrameDark(string path) {
        Save(path, 128, 64, (u, v) => {
            double dx = u * HalfW, dy = Math.Min(v, 1 - v) * H;
            double a = Math.Max(1 - Smooth(110, 230, dx), 0.85 * (1 - Smooth(40, 95, dy)));
            return a;
        });
    }
    // 板の格子: 横のスラット(高さ方向に 8 枚)。横に引き伸ばされても形が崩れないよう、横の線を主にする。
    // U=1 側(内側=閉まる方向の先)ほど明るい。
    public static void Slats(string path) {
        Save(path, 64, 128, (u, v) => {
            double p = (v * 8) % 1.0;
            double a;
            if (p < 0.07) a = 1.0;            // スラットの上の光る線
            else if (p < 0.80) a = 0.16 + 0.10 * Math.Exp(-(p - 0.07) / 0.12);  // スラットの面(光る線の下ほど明るい)
            else a = 0.06;                    // すき間
            return a * (0.55 + 0.45 * u);
        });
    }
    // 板の先(閉まると中央の継ぎ目になる)の縦の光。横=太さ方向の断面、端で 0
    public static void Edge(string path) {
        Save(path, 32, 64, (u, v) => {
            double t = Math.Abs(u - 0.5) * 2;
            return (Math.Exp(-Math.Pow(t / 0.28, 2)) + 0.35 * Math.Exp(-t / 0.35)) * (1 - Smooth(0.8, 1.0, t));
        });
    }
    // 火花: 4本の光条 + 芯。端で 0
    public static void Spark(string path) {
        Save(path, 64, 64, (u, v) => {
            double x = (u - 0.5) * 2, y = (v - 0.5) * 2;
            double r = Math.Sqrt(x * x + y * y);
            double ax = Math.Abs(x), ay = Math.Abs(y);
            double star = Math.Exp(-ax * 3.5) * Math.Exp(-ay * 22) + Math.Exp(-ay * 3.5) * Math.Exp(-ax * 22);
            return (Math.Exp(-14 * r * r) + 0.8 * star) * (1 - Smooth(0.75, 1.0, r));
        });
    }
    // 一様な面(板の暗い層)
    public static void Flat(string path) { Save(path, 8, 8, (u, v) => 1.0); }
    // 叩きつけの衝撃の輪: 半径0.42の細い輪 + 内側へのにじみ。端で 0
    public static void Ring(string path) {
        Save(path, 256, 256, (u, v) => {
            double x = (u - 0.5) * 2, y = (v - 0.5) * 2;
            double r = Math.Sqrt(x * x + y * y);
            double ring = Math.Exp(-Math.Pow((r - 0.84) / 0.045, 2));
            double inner = 0.35 * Math.Exp(-Math.Pow((r - 0.84) / 0.18, 2)) * (r < 0.84 ? 1 : 0);
            return (ring + inner) * (1 - Smooth(0.94, 1.0, r));
        });
    }
}
'@

[ShutterTex]::Frame((Join-Path $outDir 'SH_Frame.png'))
[ShutterTex]::FrameDark((Join-Path $outDir 'SH_FrameDark.png'))
[ShutterTex]::Slats((Join-Path $outDir 'SH_Slats.png'))
[ShutterTex]::Edge((Join-Path $outDir 'SH_Edge.png'))
[ShutterTex]::Spark((Join-Path $outDir 'SH_Spark.png'))
[ShutterTex]::Flat((Join-Path $outDir 'SH_Flat.png'))
[ShutterTex]::Ring((Join-Path $outDir 'SH_Ring.png'))
Write-Host "textures -> $outDir"
