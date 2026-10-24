# Dry-run check that Run-Playtest.ps1 never deletes a folder it did not create.
# Run: powershell -NoProfile -ExecutionPolicy Bypass -File Test-RunPlaytestOut.ps1
$ErrorActionPreference = 'Stop'
$script:target = Join-Path $PSScriptRoot '..\Run-Playtest.ps1'
$tmp = Join-Path ([IO.Path]::GetTempPath()) ("cp-out-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tmp | Out-Null
$script:fail = 0
function Check($name, $cond) { if ($cond) { Write-Host "PASS $name" } else { Write-Host "FAIL $name"; $script:fail++ } }
function Run($out) {
    $o = & powershell -NoProfile -ExecutionPolicy Bypass -File $script:target -Out $out -CheckOutOnly 2>&1 | Out-String
    return @{ Code = $LASTEXITCODE; Text = $o }
}
try {
    $scratch = Join-Path $tmp 'scratch'
    New-Item -ItemType Directory -Path $scratch | Out-Null
    Set-Content (Join-Path $scratch 'precious.txt') 'keep'
    $r = Run $scratch
    Check 'non-empty folder without marker is refused (exit 2)' (($r.Code -eq 2) -and ($r.Text -match 'REFUSED'))
    Check 'refused folder content untouched' (Test-Path (Join-Path $scratch 'precious.txt'))

    $own = Join-Path $tmp 'own'
    New-Item -ItemType Directory -Path $own | Out-Null
    Set-Content (Join-Path $own '.cp-playtest-out') 'x'
    Set-Content (Join-Path $own 'results.json') '{}'
    $r = Run $own
    Check 'folder with the marker is accepted' (($r.Code -eq 0) -and ($r.Text -match 'OUT-OK'))

    $empty = Join-Path $tmp 'empty'
    New-Item -ItemType Directory -Path $empty | Out-Null
    $r = Run $empty
    Check 'empty folder is accepted' ($r.Code -eq 0)

    $r = Run (Join-Path $tmp 'new-name')
    Check 'missing folder is accepted' ($r.Code -eq 0)
    Check 'dry run creates nothing' (-not (Test-Path (Join-Path $tmp 'new-name')))
}
finally { Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue }
if ($script:fail -gt 0) { Write-Host "$($script:fail) FAILED"; exit 1 } else { Write-Host 'ALL PASSED' }
