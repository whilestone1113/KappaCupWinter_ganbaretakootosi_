# 操作説明の「移動」アイコン(走る人 + 上下左右の三角)を作る
#   powershell -ExecutionPolicy Bypass -File Game/SpriteGen/make_move_icon.ps1
# 出力: Game/Assets/sprite/icon_move.DDS (256x256 非圧縮BGRA)
#       Game/SpriteGen/icon_move_preview.png (確認用)
# Python がない環境でも作れるように、PowerShell + System.Drawing(C#)で描いている。
# ※このファイルは UTF-8(BOM付き)で保存すること(BOMがないと日本語がこわれて動かない)
param([string]$outDir = "", [string]$previewDir = "")

$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if ($outDir -eq "") { $outDir = Join-Path $here "..\Assets\sprite" }
if ($previewDir -eq "") { $previewDir = $here }

$src = @"
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

public static class MoveIcon
{
    const int S = 256;

    // 色(操作説明の文字と合わせる: 人 = 白っぽいクリーム色、三角 = 見出しの金色、ふち = 黒)
    static readonly Color CREAM = Color.FromArgb(255, 245, 237, 219);
    static readonly Color GOLD  = Color.FromArgb(255, 255, 209, 102);
    static readonly Color EDGE  = Color.FromArgb(255, 12, 10, 10);
    const float EDGE_W = 9.0f;     // ふちの太さ

    // ---- 走る人 ----
    const float LIMB_W = 18.0f;    // 手足の太さ
    const float TORSO_W = 22.0f;   // 体の太さ
    // 人の絵は下の座標で描いてから、三角にかぶらないよう真ん中へ縮める
    const float FIGURE_SCALE = 0.74f;                    // 縮める大きさ
    static readonly PointF FIGURE_CENTER = new PointF(127, 122);   // 下の座標での、人の絵のまん中
    static readonly PointF HEAD = new PointF(140, 64);   // 頭の中心
    const float HEAD_R = 17.0f;                          // 頭の半径
    static readonly PointF[] TORSO     = { P(134, 92), P(121, 140) };              // 首 → 腰
    static readonly PointF[] ARM_FRONT = { P(132, 100), P(156, 114), P(170, 92) }; // 肩 → ひじ → 手(前に振る)
    static readonly PointF[] ARM_BACK  = { P(132, 100), P(108, 110), P(94, 130) }; // 肩 → ひじ → 手(後ろに振る)
    static readonly PointF[] LEG_FRONT = { P(121, 140), P(148, 158), P(146, 190) };// 腰 → ひざ → 足(前に出す)
    static readonly PointF[] LEG_BACK  = { P(121, 140), P(110, 170), P(84, 180) }; // 腰 → ひざ → 足(後ろにける)

    // ---- 上下左右の三角 ----
    const float ARROW_DIST = 106.0f;   // 真ん中から三角の先までのきょり
    const float ARROW_LEN = 28.0f;     // 三角の長さ
    const float ARROW_HALF = 24.0f;    // 三角の幅の半分

    static PointF P(float x, float y) { return new PointF(x, y); }

    static Pen RoundPen(Color c, float w)
    {
        Pen p = new Pen(c, w);
        p.StartCap = LineCap.Round; p.EndCap = LineCap.Round; p.LineJoin = LineJoin.Round;
        return p;
    }

    static void DrawFigure(Graphics g, Color c, float extra)
    {
        using (Pen limb = RoundPen(c, LIMB_W + extra))
        using (Pen body = RoundPen(c, TORSO_W + extra))
        using (Brush b = new SolidBrush(c))
        {
            // 画像のまん中に、縮めて置く
            GraphicsState state = g.Save();
            g.TranslateTransform(S * 0.5f, S * 0.5f + 2.0f);
            g.ScaleTransform(FIGURE_SCALE, FIGURE_SCALE);
            g.TranslateTransform(-FIGURE_CENTER.X, -FIGURE_CENTER.Y);
            // 後ろの手足 → 体 → 前の手足 の順(重なりが自然になるように)
            g.DrawLines(limb, ARM_BACK);
            g.DrawLines(limb, LEG_BACK);
            g.DrawLines(body, TORSO);
            g.DrawLines(limb, LEG_FRONT);
            g.DrawLines(limb, ARM_FRONT);
            float r = HEAD_R + extra * 0.5f;
            g.FillEllipse(b, HEAD.X - r, HEAD.Y - r, r * 2, r * 2);
            g.Restore(state);
        }
    }

