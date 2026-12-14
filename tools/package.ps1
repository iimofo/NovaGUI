param([string]$Bridge='build/unicode-release', [string]$Output='build/release')
$ErrorActionPreference='Stop'
$version='2.0.0-beta.1'
$base="NovaGUI-$version"
$commit=git rev-parse HEAD
if ($LASTEXITCODE -or (git status --porcelain)) { throw 'Commit the candidate first' }
if (Test-Path $Output) { throw "Choose a new output directory to avoid stale files" }
$dest=(New-Item -ItemType Directory -Path $Output).FullName
$work=(New-Item -ItemType Directory -Path "build/stage-$([guid]::NewGuid())").FullName
function Install-Component($dir,$prefix,$component) {
    cmake --install $dir --prefix $prefix --component $component
    if ($LASTEXITCODE) { throw "Install failed $dir" }
}
function Save-Kit($folder,$name) {
    $notice="$folder/share/NovaGUI"
    New-Item -ItemType Directory -Force -Path $notice | Out-Null
    Copy-Item LICENSE,THIRD_PARTY.md,RELEASE_NOTES.md,PHASE7.md,PHASE6.md,RELEASE_CHECKLIST.md -Destination $notice
    Copy-Item licenses -Destination $notice -Recurse -Force
    Copy-Item assets/fonts/OFL-NotoSans.txt "$notice/licenses/"
    $commit | Set-Content "$notice/REVISION" -Encoding ascii
    $entries=@('GLFW@3.4','FreeType@2.15.0','HarfBuzz@12.3.2','utf8proc@2.11.0','SheenBidi@3.1.0','stb_image@2.30','LLVM-MinGW@20251021','NotoSans@embedded')
    if ($name -eq 'experimental-mcp') { $entries+='nlohmann-json@3.12.0' }
    $components=foreach($entry in $entries) {
        $lib,$ver=$entry.Split('@')
        @{type='library';name=$lib;version=$ver}
    }
    $components+=@{type='file';name='NotoSans.ttf';hashes=@(@{alg='SHA-256';content=(Get-FileHash assets/fonts/NotoSans.ttf).Hash})}
    $imports=foreach($exe in Get-ChildItem $folder -Recurse -Filter '*.exe'){
        $dump=llvm-objdump -p $exe.FullName
        if ($LASTEXITCODE) { throw 'Import check failed' }
        foreach($line in $dump | Select-String 'DLL Name:'){
            $dll=($line.Line -split 'DLL Name: ')[1].Trim()
            if ($dll -match 'libc\+\+|libunwind|libwinpthread|libgcc|libstdc|glfw|clang_rt') {throw "Unexpected DLL $dll"}
            "$($exe.Name) $dll"
        }
    }
    if($imports){$imports | Set-Content "$notice/imports.txt" -Encoding ascii}
    $bom=@{bomFormat='CycloneDX';specVersion='1.5';version=1;
        metadata=@{component=@{type='framework';name='NovaGUI';version=$version}};
        components=$components} | ConvertTo-Json -Depth 10
    [IO.File]::WriteAllText("$notice/sbom.cdx.json",$bom)
    tar -a -cf "$dest/$base-windows-x64-$name.zip" -C $folder .
    if ($LASTEXITCODE) { throw 'Archive failed' }
}
foreach($config in 'debug','release'){
    Install-Component "build/sdk-$config" "$work/$config" Unspecified
    Save-Kit "$work/$config" "sdk-$config"
}
Install-Component build/sdk-release "$work/apps" Examples
Save-Kit "$work/apps" 'applications'
Install-Component $Bridge "$work/bridge" MCP
Install-Component $Bridge "$work/optional" Examples
Copy-Item "$work/optional/bin/novagui_widget_gallery.exe" "$work/bridge/bin"
Save-Kit "$work/bridge" 'experimental-mcp'
git archive --format=zip "--prefix=$base/" "-o" "$dest/$base-source.zip" HEAD
if($LASTEXITCODE){throw 'Source archive failed'}
Get-ChildItem $dest -File | Sort-Object Name | ForEach-Object {
    "$((Get-FileHash $_.FullName).Hash.ToLowerInvariant())  $($_.Name)"
} | Set-Content "$dest/SHA256SUMS" -Encoding ascii
