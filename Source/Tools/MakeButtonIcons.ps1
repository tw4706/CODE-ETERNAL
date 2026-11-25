param([string]$OutRoot, [string]$PreviewPath)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @"
using System.Drawing;
using System.Drawing.Drawing2D;
public static class Shapes {
    // rounded rect with per-corner radius (tl, tr, br, bl)
    public static GraphicsPath Round(RectangleF r, float tl, float tr, float br, float bl) {
        var p = new GraphicsPath();
        if (tl > 0) p.AddArc(r.X, r.Y, tl*2, tl*2, 180, 90); else p.AddLine(r.X, r.Y, r.X, r.Y);
        if (tr > 0) p.AddArc(r.Right - tr*2, r.Y, tr*2, tr*2, 270, 90); else p.AddLine(r.Right, r.Y, r.Right, r.Y);
        if (br > 0) p.AddArc(r.Right - br*2, r.Bottom - br*2, br*2, br*2, 0, 90); else p.AddLine(r.Right, r.Bottom, r.Right, r.Bottom);
        if (bl > 0) p.AddArc(r.X, r.Bottom - bl*2, bl*2, bl*2, 90, 90); else p.AddLine(r.X, r.Bottom, r.X, r.Bottom);
        p.CloseFigure();
        return p;
    }
}
"@ -ReferencedAssemblies System.Drawing

# palette (matches Result/HUD colors)
$offWhite = [Drawing.Color]::FromArgb(255, 238, 234, 228)
$ink      = [Drawing.Color]::FromArgb(255, 24, 24, 28)
$dark     = [Drawing.Color]::FromArgb(235, 22, 22, 26)

$SS = 4   # supersampling
$fontFamily = New-Object Drawing.FontFamily 'Bahnschrift'

# kind: circle / stick / bumperL / bumperR / triggerL / triggerR
$buttons = @(
    @{ Name='a';  Text='A';  Kind='circle' },
    @{ Name='b';  Text='B';  Kind='circle' },
    @{ Name='x';  Text='X';  Kind='circle' },
    @{ Name='y';  Text='Y';  Kind='circle' },
    @{ Name='ls'; Text='LS'; Kind='stick' },
    @{ Name='rs'; Text='RS'; Kind='stick' },
    @{ Name='lb'; Text='LB'; Kind='bumperL' },
    @{ Name='rb'; Text='RB'; Kind='bumperR' },
    @{ Name='lt'; Text='LT'; Kind='triggerL' },
    @{ Name='rt'; Text='RT'; Kind='triggerR' }
)

# base size = height in px at 1x (matches current ButtonIcon: circle 32, rect 28 -> unify to 32)
$sizes = @( @{ Suffix=''; H=32 }, @{ Suffix='_l'; H=64 } )

function New-ShapePath($kind, [float]$w, [float]$h, [float]$inset) {
    $r = New-Object Drawing.RectangleF ($inset), ($inset), ($w - $inset*2), ($h - $inset*2)
    switch ($kind) {
        { $_ -in 'circle','stick' } { $p = New-Object Drawing.Drawing2D.GraphicsPath; $p.AddEllipse($r); return $p }
        'bumperL'  { $big = $r.Height*0.5; $sm = $r.Height*0.22; return [Shapes]::Round($r, $big, $sm, $sm, $sm) }
        'bumperR'  { $big = $r.Height*0.5; $sm = $r.Height*0.22; return [Shapes]::Round($r, $sm, $big, $sm, $sm) }
        'triggerL' { $big = $r.Width*0.5;  $sm = $r.Width*0.16;  return [Shapes]::Round($r, $big, $r.Width*0.3, $sm, $sm) }
        'triggerR' { $big = $r.Width*0.5;  $sm = $r.Width*0.16;  return [Shapes]::Round($r, $r.Width*0.3, $big, $sm, $sm) }
    }
}

