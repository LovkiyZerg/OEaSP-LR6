$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$projRoot = Split-Path $here -Parent
$solutionRoot = Split-Path $projRoot -Parent
$outDir = Join-Path $here "out"

$exe = Join-Path $projRoot "x64\Release\lab06-system.exe"
if (-not (Test-Path $exe)) {
    $exeAlt = Join-Path $solutionRoot "x64\Release\lab06-system.exe"
    if (Test-Path $exeAlt) {
        $exe = $exeAlt
    } else {
        Write-Host "ERROR: lab06-system.exe not found." -ForegroundColor Red
        Write-Host "Looked in: $exe"
        Write-Host "And in:    $exeAlt"
        Write-Host "Build the solution (Release|x64) first." -ForegroundColor Yellow
        exit 1
    }
}

if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }

$failures = 0
$passes = 0

function Run-Test {
    param(
        [string]$Name,
        [string[]]$Argv,
        [int]$ExpectedExit,
        [string]$ExpectedPattern = ""
    )
    Write-Host "TEST: $Name"
    $output = & $exe @Argv 2>&1 | Out-String
    $exit = $LASTEXITCODE
    $ok = $true
    if ($exit -ne $ExpectedExit) {
        Write-Host "  FAIL: exit=$exit expected=$ExpectedExit" -ForegroundColor Red
        Write-Host "  Output: $output"
        $ok = $false
    }
    if ($ExpectedPattern -and ($output -notmatch $ExpectedPattern)) {
        Write-Host "  FAIL: output missing '$ExpectedPattern'" -ForegroundColor Red
        Write-Host "  Output: $output"
        $ok = $false
    }
    if ($ok) { Write-Host "  PASS" -ForegroundColor Green; $script:passes++ }
    else     { $script:failures++ }
}

$runId   = "autotest"
$root    = "HKCU\Software\OSiSP\Lab06\Student_008\Run_$runId"
$rootCyr = "HKCU\Software\OSiSP\Lab06\Student_008\Run_autotest_cyr"

Run-Test "Help"              @("--help")                                      0 "Usage"
Run-Test "No args"           @()                                             0 "Usage"
Run-Test "Unknown arg"       @("--bogus")                                    1 "Unknown argument"
Run-Test "Gen without id"    @("--gen-test-tree")                            1 "requires"
Run-Test "Gen latin"         @("--gen-test-tree","--run-id",$runId)          0 "Generated"
Run-Test "Gen cyrillic"      @("--gen-test-tree","--run-id","autotest_cyr","--cyrillic") 0 "Generated"

Run-Test "Depth 6"           @("--root",$root,"--pattern","target","--max-depth","6","--out",(Join-Path $outDir "d6.csv")) 0 "Found:"
Run-Test "Depth 2"           @("--root",$root,"--pattern","target","--max-depth","2","--out",(Join-Path $outDir "d2.csv")) 0 "Found:"
Run-Test "Depth 0"           @("--root",$root,"--pattern","target","--max-depth","0","--out",(Join-Path $outDir "d0.csv")) 0 "Found: 0"

Run-Test "Upper pattern"     @("--root",$root,"--pattern","TARGET","--max-depth","6","--out",(Join-Path $outDir "cu.csv")) 0 "Found:"
Run-Test "Mixed pattern"     @("--root",$root,"--pattern","TaRgEt","--max-depth","6","--out",(Join-Path $outDir "cm.csv")) 0 "Found:"

Run-Test "Cyrillic lower"    @("--root",$rootCyr,"--pattern","цель","--max-depth","6","--out",(Join-Path $outDir "cyr_l.csv")) 0 "Found:"
Run-Test "Cyrillic upper"    @("--root",$rootCyr,"--pattern","ЦЕЛЬ","--max-depth","6","--out",(Join-Path $outDir "cyr_u.csv")) 0 "Found:"

Run-Test "Missing root"      @("--pattern","x")                              1 "required"
Run-Test "Missing pattern"   @("--root",$root)                               1 "required"
Run-Test "Blank pattern"     @("--root",$root,"--pattern","   ")             1 "required"
Run-Test "Depth invalid"     @("--root",$root,"--pattern","x","--max-depth","abc") 1 ""
Run-Test "Depth too large"   @("--root",$root,"--pattern","x","--max-depth","999") 1 "too large"

Run-Test "Outside HKCU"      @("--root","HKCU\Software\Microsoft","--pattern","x") 1 "outside"
Run-Test "Sibling student"   @("--root","HKCU\Software\OSiSP\Lab06\Student_009\Run_x","--pattern","x") 1 "outside"
Run-Test "Parent area"       @("--root","HKCU\Software\OSiSP\Lab06","--pattern","x") 1 "outside"
Run-Test "Nonexistent root"  @("--root","HKCU\Software\OSiSP\Lab06\Student_008\Run_zzz_none","--pattern","x","--max-depth","2") 2 "FAIL"

$r1 = Join-Path $outDir "r1.csv"
$r2 = Join-Path $outDir "r2.csv"
$r3 = Join-Path $outDir "r3.csv"
Run-Test "Repro run 1"       @("--root",$root,"--pattern","target","--max-depth","6","--out",$r1) 0 ""
Run-Test "Repro run 2"       @("--root",$root,"--pattern","target","--max-depth","6","--out",$r2) 0 ""
Run-Test "Repro run 3"       @("--root",$root,"--pattern","target","--max-depth","6","--out",$r3) 0 ""

if ((Test-Path $r1) -and (Test-Path $r2) -and (Test-Path $r3)) {
    $h1 = (Get-FileHash $r1 -Algorithm MD5).Hash
    $h2 = (Get-FileHash $r2 -Algorithm MD5).Hash
    $h3 = (Get-FileHash $r3 -Algorithm MD5).Hash
    if ($h1 -ne $h2 -or $h1 -ne $h3) {
        Write-Host "TEST: Reproducibility - FAIL (hashes differ)" -ForegroundColor Red
        $script:failures++
    } else {
        Write-Host "TEST: Reproducibility - PASS" -ForegroundColor Green
        $script:passes++
    }
}

$cyrCsv = Join-Path $outDir "cyr_l.csv"
$latCsv = Join-Path $outDir "d6.csv"
if ((Test-Path $cyrCsv) -and (Test-Path $latCsv)) {
    $cyrCount = (Select-String -Path $cyrCsv -Pattern "^HKEY" -Encoding UTF8 | Measure-Object).Count
    $latCount = (Select-String -Path $latCsv -Pattern "^HKEY" -Encoding UTF8 | Measure-Object).Count
    if ($cyrCount -eq $latCount -and $cyrCount -gt 0) {
        Write-Host "TEST: Cyrillic count == Latin count ($cyrCount) - PASS" -ForegroundColor Green
        $script:passes++
    } else {
        Write-Host "TEST: Cyrillic/Latin counts - FAIL ($cyrCount vs $latCount)" -ForegroundColor Red
        $script:failures++
    }
}

Write-Host ""
Write-Host "Passed: $passes, Failed: $failures" -ForegroundColor $(if ($failures -eq 0) { "Green" } else { "Red" })
if ($failures -ne 0) { exit 1 }