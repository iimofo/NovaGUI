param([string]$Bridge='build/mcp', [string]$Output='build/release')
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
function Write-Inventory($folder,$name,$path) {
    # SHA-256 values identify the source archives pinned by CMake.
    $pins = (Get-Content CMakeLists.txt,mcp/CMakeLists.txt -Raw) -join "`n"
    $components = foreach ($line in Get-Content "$PSScriptRoot/components.txt") {
        $lib,$ver,$terms,$hash = $line.Split('|')
        if ($lib -eq 'nlohmann-json' -and $name -notin 'experimental-mcp','source') { continue }
        if ($lib -eq 'LLVM-MinGW' -and $name -eq 'source') { continue }
        $item = @{type='library';name=$lib;version=$ver;'bom-ref'=$lib
                  licenses=@(@{license=@{name=$terms}})}
        if ($hash) {
            $tag = if ($lib -eq 'FreeType') { 'VER-' + $ver.Replace('.', '-') } else { $ver }
            if (!$pins.Contains($hash) -or !$pins.Contains($tag)) { throw "Check pin for $lib" }
            $item.hashes=@(@{alg='SHA-256';content=$hash})
        }
        if ($lib -eq 'SheenBidi') {
            $sha = 'ad1e91b4fc0f70480bd817931c05699837b1b7fb'
            if (!$pins.Contains($sha)) { throw 'Check SheenBidi revision' }
            $item.externalReferences=@(@{type='vcs';url="https://github.com/Tehreer/SheenBidi/tree/$sha"})
        }
        $item
    }
    $components += foreach ($file in 'assets/fonts/NotoSans.ttf','stb_image.h') {
        $terms = if ($file -like '*.ttf') { 'OFL-1.1' } else { 'MIT' }
        @{type='file';name=$file;'bom-ref'="input:$file";licenses=@(@{license=@{id=$terms}})
          hashes=@(@{alg='SHA-256';content=(Get-FileHash $file).Hash})}
    }
    $components += foreach ($file in Get-ChildItem $folder -Recurse -Force -File | Sort-Object FullName) {
        $relative = $file.FullName.Substring($folder.Length+1).Replace('\','/')
        @{type='file';name=$relative;'bom-ref'="file:$relative"
          hashes=@(@{alg='SHA-256';content=(Get-FileHash -LiteralPath $file.FullName).Hash})}
    }
    $bom=@{bomFormat='CycloneDX';specVersion='1.5';version=1
        metadata=@{component=@{type='framework';name="NovaGUI-$name";version=$version;'bom-ref'='NovaGUI'
            licenses=@(@{license=@{id='MIT'}});properties=@(@{name='novagui:revision';value=$commit})}}
        components=$components
        dependencies=@(@{ref='NovaGUI';dependsOn=@($components.'bom-ref')})}
    [IO.File]::WriteAllText($path,($bom | ConvertTo-Json -Depth 12))
}
function Save-Kit($folder,$name) {
    $notice="$folder/share/NovaGUI"
    New-Item -ItemType Directory -Force -Path $notice | Out-Null
    Copy-Item LICENSE,THIRD_PARTY.md,RELEASE_NOTES.md,PHASE7.md,PHASE6.md,RELEASE_CHECKLIST.md -Destination $notice
    Copy-Item licenses -Destination $notice -Recurse -Force
    Copy-Item assets/fonts/OFL-NotoSans.txt "$notice/licenses/"
    $commit | Set-Content "$notice/REVISION" -Encoding ascii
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
    Write-Inventory $folder $name "$notice/sbom.cdx.json"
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
git archive --format=tar "--prefix=$base/" -o "$work/source.tar" HEAD
if($LASTEXITCODE){throw 'Source archive failed'}
tar -xf "$work/source.tar" -C $work
if($LASTEXITCODE){throw 'Source staging failed'}
Write-Inventory "$work/$base" 'source' "$work/$base/sbom.cdx.json"
tar -a -cf "$dest/$base-source.zip" -C $work $base
if($LASTEXITCODE){throw 'Source ZIP failed'}
Get-ChildItem $dest -File | Sort-Object Name | ForEach-Object {
    "$((Get-FileHash $_.FullName).Hash.ToLowerInvariant())  $($_.Name)"
} | Set-Content "$dest/SHA256SUMS" -Encoding ascii