function New-Button($btn, [int]$H, [string]$theme) {
    $kind = $btn.Kind
    # canvas size (1x), keep 1px transparent margin for AA
    switch ($kind) {
        { $_ -in 'circle','stick' } { $W = $H }
        { $_ -in 'bumperL','bumperR' } { $W = [int]($H * 1.75) }
        { $_ -in 'triggerL','triggerR' } { $W = [int]($H * 1.1) }
    }
    $cw = $W * $SS; $ch = $H * $SS
    $bmp = New-Object Drawing.Bitmap $cw, $ch, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.Clear([Drawing.Color]::Transparent)

    $margin = 1.0 * $SS
    $stroke = [Math]::Max(1.5, $H / 18.0) * $SS      # thin ring for black theme
    $shape = New-ShapePath $kind $cw $ch ($margin)

    if ($theme -eq 'white') {
        $g.FillPath((New-Object Drawing.SolidBrush $offWhite), $shape)
        $textColor = $ink
    } else {
        $g.FillPath((New-Object Drawing.SolidBrush $dark), $shape)
        $inner = New-ShapePath $kind $cw $ch ($margin + $stroke / 2)
        $pen = New-Object Drawing.Pen $offWhite, $stroke
        $g.DrawPath($pen, $inner)
        $textColor = $offWhite
    }

    # stick: inner ring to suggest the stick cap
    if ($kind -eq 'stick') {
        $ir = ($ch - $margin*2) * 0.36
        $c = $ch / 2
        $ringW = [Math]::Max(1.0, $H / 28.0) * $SS
        $ringColor = if ($theme -eq 'white') { [Drawing.Color]::FromArgb(110, $ink) } else { [Drawing.Color]::FromArgb(130, $offWhite) }
        $g.DrawEllipse((New-Object Drawing.Pen $ringColor, $ringW), ($c - $ir), ($c - $ir), ($ir*2), ($ir*2))
    }

    # text via path for exact centering
    $twoChars = $btn.Text.Length -ge 2
    $em = if ($kind -in 'circle') { $ch * 0.58 } elseif ($kind -eq 'stick') { $ch * 0.36 } elseif ($kind -in 'triggerL','triggerR') { $ch * 0.44 } else { $ch * 0.5 }
    $tp = New-Object Drawing.Drawing2D.GraphicsPath ([Drawing.Drawing2D.FillMode]::Winding)
    $tp.AddString($btn.Text, $fontFamily, [int][Drawing.FontStyle]::Bold, [float]$em, (New-Object Drawing.PointF 0, 0), [Drawing.StringFormat]::GenericTypographic)
    $tb = $tp.GetBounds()
    $m = New-Object Drawing.Drawing2D.Matrix
    $m.Translate(($cw/2 - $tb.X - $tb.Width/2), ($ch/2 - $tb.Y - $tb.Height/2))
    $tp.Transform($m)
    $g.FillPath((New-Object Drawing.SolidBrush $textColor), $tp)
    $g.Dispose()

    # downscale
    $out = New-Object Drawing.Bitmap $W, $H, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g2 = [Drawing.Graphics]::FromImage($out)
    $g2.InterpolationMode = 'HighQualityBicubic'; $g2.PixelOffsetMode = 'HighQuality'; $g2.CompositingQuality = 'HighQuality'
    $g2.Clear([Drawing.Color]::Transparent)
    $attr = New-Object Drawing.Imaging.ImageAttributes; $attr.SetWrapMode('TileFlipXY')
    $g2.DrawImage($bmp, (New-Object Drawing.Rectangle 0, 0, $W, $H), 0, 0, $cw, $ch, 'Pixel', $attr)
    $g2.Dispose(); $bmp.Dispose()
    return $out
}

$made = @()
foreach ($theme in 'white','black') {
    $dir = Join-Path $OutRoot ($(if ($theme -eq 'white') { 'White' } else { 'Black' }))
    New-Item -ItemType Directory -Force $dir | Out-Null
    foreach ($s in $sizes) {
        foreach ($btn in $buttons) {
            $img = New-Button $btn $s.H $theme
            $path = Join-Path $dir ("btn_{0}{1}.png" -f $btn.Name, $s.Suffix)
            $img.Save($path, [Drawing.Imaging.ImageFormat]::Png)
            $made += @{ Theme=$theme; Size=$s.H; Img=$img }
        }
    }
}

# preview sheet: large icons on game-like dark bg and on a brighter bg
$pw = 900; $ph = 420
$pv = New-Object Drawing.Bitmap $pw, $ph
$g = [Drawing.Graphics]::FromImage($pv)
$g.Clear([Drawing.Color]::FromArgb(255, 30, 32, 34))
$g.FillRectangle((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(255, 120, 116, 108))), 0, 210, $pw, 210)
$rows = @( @('white',64,20), @('black',64,110), @('white',64,230), @('black',64,320) )
foreach ($row in $rows) {
    $x = 20
    foreach ($item in ($made | ? { $_.Theme -eq $row[0] -and $_.Size -eq $row[1] })) {
        $g.DrawImage($item.Img, $x, $row[2]); $x += $item.Img.Width + 14
    }
}
$g.Dispose(); $pv.Save($PreviewPath, [Drawing.Imaging.ImageFormat]::Png)
"made $($made.Count) images"
