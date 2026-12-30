# Run the ESE unit test programs found in a build output directory, all of them
# or the ones given with -Tests.
# Each program runs with a time limit, its output goes to <name>.log next to it.
# The script fails if any program fails or times out. A failed program is run
# again under cdb, if the Windows SDK has it, to show the stack, and the stacks
# of a program that times out are shown before it is killed.

param(
    [Parameter(Mandatory = $true)][string]$BinDir,
    [string]$Arch = 'x64',
    [int]$TimeoutMinutes = 30,
    [string[]]$Tests = @(
        'SYNCUNIT', 'COLLECTIONUNIT', 'STATUNIT', 'oslayerunit', 'CcLayerUnit',
        'IterQueryUnit', 'RESMGRUNIT', 'RESMGREMULATORUNIT', 'embeddedunittest',
        'BookStoreSample'
    )
)

$BinDir = (Resolve-Path $BinDir).Path
$failed = @()
$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\$(if ($Arch -eq 'Win32') { 'x86' } else { 'x64' })\cdb.exe"
if (-not (Test-Path $cdb)) { $cdb = $null }
foreach ($name in $Tests) {
    $exe = Join-Path $BinDir "$name.exe"
    if (-not (Test-Path $exe)) {
        Write-Host "::warning::$name.exe was not built"
        continue
    }
    $log = Join-Path $BinDir "$name.log"
    Write-Host "::group::$name"
    # Windows PowerShell 5.1 can return from Start-Process after the test has
    # exited. Process.Start keeps the original handle so ExitCode stays available.
    $start = [System.Diagnostics.ProcessStartInfo]@{
        FileName = $exe
        WorkingDirectory = $BinDir
        UseShellExecute = $false
        RedirectStandardOutput = $true
        RedirectStandardError = $true
    }
    $stdout = $stderr = $proc = $null
    try {
        $stdout = [IO.File]::Create($log)
        $stderr = [IO.File]::Create("$log.err")
        $timeout = $TimeoutMinutes * 60 * 1000
        $timer = [Diagnostics.Stopwatch]::StartNew()
        $proc = [System.Diagnostics.Process]::Start($start)
        # Drain both pipes concurrently so a full pipe cannot block the test.
        $outTask = $proc.StandardOutput.BaseStream.CopyToAsync($stdout)
        $errTask = $proc.StandardError.BaseStream.CopyToAsync($stderr)
        if (-not $proc.WaitForExit($timeout)) {
            if ($cdb) {
                # show where it hangs: the stacks of all its threads
                Write-Host "::group::$name stacks"
                & $cdb -pv -p $proc.Id -lines -y $BinDir -c '~*kn 40; q' 2>&1 | Select-Object -Last 400
                Write-Host "::endgroup::"
            }
            $proc.Kill()
            $result = 'timeout'
        } else {
            $result = $proc.ExitCode
        }
        # A child process may still hold a pipe open after the test exits.
        $remaining = [Math]::Max(0L, $timeout - $timer.ElapsedMilliseconds)
        if (-not [Threading.Tasks.Task]::WaitAll(@($outTask, $errTask), [int]$remaining)) {
            $result = 'timeout'
        }
    } finally {
        if ($proc) { $proc.Dispose() }
        if ($stderr) { $stderr.Dispose() }
        if ($stdout) { $stdout.Dispose() }
    }
    Get-Content $log, "$log.err" -ErrorAction SilentlyContinue | Select-Object -Last 200
    Write-Host "::endgroup::"
    Write-Host "$name : $result"
    if ($result -ne 0) {
        $failed += "$name ($result)"
        if ($cdb -and $result -ne 'timeout') {
            # run it again under the debugger to see where it fails
            Write-Host "::group::$name under cdb"
            Push-Location $BinDir
            # the tests raise and handle access violations and C++ exceptions on purpose,
            # stop only on the unhandled ones
            & $cdb -g -G -xd av -xd eh -lines -y $BinDir -c '.lastevent; .ecxr; kn 50; q' $exe 2>&1 |
                Select-Object -Last 120
            Pop-Location
            Write-Host "::endgroup::"
        }
    }
}

if ($failed.Count) {
    Write-Host "::error::Failed: $($failed -join ', ')"
    exit 1
}
