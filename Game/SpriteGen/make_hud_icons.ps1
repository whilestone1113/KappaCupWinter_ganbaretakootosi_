# 画面右下の HUD アイコンを作る
#   powershell -ExecutionPolicy Bypass -File Game/SpriteGen/make_hud_icons.ps1
# 出力: Game/Assets/sprite/icon_defeat.DDS  撃破数(黄色い丸に、凧が墜落する絵)  256x256
#       Game/Assets/sprite/icon_ads.DDS     覗く(のぞき目のマーク + 「覗く」「右クリック・R3」) 320x336
#       Game/SpriteGen/icon_defeat_preview.png, icon_ads_preview.png (確認用)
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
using System.Drawing.Text;

public static class HudIcons
{
    // 色(操作説明・移動アイコンと合わせる)
    static readonly Color ORANGE = Color.FromArgb(255, 255, 128, 38);      // 撃墜数のアイコン(数の色も Player.cpp で合わせる)
    static readonly Color CREAM = Color.FromArgb(255, 245, 237, 219);
    static readonly Color GOLD  = Color.FromArgb(255, 255, 209, 102);
    static readonly Color EDGE  = Color.FromArgb(255, 12, 10, 10);
    static readonly Color KITE_RED = Color.FromArgb(255, 214, 52, 40);
    static readonly Color KITE_BLUE = Color.FromArgb(255, 40, 90, 190);

    static PointF P(float x, float y) { return new PointF(x, y); }

    static Pen RoundPen(Color c, float w)
    {
        Pen p = new Pen(c, w);
        p.StartCap = LineCap.Round; p.EndCap = LineCap.Round; p.LineJoin = LineJoin.Round;
        return p;
    }

    static Graphics Begin(Bitmap bmp)
    {
        Graphics g = Graphics.FromImage(bmp);
        g.SmoothingMode = SmoothingMode.AntiAlias;
        g.PixelOffsetMode = PixelOffsetMode.HighQuality;
        g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
        g.Clear(Color.FromArgb(0, 0, 0, 0));
        return g;
    }

    // ---------------------------------------------------------------
    // 撃破数: 黄色い丸の中で、凧が頭から落ちていく
    // ---------------------------------------------------------------
    public static void MakeDefeat(string ddsPath, string pngPath)
    {
        const int S = 256;
        using (Bitmap bmp = new Bitmap(S, S, PixelFormat.Format32bppArgb))
        {
            using (Graphics g = Begin(bmp))
            {
                const float C = S / 2f, R = 112;
                // 丸い枠(覗くアイコンと同じ作り)。中はうすい黒 → 黒いふち → オレンジの輪
                g.FillEllipse(new SolidBrush(Color.FromArgb(110, 0, 0, 0)), C - R, C - R, R * 2, R * 2);
                using (Pen edge = new Pen(EDGE, 14)) { g.DrawEllipse(edge, C - R, C - R, R * 2, R * 2); }
                using (Pen ring = new Pen(ORANGE, 6)) { g.DrawEllipse(ring, C - R, C - R, R * 2, R * 2); }

                // しっぽ2本(凧が落ちていくので、上へなびく)
                PointF[][] tails = {
                    new PointF[] { P(86, 140), P(86, 112), P(102, 92), P(104, 62) },
                    new PointF[] { P(132, 136), P(146, 122), P(146, 96), P(156, 80) },
                };
                foreach (PointF[] t in tails)
                {
                    using (Pen edge = RoundPen(EDGE, 18)) { g.DrawCurve(edge, t); }
                    using (Pen line = RoundPen(ORANGE, 9)) { g.DrawCurve(line, t); }
                }

                // 凧(角の丸い四角を少しかたむける) + 黒い骨(×)
                GraphicsState st = g.Save();
                g.TranslateTransform(110, 170);
                g.RotateTransform(-10);
                using (GraphicsPath body = new GraphicsPath())
                {
                    float w = 70, h = 76, r = 14;
                    body.AddArc(-w / 2, -h / 2, r * 2, r * 2, 180, 90);
                    body.AddArc(w / 2 - r * 2, -h / 2, r * 2, r * 2, 270, 90);
                    body.AddArc(w / 2 - r * 2, h / 2 - r * 2, r * 2, r * 2, 0, 90);
                    body.AddArc(-w / 2, h / 2 - r * 2, r * 2, r * 2, 90, 90);
                    body.CloseFigure();
                    using (Pen edge = RoundPen(EDGE, 14)) { g.DrawPath(edge, body); }
                    g.FillPath(new SolidBrush(ORANGE), body);
                    g.SetClip(body);
                    using (Pen bone = RoundPen(EDGE, 6))
                    {
                        g.DrawLine(bone, P(-10, -40), P(12, 40));
                        g.DrawLine(bone, P(-40, 22), P(40, -16));
                    }
                    g.ResetClip();
                }
                g.Restore(st);

                // 落ちていく勢いの線(右に3本、ななめ)
                PointF[,] sp = {
                    { P(206, 78), P(188, 110) },
                    { P(202, 118), P(188, 144) },
                    { P(194, 154), P(176, 184) },
                };
                for (int i = 0; i < 3; i++)
                {
                    using (Pen edge = RoundPen(EDGE, 18)) { g.DrawLine(edge, sp[i, 0], sp[i, 1]); }
                    using (Pen line = RoundPen(ORANGE, 9)) { g.DrawLine(line, sp[i, 0], sp[i, 1]); }
                }
            }
            Save(bmp, ddsPath, pngPath);
        }
    }

