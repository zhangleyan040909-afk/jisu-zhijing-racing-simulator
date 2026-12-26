# Regenerate the Shanghai mark, desktop icon and the installer's sidebar from vector contours.
# PowerShell 7, Windows. None of the source shapes require a typeface.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$brand=Join-Path $root 'Content\Brand'
$iconFolder=Join-Path $root 'Build\Windows'
New-Item -ItemType Directory -Force -Path $brand,$iconFolder | Out-Null
function ConvertTo-Ink([string]$Hex){ [Drawing.ColorTranslator]::FromHtml("#$Hex") }
function New-ShanghaiGradient([int]$x1,[int]$y1,[int]$x2,[int]$y2,[string[]]$Palette){
    $b=[Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Point]::new($x1,$y1),[Drawing.Point]::new($x2,$y2),(ConvertTo-Ink $Palette[0]),(ConvertTo-Ink $Palette[-1]))
    $mix=[Drawing.Drawing2D.ColorBlend]::new($Palette.Length)
    $mix.Colors=[Drawing.Color[]]@($Palette | ForEach-Object {ConvertTo-Ink $_})
    $mix.Positions=[float[]]@(0..($Palette.Length-1) | ForEach-Object { $_ / ($Palette.Length-1) })
    $b.InterpolationColors=$mix
    return $b
}
function Add-ShanghaiMark($g,[double]$left,[double]$top,[double]$w,[double]$h){
    $state=$g.Save()
    $g.TranslateTransform($left,$top)
    $g.ScaleTransform(($w/214),($h/116))
    $mast=[Drawing.Point[]]@('73 77','104 11','131 0','115 35','181 35','173 50','108 50','96 75' | ForEach-Object {$p=$_ -split ' '; [Drawing.Point]::new($p[0],$p[1]) })
    $line=[Drawing.Point[]]@('0 109','17 89','182 76','176 81' | ForEach-Object {$p=$_ -split ' '; [Drawing.Point]::new($p[0],$p[1]) })
    $turn=[Drawing.Drawing2D.GraphicsPath]::new()
    $turn.AddLine(3,116,183,85)
    $turn.AddBezier(183,85,190,84,192,82,196,76)
    $turn.AddBezier(196,76,198,72,196,71,191,70)
    $turn.AddLine(191,70,143,60)
    $turn.AddLine(143,60,204,65)
    $turn.AddBezier(204,65,214,66,215,70,211,77)
    $turn.AddLine(211,77,205,88)
    $turn.AddBezier(205,88,201,95,194,97,186,98)
    $turn.CloseFigure()
    $topSilver=New-ShanghaiGradient 57 78 157 -12 @('A2ADB9','F6F7F9','D6DADD','FFFFFF','D1D6DE')
    $baseSilver=New-ShanghaiGradient -10 92 189 92 @('6D7883','AEB6BF','FAFBFC','D9DFE5','FFFFFF')
    $red=New-ShanghaiGradient -10 100 221 100 @('9F0710','E8181C','FF3335','F6191B','C50A10')
    $g.FillPolygon($topSilver,$mast)
    $g.FillPolygon($baseSilver,$line)
    $g.FillPath($red,$turn)
    $turn.Dispose(); $topSilver.Dispose(); $baseSilver.Dispose(); $red.Dispose()
    $g.Restore($state)
}
function New-ShanghaiRaster([int]$width,[int]$height,[scriptblock]$paint){
    $bmp=[Drawing.Bitmap]::new($width*4,$height*4)
    $g=[Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode='AntiAlias'
    $g.PixelOffsetMode='HighQuality'
    $g.ScaleTransform(4,4)
    & $paint $g
    $g.Dispose()
    $output=[Drawing.Bitmap]::new($width,$height,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $d=[Drawing.Graphics]::FromImage($output)
    $d.InterpolationMode='HighQualityBicubic'
    $d.PixelOffsetMode='HighQuality'
    $d.DrawImage($bmp,0,0,$width,$height)
    $d.Dispose(); $bmp.Dispose()
    return $output
}
$mark=New-ShanghaiRaster 1024 576 {param($g) Add-ShanghaiMark $g 6 14 1012 548}
$mark.Save("$brand\Logo.png",[Drawing.Imaging.ImageFormat]::Png)
$mark.Dispose()
$sizeList=@(16,24,32,48,64,128,256)
$entryList=@()
foreach ($size in $sizeList){
    $tile=New-ShanghaiRaster $size $size {
        param($g)
        $g.ScaleTransform(($size/256),($size/256))
        $shape=[Drawing.Drawing2D.GraphicsPath]::new()
        foreach($a in @(@(2,2,180),@(162,2,270),@(162,162,0),@(2,162,90))){ $shape.AddArc([int]$a[0],[int]$a[1],92,92,[int]$a[2],90) }
        $shape.CloseFigure()
        $fill=New-ShanghaiGradient 0 0 210 275 @('2C3543','111824','090B11','07080A')
        $g.FillPath($fill,$shape)
        $outline=[Drawing.Pen]::new((ConvertTo-Ink '3B4553'),2)
        $g.DrawPath($outline,$shape)
        $shape.Dispose(); $fill.Dispose(); $outline.Dispose()
        Add-ShanghaiMark $g 15 51 226 149
    }
    if($size -eq 256){$tile.Save("$brand\Logo-Icon.png",[Drawing.Imaging.ImageFormat]::Png)}
    $buf=[IO.MemoryStream]::new()
    $w=[IO.BinaryWriter]::new($buf)
    $w.Write([int]40); $w.Write([int]$size); $w.Write([int]($size*2))
    $w.Write([int16]1); $w.Write([int16]32); $w.Write([int]0)
    $w.Write([int]($size*$size*4)); $w.Write([byte[]]::new(16))
    $data=$tile.LockBits([Drawing.Rectangle]::new(0,0,$size,$size),[Drawing.Imaging.ImageLockMode]::ReadOnly,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $row=[byte[]]::new($size*4)
    $mstride=[int][Math]::Ceiling($size/32)*4
    $mask=[byte[]]::new($mstride*$size)
    for($y=$size-1;$y -ge 0;--$y){
        [Runtime.InteropServices.Marshal]::Copy([IntPtr]::Add($data.Scan0, $data.Stride*$y),$row,0,$row.Length)
        $w.Write($row)
        for($x=0;$x -lt $size;++$x){
            if($row[$x*4+3] -eq 0){
                $pos=($size-1-$y)*$mstride+($x -shr 3)
                $mask[$pos]=$mask[$pos] -bor (128 -shr ($x % 8))
            }
        }
    }
    $tile.UnlockBits($data); $tile.Dispose()
    $w.Write($mask); $w.Flush()
    $entryList+=,($buf.ToArray())
    $w.Dispose(); $buf.Dispose()
}
$ico=[IO.BinaryWriter]::new([IO.File]::Create("$iconFolder\Application.ico"))
$ico.Write([int16]0); $ico.Write([int16]1); $ico.Write([int16]$sizeList.Count)
$offset=6+16*$sizeList.Count
for($i=0;$i -lt $sizeList.Length;$i++){
    $sz=[byte]($sizeList[$i]%256)
    $ico.Write($sz); $ico.Write($sz); $ico.Write([int16]0)
    $ico.Write([int16]1); $ico.Write([int16]32)
    $ico.Write([int]$entryList[$i].Length); $ico.Write([int]$offset)
    $offset+=$entryList[$i].Length
}
foreach($entry in $entryList){$ico.Write([byte[]]$entry)}
$ico.Dispose()
[Drawing.Icon]::new("$iconFolder\Application.ico",256,256).Dispose()
# Site artwork for the offline wizard. Supply 3x raster data for high DPI.
$side=New-ShanghaiRaster 492 942 {
    param($g)
    $f=New-ShanghaiGradient 0 0 250 1060 @('1E293B','131B29','0A101A','090B0E')
    $g.FillRectangle($f,0,0,492,942); $f.Dispose()
    $g.TextRenderingHint='AntiAliasGridFit'
    Add-ShanghaiMark $g 74 148 344 187
    $white=[Drawing.SolidBrush]::new((ConvertTo-Ink 'EEF3F8'))
    $mist=[Drawing.SolidBrush]::new((ConvertTo-Ink 'BFCBD9'))
    $headline=[Drawing.Font]::new('Microsoft YaHei UI',37,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
    $text=[Drawing.Font]::new('Segoe UI',18,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
    $format=[Drawing.StringFormat]::new()
    $format.Alignment='Center'
    $g.DrawString('上海 · 极速之境',$headline,$white,246,382,$format)
    $g.DrawString('S H A N G H A I     /     C I R C U I T',$text,$mist,246,457,$format)
    foreach($d in -2..12){
        $color=if($d -eq 0){'F11C23'}elseif($d -eq 3){'E0E7EE'}else{'2C3746'}
        $pen=[Drawing.Pen]::new((ConvertTo-Ink $color),$(if($d -eq 0){9}elseif($d -eq 3){5}else{2}))
        $g.DrawBezier($pen,-100,1740,140,514+$d*8,40,859+$d*8,578,543+$d*9)
        $pen.Dispose()
    }
    $format.Dispose(); $headline.Dispose(); $text.Dispose(); $mist.Dispose(); $white.Dispose()
}
$rgb=[Drawing.Bitmap]::new($side.Width,$side.Height,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
$ctx=[Drawing.Graphics]::FromImage($rgb); $ctx.DrawImageUnscaled($side,0,0); $ctx.Dispose()
$rgb.Save("$PSScriptRoot\Wizard.bmp",[Drawing.Imaging.ImageFormat]::Bmp)
$side.Dispose(); $rgb.Dispose()
