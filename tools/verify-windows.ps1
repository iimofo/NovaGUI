param([Parameter(Mandatory)][string]$Directory)
# Run in an interactive desktop session after extracting an application ZIP.
$ErrorActionPreference = 'Stop'
$bin = (Resolve-Path (Join-Path $Directory 'bin')).Path
$previous = $env:Path
try {
    $env:Path = "$env:SystemRoot\System32;$env:SystemRoot"
    foreach ($name in 'demo','showcase','unicode_showcase','layout_showcase','widget_gallery') {
        $app = Join-Path $bin "novagui_$name.exe"
        $process = Start-Process -FilePath $app -WorkingDirectory $bin -WindowStyle Hidden -PassThru
        try {
            for ($i=0; $i -lt 100; ++$i) {
                Start-Sleep -Milliseconds 100
                $process.Refresh()
                if ($process.HasExited) { throw "$name startup failed $($process.ExitCode)" }
                if ($process.MainWindowTitle -match '^(NovaGUI|TinyGUI) ') { break }
            }
            Start-Sleep -Milliseconds 700
            $process.Refresh()
            if (!$process.MainWindowHandle -or !$process.Responding -or $process.MainWindowTitle -notmatch '^(NovaGUI|TinyGUI) ') {
                throw "No responsive application window for $name"
            }
            $title = $process.MainWindowTitle
            if (!$process.CloseMainWindow() -or !$process.WaitForExit(8000) -or $process.ExitCode) {
                throw "$name failed to shut down"
            }
            "PASS $title"
        } finally {
            if (!$process.HasExited) { $process.Kill() }
            $process.Dispose()
        }
    }
} finally {
    $env:Path = $previous
}
