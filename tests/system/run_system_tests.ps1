param(
    [string]$Exe = "build\afrm.exe",
    [int]$TimeoutSeconds = 5
)

$ErrorActionPreference = "Stop"
$work = Join-Path $env:TEMP "afrm_system_tests"
New-Item -ItemType Directory -Force -Path $work | Out-Null

$typical = "275`n90`n0`n0`n15`n"

$cases = @(
    @{ Id = "ST-01a"; Name = "Valid preset selection is accepted"; Input = "2`n$typical" + "1007.5`n";
       Contains = @("--- SIM-002"); Count = @{} },
    @{ Id = "ST-01b"; Name = "Selections 0, 5, 2.5 and 'a' are refused before 2 is accepted";
       Input = "0`n5`n2.5`na`n2`n$typical" + "1007.5`n";
       Contains = @("Please enter a whole number", "--- SIM-002"); Count = @{ "Please enter a number between 1 and 4" = 3 } },
    @{ Id = "ST-02a"; Name = "SIM-001 asks for fuel in 3 tanks"; Input = "1`n$typical" + "1000`n1000`n1000`n";
       Contains = @("--- SIM-001"); Count = @{ "Fuel in " = 3 } },
    @{ Id = "ST-02b"; Name = "SIM-002 asks for fuel in 1 tank"; Input = "2`n$typical" + "1000`n";
       Contains = @("--- SIM-002"); Count = @{ "Fuel in " = 1 } },
    @{ Id = "ST-02c"; Name = "SIM-003 asks for fuel in 4 tanks"; Input = "3`n$typical" + "1000`n1000`n1000`n1000`n";
       Contains = @("--- SIM-003"); Count = @{ "Fuel in " = 4 } },
    @{ Id = "ST-02d"; Name = "SIM-004 asks for fuel in 1 tank"; Input = "4`n$typical" + "1000`n";
       Contains = @("--- SIM-004"); Count = @{ "Fuel in " = 1 } },
    @{ Id = "ST-03a"; Name = "Distance 0 and 10800.1 refused, 10800 accepted";
       Input = "2`n0`n10800.1`n10800`n90`n0`n0`n15`n5000`n";
       Contains = @("--- SIM-002"); Count = @{ "between 1 and 10800" = 2 } },
    @{ Id = "ST-03b"; Name = "Heading -0.1 and 360.1 refused, 360 accepted";
       Input = "2`n275`n-0.1`n360.1`n360`n0`n0`n15`n5000`n";
       Contains = @("--- SIM-002"); Count = @{ "between 0 and 360" = 2 } },
    @{ Id = "ST-03c"; Name = "Wind speed 200.1 refused, 200 accepted";
       Input = "2`n275`n90`n200.1`n200`n0`n15`n5000`n";
       Contains = @("--- SIM-002"); Count = @{ "between 0 and 200" = 1 } },
    @{ Id = "ST-03d"; Name = "Temperature -60.1 and 50.1 refused, 50 accepted";
       Input = "2`n275`n90`n0`n0`n-60.1`n50.1`n50`n5000`n";
       Contains = @("--- SIM-002"); Count = @{ "between -60 and 50" = 2 } },
    @{ Id = "ST-03e"; Name = "Tank fuel 5000.1 refused, 5000 accepted";
       Input = "2`n$typical" + "5000.1`n5000`n";
       Contains = @("--- SIM-002"); Count = @{ "between 0 and 5000" = 1 } },
    @{ Id = "ST-04"; Name = "'abc' is refused at every prompt and the same prompt is shown again";
       Input = "abc`n2`nabc`n275`nabc`n90`nabc`n0`nabc`n0`nabc`n15`nabc`n1007.5`n";
       Contains = @("--- SIM-002"); Count = @{ "Please enter a number" = 7 } },
    @{ Id = "ST-05"; Name = "Program exits cleanly when input ends early (EOF)"; Input = "2`n275`n";
       Contains = @(); Count = @{} },
    @{ Id = "ST-06a"; Name = "All plan outputs are shown for a typical plan"; Input = "2`n$typical" + "1007.5`n";
       Contains = @("Headwind:", "Trip fuel:", "Contingency:", "Final reserve:", "Required:", "On board:", "Max range:", "Flight plan: VALID");
       Count = @{} },
    @{ Id = "ST-06b"; Name = "Shortfall is shown when there is not enough fuel"; Input = "2`n$typical" + "500`n";
       Contains = @("Not enough fuel - short by", "Flight plan: NOT VALID"); Count = @{} },
    @{ Id = "ST-06c"; Name = "Refuel amount is shown for a refuel-capable aircraft";
       Input = "3`n10800`n90`n0`n0`n15`n0`n0`n0`n0`n";
       Contains = @("Mid-flight refuel needed", "Flight plan: NOT VALID"); Count = @{} }
)

$passed = 0
$failed = 0
$rows = @()

foreach ($case in $cases) {
    $inFile = Join-Path $work "$($case.Id)_in.txt"
    $outFile = Join-Path $work "$($case.Id)_out.txt"
    [System.IO.File]::WriteAllText($inFile, $case.Input)

    $process = Start-Process -FilePath $Exe -RedirectStandardInput $inFile -RedirectStandardOutput $outFile `
        -NoNewWindow -PassThru
    $finished = $process.WaitForExit($TimeoutSeconds * 1000)
    if (-not $finished) {
        Stop-Process -Id $process.Id -Force
        $process.WaitForExit()
    }
    $output = if (Test-Path $outFile) { Get-Content $outFile -Raw } else { "" }

    $problems = @()
    if (-not $finished) { $problems += "did not exit within $TimeoutSeconds s" }
    elseif ($process.ExitCode -ne 0) { $problems += "exit code $($process.ExitCode)" }
    foreach ($text in $case.Contains) {
        if ($output -notlike "*$text*") { $problems += "missing '$text'" }
    }
    foreach ($text in $case.Count.Keys) {
        $found = ([regex]::Matches($output, [regex]::Escape($text))).Count
        if ($found -ne $case.Count[$text]) { $problems += "'$text' seen $found times, expected $($case.Count[$text])" }
    }

    if ($problems.Count -eq 0) {
        $passed++
        Write-Host "  PASS  $($case.Id)  $($case.Name)"
    } else {
        $failed++
        Write-Host "  FAIL  $($case.Id)  $($case.Name)  ($($problems -join '; '))"
    }
    $rows += [pscustomobject]@{
        id = $case.Id; test = $case.Name
        result = $(if ($problems.Count -eq 0) { "PASS" } else { "FAIL" })
        notes = ($problems -join "; ")
    }
}

New-Item -ItemType Directory -Force -Path "results" | Out-Null
$stamp = Get-Date -Format "yyyy-MM-dd_HH-mm-ss"
$rows | Export-Csv -NoTypeInformation -Path "results\system_results_$stamp.csv"

Write-Host ""
Write-Host "System tests: $passed / $($passed + $failed) passed, $failed failed"
Write-Host "Results saved to results\system_results_$stamp.csv"
if ($failed -gt 0) { exit 1 } else { exit 0 }
