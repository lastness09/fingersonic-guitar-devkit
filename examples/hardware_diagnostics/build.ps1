param([string]$Cli = 'arduino-cli', [ValidateSet('A','B')][string]$Hardware = 'A')
$ErrorActionPreference = 'Stop'
$board = 'esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=cdc,CPUFreq=240,FlashMode=qio,FlashSize=16M,PartitionScheme=custom,DebugLevel=none,PSRAM=opi,LoopCore=1,EventsCore=1'
$modelValue = if ($Hardware -eq 'B') { 2 } else { 1 }
$buildDir = Join-Path $PSScriptRoot ('build/' + $Hardware)
& $Cli compile --fqbn $board --build-property "compiler.cpp.extra_flags=-DFINGERSONIC_HW_MODEL=$modelValue" --build-path $buildDir $PSScriptRoot
if ($LASTEXITCODE -ne 0) { throw 'Diagnostics compilation failed.' }
$bin = Get-Item -LiteralPath (Join-Path $buildDir 'hardware_diagnostics.ino.bin')
if ($bin.Length -le 0 -or $bin.Length -gt 0x200000) { throw 'Application must fit the 2 MiB App0 partition.' }
Write-Host ('App0 hardware {0}: {1}, {2} bytes' -f $Hardware, $bin.FullName, $bin.Length)
Get-FileHash -LiteralPath $bin.FullName -Algorithm SHA256
