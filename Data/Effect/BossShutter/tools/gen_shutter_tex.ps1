# ボスの扉の光の素材(火花・一様な面・縦の光・衝撃の輪)を作る。実行: powershell -NoProfile -ExecutionPolicy Bypass -File gen_shutter_tex.ps1
# 出力先: ../Texture/ 。色はすべて白(ノードの色で着色)、形は alpha だけで持つ。
# 12/3 扉をジッパーにしたので、電子シャッターの枠・板の素材(SH_Frame / SH_FrameDark / SH_Slats)は消した。
#   ジッパーの素材は gen_zipdoor_tex.ps1(ZD_*)。ここで作るものは扉の火花と叩きつけ(ShutterSlam)で使う。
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
    // 縦の光(叩きつけで寝かせて継ぎ目の閃光・外へ走る光に使う)。横=太さ方向の断面、端で 0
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

[ShutterTex]::Edge((Join-Path $outDir 'SH_Edge.png'))
[ShutterTex]::Spark((Join-Path $outDir 'SH_Spark.png'))
[ShutterTex]::Flat((Join-Path $outDir 'SH_Flat.png'))
[ShutterTex]::Ring((Join-Path $outDir 'SH_Ring.png'))
Write-Host "textures -> $outDir"
