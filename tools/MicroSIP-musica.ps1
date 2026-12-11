# Pauses music when a MicroSIP call starts and resumes it when the call ends,
# by pressing the media play/pause key (what F10 does on many keyboards).
#   MicroSIP-musica.ps1 pause    -> presses the key only if something is playing
#   MicroSIP-musica.ps1 resume   -> presses it again only if this script paused
# Optional: -Key f10 sends a plain F10 key instead of the media key.
# MicroSIP appends the phone number at the end; it is ignored.
# Usage in MicroSIP.ini [Settings]: cmdOutgoingCall / cmdCallAnswer = ... pause,
# cmdCallEnd / cmdCallBusy = ... resume (leave cmdCallStart and cmdIncomingCall empty).
[CmdletBinding(PositionalBinding = $false)]
param(
    [Parameter(Position = 0)] [string]$Action,
    [ValidateSet('media', 'f10')] [string]$Key = 'media',
    [Parameter(ValueFromRemainingArguments = $true)] $Rest
)
$state = Join-Path $env:TEMP 'microsip-music-paused.txt'
$logFile = Join-Path $env:TEMP 'microsip-music.log'
function Log($msg) {
    try { Add-Content -Path $logFile -Value ("{0:yyyy-MM-dd HH:mm:ss}  {1,-6} {2}" -f (Get-Date), $Action, $msg) } catch {}
}
Log "called (key=$Key, args=$Rest)"

Add-Type -Namespace MicroSIPMusica -Name Kb -MemberDefinition @'
[DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, System.IntPtr extra);
'@
function PressKey {
    $vk = if ($Key -eq 'f10') { 0x79 } else { 0xB3 }   # F10 / VK_MEDIA_PLAY_PAUSE
    [MicroSIPMusica.Kb]::keybd_event($vk, 0, 0, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 50
    [MicroSIPMusica.Kb]::keybd_event($vk, 0, 2, [IntPtr]::Zero)
}

# Only READS the playback state from the Windows media controls (sends no commands).
function IsPlaying {
    try {
        Add-Type -AssemblyName System.Runtime.WindowsRuntime
        $asTask = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
            $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and
            $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'
        } | Select-Object -First 1
        $type = [Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager, Windows.Media.Control, ContentType = WindowsRuntime]
        $task = $asTask.MakeGenericMethod($type).Invoke($null, @($type::RequestAsync()))
        $task.Wait(3000) | Out-Null
        foreach ($s in $task.Result.GetSessions()) {
            if ($s.GetPlaybackInfo().PlaybackStatus -eq 'Playing') { return $true }
        }
        return $false
    }
    catch {
        Log "error reading playback state: $_"
        return $null   # unknown
    }
}

if ($Action -eq 'pause') {
    $playing = IsPlaying
    Log "playing? $playing"
    if ($playing -eq $false) { exit }            # nothing playing (or already paused): do nothing
    if ($playing -eq $null -and (Test-Path $state)) { Log "state unknown and already paused by me; nothing to do"; exit }
    PressKey
    Log "key sent"
    Set-Content -Path $state -Value (Get-Date)
}
elseif ($Action -eq 'resume') {
    if (-not (Test-Path $state)) { Log "not paused by me; nothing to do"; exit }
    Remove-Item $state -Force
    $playing = IsPlaying
    Log "playing? $playing"
    if ($playing -eq $true) { exit }             # already playing again
    PressKey
    Log "key sent"
}
