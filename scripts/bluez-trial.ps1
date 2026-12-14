param([switch]$Trial)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$installer=Join-Path $PWD '.tools\usbipd-win_5.3.0_x64.msi'
if ((Get-FileHash $installer).Hash -ne '1C984914AEC944DE19B64EFF232421439629699F8138E3DDC29301175BC6D938' -or
    (Get-AuthenticodeSignature $installer).Status -ne 'Valid') {throw 'Installer non verificato'}
wsl.exe -d Debian -- python3 scripts/check-bluez.py
if ($LASTEXITCODE) {throw 'Verifica BlueZ non riuscita'}
if (!$Trial) { Write-Output 'Verifica terminata. Bluetooth invariato.'; return }
if ((Read-Host 'Per passare temporaneamente il Bluetooth Realtek a Debian e disconnettere gli accessori, digita PROVA') -cne 'PROVA') {return}
$uri='http://127.0.0.1:8765'
function Read-MusePodState {
    $response=(Invoke-RestMethod -Uri "$uri/muse/status" -Method Post -Headers @{Origin=$uri} -Body '{}' -TimeoutSec 5)
    if (!$response.bluez_supported) {throw "Riavvia il server musePOD aggiornato prima della prova."}
    return $response.state
}
if ((Read-MusePodState) -ne 'offline') {throw 'Apri musePOD e termina eventuali abbinamenti in corso.'}
$tool=Join-Path $env:ProgramFiles 'usbipd-win\usbipd.exe'
if (!(Test-Path $tool)){
    $install=Start-Process msiexec.exe -ArgumentList "/i `"$installer`" /norestart" -PassThru -Wait
    if ($install.ExitCode -ne 0) {throw "Installazione non completata ($($install.ExitCode))."}
}
function Get-MusePodAdapter {
    $items=@((& $tool state | ConvertFrom-Json).Devices | Where-Object { $_.InstanceId -like 'USB\VID_0BDA&PID_D922\*' })
    if ($items.Count -ne 1 -or $items[0].BusId -notmatch '^\d+-\d+$') {throw 'Serve un solo adattatore Realtek 0bda:d922'}
    return $items[0]
}
function Set-MusePodSharing($action) {
    $device=Get-MusePodAdapter
    if ($device.BusId -ne $bus -or $device.InstanceId -ne $adapter.InstanceId) {throw 'Porta o adattatore USB cambiato'}
    $p=Start-Process -FilePath $tool -Verb RunAs -ArgumentList "$action --busid $bus" -Wait -PassThru -WindowStyle Hidden
    if ($p.ExitCode -ne 0) {throw "Errore usbipd $action"}
}
$adapter=Get-MusePodAdapter
if ($adapter.ClientIPAddress -or $adapter.StubInstanceId -or $adapter.IsForced) {throw 'Adattatore gia in uso o riservato. Nessuna modifica.'}
$bus=$adapter.BusId
$bound=$false
$attached=$false
$helper=$false
try {
    wsl.exe -d Debian -u root -- bash -lc 'modprobe vhci-hcd && modprobe cmac && modprobe btusb'
    if ($LASTEXITCODE) {throw 'Moduli USB non disponibili'}
    if (!$adapter.PersistedGuid) {
        Set-MusePodSharing bind
        $bound=$true
    } else {
        Write-Output 'Realtek gia condiviso. La condivisione esistente verra mantenuta.'
    }
    $loader=(& wsl.exe -d Debian -- realpath scripts/bluez-firmware.sh).Trim()
    wsl.exe -d Debian -u root -- systemd-run --unit=musepod-firmware --collect --property=Type=notify --property=NotifyAccess=all --property=RuntimeMaxSec=45 /bin/bash $loader
    if ($LASTEXITCODE) {throw 'Avvio del caricatore firmware non riuscito'}
    $helper=$true
    & $tool attach --wsl --busid $bus
    if ($LASTEXITCODE) {throw 'Collegamento USB non riuscito'}
    $attached=$true
    wsl.exe -d Debian -u root -- timeout 30 bash scripts/bluez-check-adapter.sh
    if ($LASTEXITCODE) {
        wsl.exe -d Debian -u root -- journalctl -u musepod-firmware -n 8 --no-pager
        wsl.exe -d Debian -u root -- journalctl -k -g 'Bluetooth: hci|bluetooth hci' -n 12 --no-pager
        throw 'Adattatore BlueZ non disponibile'
    }
    wsl.exe -d Debian -u root -- systemctl stop musepod-firmware
    $helper=$false
    wsl.exe -d Debian -- bash -lc 'touch ~/musepod/bluez-trial'
    if ($LASTEXITCODE) {throw 'Errore attivazione BlueZ'}
    Write-Output 'BlueZ pronto. Apri Il mio Muse e avvia abbinamento entro 5 minuti.'
    $started=$false
    for ($i=0;$i -lt 150 -or ($started -and $i -lt 245);$i++){
        Start-Sleep -Seconds 2
        $state=Read-MusePodState
        if ($state -eq 'pairing') {$started=$true}
        if ($state -eq 'online' -or $state -eq 'connecting' -or ($started -and $state -eq 'offline')) {Start-Sleep -Seconds 3; break}
    }
} finally {
    if ($helper) {wsl.exe -d Debian -u root -- bash -c 'if systemctl is-active --quiet musepod-firmware; then systemctl stop musepod-firmware; fi'}
    wsl.exe -d Debian -- bash -lc 'rm -f -- ~/musepod/bluez-trial'
    if ($attached) {
        & $tool detach --busid $bus
        if ($LASTEXITCODE) {throw "Distacco non riuscito. Verifica usbipd list per la porta $bus."}
        Write-Output 'Realtek scollegato da Debian.'
    }
    if ($bound) {Set-MusePodSharing unbind}
}
