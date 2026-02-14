Param(
    [switch]$Clean
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Invoke-CL {
    param([string[]]$Argv)
    & cl @Argv
}

function Invoke-GCC {
    param([string[]]$Argv)
    & gcc @Argv
}

if ($Clean) {
    Get-ChildItem -Include '*.obj','*.exe' -Path . -Recurse | Remove-Item -Force -ErrorAction SilentlyContinue
}

$useCL = $false
try { $null = & cl 2>$null; $useCL = $true } catch {}
if (-not $useCL) { try { $null = & gcc --version 2>$null } catch { throw 'Neither cl nor gcc found in PATH.' } }

if ($useCL) {
    Write-Host 'Building with MSVC cl'
    $defs = '/nologo','/O2','/D','LITTLE_ENDIAN'
    Invoke-CL @($defs + 'LOKI89.C','LOKICERT.C','/Fe:cert89.exe')
    Invoke-CL @($defs + 'LOKI91.C','LOKICERT.C','/Fe:cert91.exe')
    Invoke-CL @($defs + 'LOKI89.C','LOKI89CLI.C','/Fe:loki89.exe')
    Invoke-CL @($defs + 'LOKI91.C','LOKI91CLI.C','/Fe:loki91.exe')
} else {
    Write-Host 'Building with MinGW gcc'
    $defs = @('-O2','-DLITTLE_ENDIAN')
    $a1 = @($defs) + @('-x','c','LOKI89.C','LOKICERT.C','-o','cert89.exe')
    $a2 = @($defs) + @('-x','c','LOKI91.C','LOKICERT.C','-o','cert91.exe')
    $a3 = @($defs) + @('-x','c','LOKI89.C','LOKI89CLI.C','-o','loki89.exe')
    $a4 = @($defs) + @('-x','c','LOKI91.C','LOKI91CLI.C','-o','loki91.exe')
    Invoke-GCC $a1
    Invoke-GCC $a2
    Invoke-GCC $a3
    Invoke-GCC $a4
}

Write-Host 'Build complete.'