    static PointF[] Arrow(float dx, float dy)
    {
        float c = S * 0.5f;
        PointF tip = P(c + dx * ARROW_DIST, c + dy * ARROW_DIST);
        float bx = c + dx * (ARROW_DIST - ARROW_LEN), by = c + dy * (ARROW_DIST - ARROW_LEN);
        float px = -dy, py = dx;   // 幅の向き(進む向きに直角)
        return new PointF[] { tip, P(bx + px * ARROW_HALF, by + py * ARROW_HALF), P(bx - px * ARROW_HALF, by - py * ARROW_HALF) };
    }

    static void DrawArrows(Graphics g, Color c, float extra)
    {
        float[,] dirs = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
        using (Pen pen = RoundPen(c, 6.0f + extra))   // 角を丸めるための線
        using (Brush b = new SolidBrush(c))
        {
            for (int i = 0; i < 4; i++)
            {
                PointF[] pts = Arrow(dirs[i, 0], dirs[i, 1]);
                g.FillPolygon(b, pts);
                g.DrawPolygon(pen, pts);
            }
        }
    }

    public static void Make(string ddsPath, string pngPath)
    {
        using (Bitmap bmp = new Bitmap(S, S, PixelFormat.Format32bppArgb))
        {
            using (Graphics g = Graphics.FromImage(bmp))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                g.Clear(Color.FromArgb(0, 0, 0, 0));
                // ふち(黒) → 中身 の順に描く
                DrawArrows(g, EDGE, EDGE_W * 2);
                DrawFigure(g, EDGE, EDGE_W * 2 / FIGURE_SCALE);   // 縮めても、ふちの太さは三角とそろえる
                DrawArrows(g, GOLD, 0);
                DrawFigure(g, CREAM, 0);
            }
            bmp.Save(pngPath, ImageFormat.Png);

            // ピクセル(メモリ上は B,G,R,A の順)
            BitmapData data = bmp.LockBits(new Rectangle(0, 0, S, S), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            byte[] pixels = new byte[S * S * 4];
            System.Runtime.InteropServices.Marshal.Copy(data.Scan0, pixels, 0, pixels.Length);
            bmp.UnlockBits(data);

            // DDS(非圧縮 BGRA、ミップマップなし)
            using (BinaryWriter w = new BinaryWriter(File.Create(ddsPath)))
            {
                w.Write(new byte[] { (byte)'D', (byte)'D', (byte)'S', (byte)' ' });
                w.Write(124u);                                  // ヘッダの大きさ
                w.Write(0x1u | 0x2u | 0x4u | 0x8u | 0x1000u);   // CAPS|HEIGHT|WIDTH|PITCH|PIXELFORMAT
                w.Write((uint)S); w.Write((uint)S);             // 高さ, 幅
                w.Write((uint)(S * 4));                         // 1行のバイト数
                w.Write(0u); w.Write(1u);                       // 深さ, ミップマップの数
                for (int i = 0; i < 11; i++) w.Write(0u);       // 予約
                w.Write(32u); w.Write(0x41u);                   // ピクセルフォーマット: 大きさ, RGB|ALPHAPIXELS
                w.Write(0u); w.Write(32u);
                w.Write(0x00FF0000u); w.Write(0x0000FF00u); w.Write(0x000000FFu); w.Write(0xFF000000u);
                w.Write(0x1000u);                               // TEXTURE
                for (int i = 0; i < 4; i++) w.Write(0u);
                w.Write(pixels);
            }
        }
    }
}
"@
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing

New-Item -ItemType Directory -Force $outDir | Out-Null
$dds = Join-Path (Resolve-Path $outDir) "icon_move.DDS"
$png = Join-Path (Resolve-Path $previewDir) "icon_move_preview.png"
[MoveIcon]::Make($dds, $png)
Write-Output ("-> " + $dds)
