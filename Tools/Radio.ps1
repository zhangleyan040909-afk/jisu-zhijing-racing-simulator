# Optional Windows desktop speech pack for the native driving preview.
# Run from any directory. Builds is local-only and can be regenerated.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$folder = Join-Path $root 'Builds\radio'
$lines = @(
    'Radio check. Do you copy?'
    'Copy. Box this lap.'
    'Understood. Stay out.'
    'Watch your pit speed.'
    'Go, go, go!'
    'Personal best. Nice work.'
    'Lap invalid. Reset for the next one.'
    'Front lock up. Ease off the brakes.'
    'On the marks. Hold the brakes.'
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
    $synth.Rate = 2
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
    Write-Warning "Optional speech pack unavailable. The preview still has radio chirps. $($_.Exception.Message)"
}
finally {
    if ($null -ne $synth) { $synth.Dispose() }
}
