#requires -Version 7.2
param([Parameter(Mandatory)][string]$Gallery)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
function Test-OpeningInk {
    param([string]$Name,[int]$X,[int]$Y,[int]$W,[int]$H,[int]$MinRed,[int]$MinLight)
    $image=[Drawing.Bitmap]::new((Join-Path $Gallery "$Name.png"))
    try {
        # Work in the HUD's 1280 x 720 safe area even on ultrawide displays.
        $scale=[Math]::Min($image.Width/1280.0,$image.Height/720.0)
        $ox=($image.Width-1280*$scale)/2
        $oy=($image.Height-720*$scale)/2
        $red=0; $light=0
        for ($i=$Y;$i -lt $Y+$H;$i+=2) {
            for ($j=$X;$j -lt $X+$W;$j+=2) {
                $c=$image.GetPixel([int]($ox+$j*$scale),[int]($oy+$i*$scale))
                if ($c.R -gt 118 -and $c.R -gt ($c.G*1.65) -and $c.R -gt ($c.B*1.6)) {$red++}
                if ($c.R -gt 175 -and $c.G -gt 170 -and $c.B -gt 135) {$light++}
            }
        }
        if($red -lt $MinRed -or $light -lt $MinLight) {
            throw "$Name missing expected ink in title region (red=$red, light=$light)"
        }
        Write-Host "$Name red=$red light=$light"
    } finally { $image.Dispose() }
}
# Check both the red seal and the lettering, excluding the red starting lights.
Test-OpeningInk Title 332 276 620 124 345 1150
Test-OpeningInk Weekend 39 13 190 53 16 107
Test-OpeningInk Qualifying 415 32 174 54 10 74
Test-OpeningInk Grid 400 109 181 54 10 74
foreach($car in 'Select','W15','SF24') {Test-OpeningInk $car 39 230 272 123 0 410}
Write-Host 'PASS First Light seal, Tangent qualifying/grid/weekend and three chassis plates'
