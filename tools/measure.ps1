param([Parameter(Mandatory)][string]$Minimal, [Parameter(Mandatory)][string]$Gallery,
      [Parameter(Mandatory)][string]$BridgeGallery, [int]$Runs = 20)
$ErrorActionPreference = 'Stop'
$apps = @(
    @{name='minimal'; path=$Minimal},
    @{name='gallery'; path=$Gallery},
    @{name='bridge'; path=$BridgeGallery; flag='--mcp-readonly'}
)
$results = foreach ($app in $apps) {
    $file = (Resolve-Path $app.path).Path
    $options = @{FilePath=$file; WorkingDirectory=(Split-Path $file); WindowStyle='Hidden'; PassThru=$true}
    if ($app.flag) { $options.ArgumentList=$app.flag }
    for ($i=0; $i -le $Runs; $i++) {
        $timer = [Diagnostics.Stopwatch]::StartNew()
        $process = Start-Process @options
        try {
            do {
                Start-Sleep -Milliseconds 5
                $process.Refresh()
                if ($process.HasExited -or $timer.Elapsed.TotalSeconds -gt 15) { throw "Window unavailable $file" }
            } until ($process.MainWindowHandle -and $process.MainWindowTitle -like "NovaGUI *" -and $process.Responding)
            $elapsed = $timer.Elapsed.TotalMilliseconds
            Start-Sleep -Milliseconds 250
            if ($i -eq $Runs) {
                Start-Sleep -Seconds 2
                $process.Refresh()
                $cpu = $process.TotalProcessorTime
                $interval = [Diagnostics.Stopwatch]::StartNew()
                $gpu = foreach ($j in 1..5) {
                    Start-Sleep -Seconds 1
                    $engines = Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter "Name LIKE 'pid_$($process.Id)_%'" |
                        Where-Object { $_.Name -like '*engtype_3D' }
                    if ($engines) { ($engines | Measure-Object UtilizationPercentage -Maximum).Maximum }
                }
                $process.Refresh()
                $percent = ($process.TotalProcessorTime - $cpu).TotalSeconds * 100 / $interval.Elapsed.TotalSeconds
                [pscustomobject]@{app=$app.name; cpu_one_core=$percent; working_set=$process.WorkingSet64;
                    gpu3D=($gpu | Measure-Object -Average).Average; samples=@($gpu).Count}
            }
            if ($i -gt 0) { [pscustomobject]@{app=$app.name; run=$i; window_ms=$elapsed} }
        } finally {
            if (!$process.HasExited) {
                if (!$process.CloseMainWindow() -or !$process.WaitForExit(8000)) {
                    $process.Kill()
                    throw "Failed to close $file"
                }
            }
            if ($process.ExitCode -ne 0) { throw "Exit $($process.ExitCode) in $file" }
        }
    }
}
$results | ConvertTo-Json
