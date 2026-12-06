# Regenerate every harness output: drawings/*.svg + *.png (one per cables/*.yml), the three system overviews,
# cut_list.md / cut_list.csv and labels.md / labels.html.
#
#   pwsh hardware/harness/render.ps1
#
# Makes a venv in tools/harness-venv (gitignored) with the pinned packages in requirements.txt on first run.
# Needs Graphviz `dot`: on PATH, in "C:\Program Files\Graphviz\bin", or the zip unpacked to
# "%LOCALAPPDATA%\Programs\Graphviz\bin" (no admin needed; see README.md).
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$repo = (Resolve-Path (Join-Path $here '..\..')).Path
$venv = Join-Path $repo 'tools\harness-venv'
$py = Join-Path $venv 'Scripts\python.exe'

if (-not (Test-Path $py)) {
    Write-Host "Creating $venv"
    python -m venv $venv
    & $py -m pip install --quiet -r (Join-Path $here 'requirements.txt')
}

if (-not (Get-Command dot -ErrorAction SilentlyContinue)) {
    foreach ($cand in @("$env:ProgramFiles\Graphviz\bin", "$env:LOCALAPPDATA\Programs\Graphviz\bin")) {
        if (Test-Path (Join-Path $cand 'dot.exe')) { $env:PATH = "$cand;$env:PATH"; break }
    }
}
if (-not (Get-Command dot -ErrorAction SilentlyContinue)) {
    throw "Graphviz 'dot' not found. Install it: winget install --id Graphviz.Graphviz -e (admin), or unzip the Windows build to $env:LOCALAPPDATA\Programs\Graphviz"
}

& $py (Join-Path $here 'render.py')
if ($LASTEXITCODE -ne 0) { throw "render.py failed ($LASTEXITCODE)" }