    // ---------------------------------------------------------------
    // 覗く: のぞき目のマーク(丸い枠の中に目)。上に「覗く」、下に「右クリック」
    // ---------------------------------------------------------------
    static void OutlinedText(Graphics g, string text, float cx, float top, float size)
    {
        FontFamily family = null;
        foreach (string name in new string[] { "BIZ UDGothic", "Yu Gothic UI", "Meiryo", "MS Gothic" })
        {
            try { family = new FontFamily(name); break; } catch { }
        }
        using (GraphicsPath path = new GraphicsPath())
        using (StringFormat fmt = new StringFormat())
        {
            fmt.Alignment = StringAlignment.Center;
            path.AddString(text, family, (int)FontStyle.Bold, size, new RectangleF(cx - 200, top, 400, size * 1.6f), fmt);
            using (Pen edge = RoundPen(EDGE, size * 0.22f)) { g.DrawPath(edge, path); }
            g.FillPath(new SolidBrush(CREAM), path);
        }
    }

    public static void MakeAds(string ddsPath, string pngPath)
    {
        const int W = 320, H = 336;
        const float CX = 160, CY = 168;   // 丸のまん中
        const float R = 98;               // 丸の半径
        using (Bitmap bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb))
        {
            using (Graphics g = Begin(bmp))
            {
                // 丸い枠。中はうすい黒 → 黒いふち → クリーム色の輪
                g.FillEllipse(new SolidBrush(Color.FromArgb(110, 0, 0, 0)), CX - R, CY - R, R * 2, R * 2);
                using (Pen edge = new Pen(EDGE, 14)) { g.DrawEllipse(edge, CX - R, CY - R, R * 2, R * 2); }
                using (Pen ring = new Pen(CREAM, 6)) { g.DrawEllipse(ring, CX - R, CY - R, R * 2, R * 2); }

                // 横から見た目(右がとがった三角の目。黒目は左がわ)
                PointF tip = P(CX + 62, CY - 2);
                PointF[] upper = { P(CX - 32, CY - 34), P(CX + 10, CY - 26), tip };   // 上まぶた
                PointF[] lower = { P(CX - 30, CY + 38), P(CX + 14, CY + 20), tip };   // 下まぶた
                // 黒目(少しかたむいた たまご形)
                GraphicsState st = g.Save();
                g.TranslateTransform(CX - 18, CY + 2);
                g.RotateTransform(15);
                g.FillEllipse(new SolidBrush(EDGE), -17, -30, 34, 60);
                g.FillEllipse(new SolidBrush(GOLD), -12, -25, 24, 50);
                g.FillEllipse(new SolidBrush(Color.White), -6, -18, 8, 12);
                g.Restore(st);
                // まぶたの線(黒いふち → クリーム色)
                using (Pen edge = RoundPen(EDGE, 16))
                {
                    g.DrawCurve(edge, upper, 0.4f);
                    g.DrawCurve(edge, lower, 0.4f);
                }
                using (Pen line = RoundPen(CREAM, 8))
                {
                    g.DrawCurve(line, upper, 0.4f);
                    g.DrawCurve(line, lower, 0.4f);
                }

                // 左の、ゆらゆらした線(3本)
                float[] wy = { CY - 36, CY, CY + 36 };
                for (int i = 0; i < 3; i++)
                {
                    float x0 = CX - 78, y = wy[i];
                    PointF[] wave = { P(x0, y + 6), P(x0 + 12, y - 5), P(x0 + 26, y + 3), P(x0 + 40, y - 6) };
                    using (Pen edge = RoundPen(EDGE, 14)) { g.DrawCurve(edge, wave); }
                    using (Pen line = RoundPen(CREAM, 7)) { g.DrawCurve(line, wave); }
                }

                // 文字
                OutlinedText(g, "覗く", CX, 4, 40);
                OutlinedText(g, "右クリック・R3", CX, H - 60, 34);
            }
            Save(bmp, ddsPath, pngPath);
        }
    }

    // ---------------------------------------------------------------
    // 射撃: 羽根(玉と3枚の羽)。上に「射撃」、下に「左クリック・R2」
    // ---------------------------------------------------------------
    public static void MakeShot(string ddsPath, string pngPath)
    {
        const int W = 320, H = 336;
        const float CX = 160, CY = 168;   // 丸のまん中(覗くアイコンと同じ大きさ)
        const float R = 98;
        using (Bitmap bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb))
        {
            using (Graphics g = Begin(bmp))
            {
                g.FillEllipse(new SolidBrush(Color.FromArgb(110, 0, 0, 0)), CX - R, CY - R, R * 2, R * 2);
                using (Pen edge = new Pen(EDGE, 14)) { g.DrawEllipse(edge, CX - R, CY - R, R * 2, R * 2); }
                using (Pen ring = new Pen(CREAM, 6)) { g.DrawEllipse(ring, CX - R, CY - R, R * 2, R * 2); }

                // 羽3枚(後ろから: うすい色 → 灰色 → 濃い灰色)。玉から右下へ広がる
                PointF[][] feathers = {
                    new PointF[] { P(CX - 30, CY - 24), P(CX + 18, CY - 10), P(CX + 62, CY - 2) },
                    new PointF[] { P(CX - 34, CY - 10), P(CX + 8, CY + 16), P(CX + 54, CY + 26) },
                    new PointF[] { P(CX - 42, CY + 0), P(CX - 10, CY + 34), P(CX + 16, CY + 62) },
                };
                Color[] colors = { CREAM, Color.FromArgb(255, 170, 165, 160), Color.FromArgb(255, 80, 76, 74) };
                float[] widths = { 22, 24, 20 };
                for (int i = 0; i < 3; i++)
                {
                    using (Pen edge = RoundPen(EDGE, widths[i] + 10)) { g.DrawCurve(edge, feathers[i]); }
                    using (Pen line = RoundPen(colors[i], widths[i])) { g.DrawCurve(line, feathers[i]); }
                }

                // 玉(左上)
                float bx = CX - 50, by = CY - 32, br = 26;
                g.FillEllipse(new SolidBrush(EDGE), bx - br - 5, by - br - 5, (br + 5) * 2, (br + 5) * 2);
                g.FillEllipse(new SolidBrush(GOLD), bx - br, by - br, br * 2, br * 2);
                g.FillEllipse(new SolidBrush(Color.FromArgb(200, 255, 255, 255)), bx - 14, by - 16, 12, 10);

                OutlinedText(g, "射撃", CX, 4, 40);
                OutlinedText(g, "左クリック・R2", CX, H - 60, 34);
            }
            Save(bmp, ddsPath, pngPath);
        }
    }

    // ---------------------------------------------------------------
    // 移動: 走る人 + 上下左右の三角(make_move_icon.ps1 の絵を丸の中に入れる)。上に「移動」、下に「WASD・左スティック」
    // ---------------------------------------------------------------
    public static void MakeMove(string ddsPath, string pngPath, string figurePng)
    {
        const int W = 320, H = 336;
        const float CX = 160, CY = 168;
        const float R = 98;
        using (Bitmap bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb))
        {
            using (Graphics g = Begin(bmp))
            {
                g.FillEllipse(new SolidBrush(Color.FromArgb(110, 0, 0, 0)), CX - R, CY - R, R * 2, R * 2);
                using (Pen edge = new Pen(EDGE, 14)) { g.DrawEllipse(edge, CX - R, CY - R, R * 2, R * 2); }
                using (Pen ring = new Pen(CREAM, 6)) { g.DrawEllipse(ring, CX - R, CY - R, R * 2, R * 2); }

                const float FIG = 168;   // 絵の大きさ(丸の内側に収める)
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                using (Image fig = Image.FromFile(figurePng))
                {
                    g.DrawImage(fig, CX - FIG / 2, CY - FIG / 2, FIG, FIG);
                }

                OutlinedText(g, "移動", CX, 4, 40);
                OutlinedText(g, "WASD・左スティック", CX, H - 58, 30);
            }
            Save(bmp, ddsPath, pngPath);
        }
    }

    // ---------------------------------------------------------------
    static void Save(Bitmap bmp, string ddsPath, string pngPath)
    {
        bmp.Save(pngPath, ImageFormat.Png);
        int w = bmp.Width, h = bmp.Height;
        BitmapData data = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        byte[] pixels = new byte[w * h * 4];
        System.Runtime.InteropServices.Marshal.Copy(data.Scan0, pixels, 0, pixels.Length);
        bmp.UnlockBits(data);
        // DDS(非圧縮 BGRA、ミップマップなし)
        using (BinaryWriter wr = new BinaryWriter(File.Create(ddsPath)))
        {
            wr.Write(new byte[] { (byte)'D', (byte)'D', (byte)'S', (byte)' ' });
            wr.Write(124u);
            wr.Write(0x1u | 0x2u | 0x4u | 0x8u | 0x1000u);
            wr.Write((uint)h); wr.Write((uint)w);
            wr.Write((uint)(w * 4));
            wr.Write(0u); wr.Write(1u);
            for (int i = 0; i < 11; i++) wr.Write(0u);
            wr.Write(32u); wr.Write(0x41u);
            wr.Write(0u); wr.Write(32u);
            wr.Write(0x00FF0000u); wr.Write(0x0000FF00u); wr.Write(0x000000FFu); wr.Write(0xFF000000u);
            wr.Write(0x1000u);
            for (int i = 0; i < 4; i++) wr.Write(0u);
            wr.Write(pixels);
        }
    }
}
"@
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing

New-Item -ItemType Directory -Force $outDir | Out-Null
$out = Resolve-Path $outDir
$prev = Resolve-Path $previewDir
[HudIcons]::MakeDefeat((Join-Path $out "icon_defeat.DDS"), (Join-Path $prev "icon_defeat_preview.png"))
[HudIcons]::MakeAds((Join-Path $out "icon_ads.DDS"), (Join-Path $prev "icon_ads_preview.png"))
[HudIcons]::MakeShot((Join-Path $out "icon_shot.DDS"), (Join-Path $prev "icon_shot_preview.png"))
# 移動のアイコンは、make_move_icon.ps1 の絵(icon_move_preview.png)を使う。先にそっちを実行しておく
[HudIcons]::MakeMove((Join-Path $out "icon_move_hud.DDS"), (Join-Path $prev "icon_move_hud_preview.png"), (Join-Path $here "icon_move_preview.png"))
Write-Output ("-> " + $out)
