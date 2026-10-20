param([Parameter(Mandatory)][string]$Directory, [string]$ReferenceDirectory)
$ErrorActionPreference = 'Stop'
$rows = @(Import-Csv -LiteralPath (Join-Path $Directory 'summary.csv'))
$frames = @(Import-Csv -LiteralPath (Join-Path $Directory 'frames.csv'))
if ($rows.Count -ne 36 -or $frames.Count -ne 21600) { throw 'Expected 36 conditions and 21600 frames.' }
$reference = @{}
if ($ReferenceDirectory) {
    foreach ($row in (Import-Csv -LiteralPath (Join-Path $ReferenceDirectory 'frames.csv'))) {
        $reference["$($row.mode)/$($row.workload)/$($row.count)/$($row.repeat)/$($row.frame)"] = "$($row.checksum)/$($row.replacements)"
    }
    if ($reference.Count -ne 21600) { throw 'Reference frame keys are incomplete or duplicated.' }
}
$keys = [Collections.Generic.HashSet[string]]::new()
$states = @{}
foreach ($row in $frames) {
    $key = "$($row.mode)/$($row.workload)/$($row.count)/$($row.repeat)/$($row.frame)"
    if (-not $keys.Add($key)) { throw "Duplicate frame: $key" }
    $state = "$($row.checksum)/$($row.replacements)"
    if ($ReferenceDirectory -and $reference[$key] -ne $state) { throw "Reference state mismatch: $key" }
    $stateKey = "$($row.workload)/$($row.count)/$($row.repeat)/$($row.frame)"
    if ($states.ContainsKey($stateKey) -and $states[$stateKey] -ne $state) { throw "Cross-mode state mismatch: $key" }
    $states[$stateKey] = $state
    foreach ($column in @('snapshot_us','requests_us','update_us','commit_us','total_us')) {
        $number = [double]::Parse($row.$column, [Globalization.CultureInfo]::InvariantCulture)
        if (-not [double]::IsFinite($number) -or $number -lt 0) { throw "Invalid timing: $key/$column" }
    }
}
foreach ($row in $rows) {
    $expected = if ($row.mode -eq 'pool') { 0 } elseif ($row.workload -eq 'steady') { 600 * [int]$row.count / 16 } else { 10 * [int]$row.count }
    if ([int]$row.entity_allocations -ne $expected -or [int]$row.entity_frees -ne $expected) { throw 'Allocation/free counts differ from workload.' }
    if ([int]$row.rejected_spawns -ne 0 -or [int]$row.rejected_destroys -ne 0) { throw 'Unexpected rejected command.' }
    if ([int]$row.frames -ne 600) { throw 'Invalid sample count.' }
}
Write-Output 'PASS: 36 conditions, 21600 unique frames, deterministic state agreement, allocation/free counts, finite nonnegative timings.'
