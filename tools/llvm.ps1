$ErrorActionPreference = 'Stop'
$tool = 'llvm-mingw-20251021-ucrt-x86_64'
$zip = Join-Path $env:RUNNER_TEMP "$tool.zip"
Invoke-WebRequest "https://github.com/mstorsjo/llvm-mingw/releases/download/20251021/$tool.zip" -OutFile $zip
if ((Get-FileHash $zip).Hash -ne '0a0ce4733b54de8c4858ecfc2a08447de57728dccf9fbf7fcba3ce7e0d0c6af8') { throw 'Toolchain digest mismatch' }
Expand-Archive $zip $env:RUNNER_TEMP
"$env:RUNNER_TEMP\$tool\bin" >> $env:GITHUB_PATH
