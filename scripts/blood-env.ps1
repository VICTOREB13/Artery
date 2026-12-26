# Artery Blood toolchain environment loader (Windows x86_64-pc-windows-msvc)
# Configures Blood v0.0.23, Scoop LLVM 23.x, and user-space xwin MSVC CRT + Windows SDK.

$bloodBin = Join-Path $env:LOCALAPPDATA "Programs\Blood\bin"
$llvmBin  = Join-Path $env:USERPROFILE "scoop\apps\llvm\current\bin"
$sdkRoot  = Join-Path $env:LOCALAPPDATA "Artery\winsdk"

$pathParts = @($bloodBin, $llvmBin) | Where-Object { Test-Path $_ }
if ($pathParts.Count -gt 0) {
    $env:Path = ($pathParts -join ";") + ";" + $env:Path
}

$includeDirs = @(
    "$sdkRoot\crt\include",
    "$sdkRoot\sdk\include\ucrt",
    "$sdkRoot\sdk\include\um",
    "$sdkRoot\sdk\include\shared",
    "$sdkRoot\sdk\include\winrt"
) | Where-Object { Test-Path $_ }

$libDirs = @(
    "$sdkRoot\crt\lib\x64",
    "$sdkRoot\sdk\lib\ucrt\x64",
    "$sdkRoot\sdk\lib\um\x64"
) | Where-Object { Test-Path $_ }

if ($includeDirs.Count -gt 0) {
    $env:INCLUDE = $includeDirs -join ";"
}
if ($libDirs.Count -gt 0) {
    $env:LIB     = $libDirs -join ";"
    $env:LIBPATH = $env:LIB
}
