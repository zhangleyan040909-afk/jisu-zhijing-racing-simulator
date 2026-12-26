# Produce standalone mono WAVs at build time. Windows speech is not
# needed on players' machines. Keep the legacy preview in sync by default.
param([switch]$ReleaseOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$folder = Join-Path $root 'Content\Radio'
$lines = @(
    'Radio check. Can you hear me clearly?'
    'Copy. Box this lap.'
    'Understood. Stay out.'
    'Watch your pit speed.'
    'Go, go, go!'
    'Personal best. Nice work.'
    'Lap invalid. Reset for the next one.'
    'Front left lock-up. Watch the front tyres.'
    'On the marks. Hold the brakes.'
    'Loud and clear. Pit lane is open.'
    'Front right lock-up. Watch the front tyres.'
    'Cold tyres. Build up the pace.'
    'Timing is live. Push when ready.'
    'We recommend a stop for mediums. Your call.'
    'You''re clear. Bring the new tyres in gently.'
    'Missed the box. Try again next lap.'
    'We still need a set of mediums.'
    'Both fronts locked. Ease off the brakes.'
)
$synth = $null
try {
    Add-Type -AssemblyName System.Speech
    $synth = New-Object System.Speech.Synthesis.SpeechSynthesizer
    $voice = $synth.GetInstalledVoices() | Where-Object {
        $_.Enabled -and $_.VoiceInfo.Culture.TwoLetterISOLanguageName -eq 'en'
    } | Select-Object -First 1
    if ($null -eq $voice) { throw 'Install an English desktop speech voice to enable spoken calls.' }
    $synth.SelectVoice($voice.VoiceInfo.Name)
    $synth.Rate = 1
    $synth.Volume = 100
    New-Item -ItemType Directory -Path $folder -Force | Out-Null
    for ($i = 0; $i -lt $lines.Count; $i++) {
        $path = Join-Path $folder "$i.wav"
        $synth.SetOutputToWaveFile($path)
        $synth.Speak($lines[$i])
        $synth.SetOutputToNull()
        if ((Get-Item -LiteralPath $path).Length -lt 1024) { throw "Empty output for cue $i" }
    }
    Write-Host "Generated $($lines.Count) radio calls with $($voice.VoiceInfo.Name) in $folder"
}
catch {
    $missing = @(0..($lines.Count - 1) | Where-Object {
        !(Test-Path -LiteralPath (Join-Path $folder "$_.wav") -PathType Leaf)
    })
    if ($missing.Count -gt 0) { throw }
    Write-Warning "Keeping existing packaged voice clips. $($_.Exception.Message)"
}
finally {
    if ($null -ne $synth) { $synth.Dispose() }
}
if (!$ReleaseOnly) {
    $destination = Join-Path $root 'Builds\radio'
    New-Item -ItemType Directory -Force -Path $destination | Out-Null
    Copy-Item -Path (Join-Path $folder '*.wav') -Destination $destination -Force
}
