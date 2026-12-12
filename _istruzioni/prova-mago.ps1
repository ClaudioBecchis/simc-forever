# Prova del modulo Mago di SimC Forever su questo PC.
# Uso (dalla radice del repo):  powershell -NoProfile -ExecutionPolicy Bypass -File _istruzioni\prova-mago.ps1
#       powershell -NoProfile -ExecutionPolicy Bypass -File _istruzioni\prova-mago.ps1 -SoloProve   (salta la compilazione)
# Compila con _istruzioni\build-mago-win.cmd (MSVC + ninja, build incrementale in pochi secondi),
# poi simula ogni profilo in D:\simc-forever-mage\profiles\Mage\*.simc e un Mago "nudo" a più livelli.
param([switch]$SoloProve, [int]$Iterazioni = 1000)

$radice = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $radice "build-win\simc.exe"
if (-not $SoloProve) {
  Write-Host "== compilazione"
  $sw = [Diagnostics.Stopwatch]::StartNew()
  Start-Process cmd.exe -ArgumentList '/c', (Join-Path $PSScriptRoot 'build-mago-win.cmd') -WindowStyle Hidden -Wait
  $log = Get-Content (Join-Path $radice "build-win.log") -Tail 60
  $errs = $log | Select-String 'error C|error:|FAILED'
  if ($errs -or -not ($log -match 'FINE_BUILD_0')) {
    Write-Host "COMPILAZIONE FALLITA ($([int]$sw.Elapsed.TotalSeconds) s). Errori:" -ForegroundColor Red
    ($log | Select-String 'error' | Select-Object -First 15 | ForEach-Object { $_.Line.Trim() }) | ForEach-Object { Write-Host "  $_" }
    exit 1
  }
  Write-Host ("compilato in {0:N0} s" -f $sw.Elapsed.TotalSeconds)
}

function Prova([string]$file, [string]$etichetta) {
  $json = Join-Path $env:TEMP ("mago_" + [guid]::NewGuid().ToString('N') + ".json")
  $out = & $exe $file "iterations=$Iterazioni" "threads=4" "max_time=120" "json2=$json" "html=" 2>&1
  $warn = $out | Select-String -Pattern "Unknown action|can't find|Warning|Error:|error:|Invalid|invalid" |
          Where-Object { $_ -notmatch "Unknown option '(server|legacy_talents|region|role|professions)'" } |
          Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }
  if (-not (Test-Path $json)) {
    Write-Host ("{0,-28} NESSUN RISULTATO (probabile crash o profilo non valido)" -f $etichetta) -ForegroundColor Red
    $out | Select-Object -Last 4 | ForEach-Object { Write-Host "     $_" }
    return
  }
  $d = Get-Content $json -Raw | ConvertFrom-Json
  Remove-Item $json -Force -ErrorAction SilentlyContinue
  $p = $d.sim.players[0]; $cd = $p.collected_data
  $dps = 0.0; if ($cd.dps -and $null -ne $cd.dps.mean) { $dps = [double]$cd.dps.mean }
  $fl = 0.0; if ($cd.fight_length) { $fl = [double]$cd.fight_length.mean }; if ($fl -le 0) { $fl = 1 }
  $wt = 0.0; if ($cd.waiting_time) { $wt = [double]$cd.waiting_time.mean }
  $fermo = 100 * $wt / $fl
  if ($dps -le 0) {
    Write-Host ("{0,-28} NESSUN DANNO (il modulo non lancia incantesimi o il profilo non e' valido)" -f $etichetta) -ForegroundColor Red
    return
  }
  $az = @($p.stats | Where-Object { $_.portion_aps -and $_.portion_aps.mean -gt 0 } |
          Sort-Object { -$_.portion_aps.mean } | Select-Object -First 5 |
          ForEach-Object { "{0}:{1:N1}" -f $_.name, $_.portion_aps.mean }) -join ', '
  $colore = if ($dps -le 0) { 'Red' } elseif ($fermo -gt 40) { 'Yellow' } else { 'Green' }
  Write-Host ("{0,-28} DPS {1,8:N1}  fermo {2,3:N0}%  {3}" -f $etichetta, $dps, $fermo, $az) -ForegroundColor $colore
  $warn | ForEach-Object { Write-Host "     ! $_" -ForegroundColor Yellow }
}

Write-Host "== Mago nudo (rotazione predefinita), livelli 10/20/40/60"
foreach ($lv in 10, 20, 40, 60) {
  $f = Join-Path $env:TEMP "mago_nudo_$lv.simc"
  Set-Content $f "mage=`"X`"`nlevel=$lv`nrace=human"
  Prova $f "mago nudo lv$lv"
}

$dir = Join-Path $radice "profiles\Mage"
if (Test-Path $dir) {
  Write-Host "== Profili in profiles\Mage"
  Get-ChildItem $dir -Filter *.simc | Sort-Object Name | ForEach-Object { Prova $_.FullName $_.BaseName }
} else {
  Write-Host "(nessuna cartella profiles\Mage ancora: crea i profili di prova lì)"
}
Write-Host "Legenda: verde = fa danno e agisce; giallo = fermo >40% o avvisi; rosso = nessun danno o crash."
