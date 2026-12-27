param([string]$EngineRoot = 'E:\EpicGames\UE_5.9', [switch]$TestMixer, [string]$Archive)
$ErrorActionPreference = 'Stop'
$root = & "$PSScriptRoot\ProjectRoot.ps1"
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$folder = Join-Path $root 'Saved\ShanghaiCapture'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$start = [datetime]::UtcNow
$log = Join-Path $folder 'Capture.log'
$oldCache = [Environment]::GetEnvironmentVariable('UE-LocalDataCachePath')
try {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath', "$root\.local\DDC")
    $sound = if ($TestMixer) { '-muteaudio' } else { '-nosound' }
    $params = @(('"' + $root + '\Shanghai.uproject"'),'-game','-ShanghaiCapture','-unattended',
        '-RenderOffscreen','-Windowed','-ResX=1280','-ResY=720','-nosplash',$sound,'-nop4',
        '-NoLiveCoding','-NoScreenMessages','-corelimit=4',('-abslog="' + $log + '"'))
    if($Archive) {
        if($TestMixer){throw 'Use the editor log for -TestMixer'}
        $editor=Join-Path $Archive 'Shanghai\Binaries\Win64\Shanghai-Win64-Shipping.exe'
        $dest=Join-Path $root ('.local\gallery-checks\'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
        New-Item -ItemType Directory -Path "$dest\Saved" -Force|Out-Null
        $folder=Join-Path $dest 'Saved\ShanghaiCapture'
        $params=@('-ShanghaiCapture','-ShanghaiGallery','-Windowed','-unattended','-RenderOffscreen',
            '-ResX=1280','-ResY=720','-muteaudio','-nosplash','-NoScreenMessages','-corelimit=4',('-UserDir="'+$dest+'"'))
        $log="$dest\Saved\Site.txt"
        Write-Host "Shipping gallery $folder"
    }
    $p = Start-Process -FilePath $editor -ArgumentList $params -WorkingDirectory $root -WindowStyle Hidden -PassThru
    if (!$p.WaitForExit(1800000)) {
        # This is the offscreen test instance started here, never a user's editor session.
        $p.Kill()
        throw "Capture timed out after 30 minutes. Inspect $log"
    }
    if ($p.ExitCode -ne 0 -or (!$Archive -and !(Select-String -Quiet -LiteralPath $log -Pattern 'Shanghai capture result PASS'))) {
        throw "UE capture failed. See $log"
    }
    if(!(Select-String -LiteralPath $log -Quiet -Pattern 'Loaded Anting site: [1-9][0-9]{2,} setback areas')){
        throw 'Missing Blender site mesh in UE'
    }
    $kerbReport=if($Archive){"$folder\Kerb.txt"}else{$log}
    $kerb = Select-String -LiteralPath $kerbReport -Pattern 'Shanghai T13 kerb=([0-9.]+) roll=([-0-9.]+)'
    if (!$kerb -or [double]$kerb.Matches[0].Groups[1].Value -lt .1 -or [double]$kerb.Matches[0].Groups[2].Value -le 0) {
        throw "Expected right-hand kerb contact and banking at T13. See $log"
    }
    if ($TestMixer -and !(Select-String -Quiet -LiteralPath $log -Pattern 'Audio Mixer Platform Settings|Initializing Sound Submixes|Audio Mixer Platform Interface')) {
        throw "UE did not initialize the audio mixer. See $log"
    }
    Add-Type -AssemblyName System.Drawing
    $report=Get-Item -LiteralPath "$folder\Acceptance.txt"
    if($report.LastWriteTimeUtc -lt $start -or !(Select-String -Quiet -LiteralPath $report.FullName -Pattern '^PASS cars=6')) {
        throw "Race acceptance failed. See $folder\Acceptance.txt"
    }
    Get-Content $report.FullName
    $frames = @{}
    foreach ($name in 'Garage','Silver','Scarlet','Clay','Track','Cockpit','PitEntry','Service',
                      'T1','T2','T6','T11','T13','Hairpin','Lotus','Galleries','MainStraight','Uprights',
                      'WingClosed','WingOpen','WetTyres','Preferences','Tread','CockpitData','Grid','Field','Rain',
                      'RB20Day','W15Day','SF24Day','Dawn','Dusk','Overpass','Trees','Mirrors',
                      'Paddock','Clubhouse','TowerView','RB20Profile','W15Profile','SF24Profile',
                      'Helmet','Groves','Floor','RB20Brake','W15Brake','SF24Brake','RearBrake',
                      'WetGrid','StartBoxes','Gantry','BackStraight','Verge','DRSBack','DRSMain',
                      'RB20Shoulder','W15Shoulder','SF24Shoulder','Forecourt','Vault','Supporters',
                      'Paving','WetPaving','BrakingLine','Turf','Tail','LotusRow','LotusAerial',
                      'ContactDry','ContactWet','Harness','Workshop','PitRooftop',
                      'ModeList','PauseMenu','Recovery','TrackStation','CircuitPanorama','SafetyFence',
                      'Anting','Plaza','Waterfront','Karting','SkyBridge','PaddockWalk','FanPortrait','ChipSeal',
                      'RoofLanterns','PitGallery','Crest','Snail') {
        $image = Get-Item -LiteralPath "$folder\$name.png"
        if ($image.Length -lt 10000 -or $image.LastWriteTimeUtc -lt $start) { throw "Bad frame $name" }
        $bmp = [Drawing.Bitmap]::new($image.FullName)
        try {
            if ($bmp.Width -ne 1280 -or $bmp.Height -ne 720) { throw "Wrong resolution for $name" }
            $frames[$name] = @(
                for ($y=190; $y -lt 570; $y+=12) {
                    for ($x=410; $x -lt 1170; $x+=12) {
                        $c=$bmp.GetPixel($x,$y)
                        ($c.R*3+$c.G*6+$c.B)/10
                    }
                }
            )
            $levels = $frames[$name] | Measure-Object -Maximum -Minimum
            if (($levels.Maximum-$levels.Minimum) -lt 15) { throw "Empty viewport in $name" }
            # Exclude sky, HUD and player car. An otherwise intact frame can
            # conceal black terrain when a distant mesh has a non-finite UV.
            if ($name -in 'T1','T6','T11','T13','Lotus','Hairpin') {
                $lit=0
                foreach ($y in 241,265,289,313,337) {
                    for ($x=315;$x -le 965;$x+=10) {
                        $c=$bmp.GetPixel($x,$y)
                        if (($c.R+$c.G+$c.B) -ge 64){++$lit}
                    }
                }
                Write-Host "$name road and verge samples $lit/330"
                if ($lit -lt 285) { throw "Unlit road or terrain in $name ($lit/330)" }
            }
        } finally { $bmp.Dispose() }
    }
    # Textured barriers can fill every picture and still pass contrast checks.
    foreach ($pair in @('RB20Profile W15Profile','W15Profile SF24Profile','SF24Profile RB20Profile')) {
        $left,$right=$pair.Split(' ')
        $sum=0.
        for ($i=0; $i -lt $frames[$left].Count; ++$i) {
            $sum += [Math]::Abs($frames[$left][$i] - $frames[$right][$i])
        }
        $mean=$sum/$frames[$left].Count
        Write-Host ("Side views {0} mean delta {1:F2}" -f $pair,$mean)
        if ($mean -lt 2.) { throw "Occluded or duplicate vehicle views in $pair" }
    }
    $delta = 0
    for ($i=0; $i -lt $frames.Track.Count; ++$i) {
        $delta += [Math]::Abs($frames.Track[$i] - $frames.Cockpit[$i])
    }
    if (($delta/$frames.Track.Count) -lt 2) { throw 'Track and cockpit images look identical.' }
    Write-Host "UE capture passed. Inspect $($frames.Count) images in $folder"
} finally {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$oldCache)
}
