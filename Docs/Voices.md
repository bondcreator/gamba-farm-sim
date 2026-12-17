# Regenerating offline dialogue

The game already includes all voice clips. To regenerate them, save the following as Voices.ps1 under Tools and use Windows PowerShell 5.1 with the Microsoft Zira and David voices.

```powershell
# Run with Windows PowerShell 5.1. All speech is synthesized locally.
param([string]$Only)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech
$output = Join-Path (Split-Path $PSScriptRoot) 'Content\Voice'
[void](New-Item -ItemType Directory -Force -Path $output)
$format = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(24000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)

function Write-Dialogue([string]$Name, [string]$Text, [string]$Voice='Zira', [int]$Rate=0) {
    if ($Only -and $Name -ne $Only) { return }
    $synth = New-Object System.Speech.Synthesis.SpeechSynthesizer
    $audio = New-Object System.IO.MemoryStream
    try {
        $synth.SelectVoice("Microsoft $Voice Desktop")
        $synth.Rate = $Rate
        $synth.SetOutputToAudioStream($audio, $format)
        $synth.Speak($Text)
        $synth.SetOutputToNull()
        $pcm = $audio.ToArray()
    } finally {
        $synth.Dispose()
        $audio.Dispose()
    }
    if ($pcm.Length -lt 24000 -or ($pcm.Length % 2)) { throw "Invalid clip $Name" }
    $peak = 0
    $sum = 0.0
    for ($i=0; $i -lt $pcm.Length; $i+=2) {
        $v = [int][BitConverter]::ToInt16($pcm,$i)
        $peak = [Math]::Max($peak, [Math]::Abs($v))
        $sum += ($v*$v)
    }
    $rms = [Math]::Sqrt(2*$sum/$pcm.Length)
    if ($rms -lt 100) { throw "Silent clip $Name" }
    # Write a standard RIFF file without optional SAPI metadata.
    $path = Join-Path $output "$Name.wav"
    $file = [IO.BinaryWriter]::new([IO.File]::Create($path))
    try {
        $file.Write([Text.Encoding]::ASCII.GetBytes('RIFF'))
        $file.Write([int](36+$pcm.Length))
        $file.Write([Text.Encoding]::ASCII.GetBytes('WAVEfmt '))
        $file.Write([int]16)
        $file.Write([int16]1)
        $file.Write([int16]1)
        $file.Write([int]24000)
        $file.Write([int]48000)
        $file.Write([int16]2)
        $file.Write([int16]16)
        $file.Write([Text.Encoding]::ASCII.GetBytes('data'))
        $file.Write([int]$pcm.Length)
        $file.Write($pcm)
    } finally { $file.Dispose() }
    '{0} {1:N2}s peak {2} RMS {3:N0}' -f $Name, ($pcm.Length/48000), $peak, $rms
}

Write-Dialogue Brokie "Bro-key, get your money up and talk to me!"
Write-Dialogue Marry "Wow! You are a Richie boy. Now we geeking!"
Write-Dialogue Wait "Bro-key, don't stop thinking crazy."
Write-Dialogue Baby "Let's go, shall we?"
Write-Dialogue Future "I don't know where we go from here." Zira -1
Write-Dialogue Extract "We need you in the White House." David -1
Write-Dialogue Strike "Golden egg detected. Nuclear strike in ten seconds." David
Write-Dialogue Army "U.S. Army. No witnesses." David 1
```
