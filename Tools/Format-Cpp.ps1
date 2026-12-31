# Format first-party C++ with the appropriate header or implementation style.
[CmdletBinding()]
param(
    [switch]$Check,
    [string]$ClangFormatPath = 'clang-format'
)

$ErrorActionPreference = 'Stop'
$RepoRoot = Split-Path -Parent $PSScriptRoot
$formatter = (Get-Command $ClangFormatPath -CommandType Application).Source
$headerStyle = '{BasedOnStyle: InheritParentConfig, AllowShortFunctionsOnASingleLine: All, ColumnLimit: 120, BreakTemplateDeclarations: Yes}'
$sourceStyle = "file:$RepoRoot/.clang-format"

Push-Location $RepoRoot
try {
    $files = @(git -c core.quotepath=false ls-files --cached --others --exclude-standard -- LoomEngine Sandbox Templates Tools |
        Where-Object { $_ -match '\.(cpp|h|hpp|inl|cc|cxx)$' } |
        Sort-Object -Unique)
    if ($LASTEXITCODE -ne 0) { throw 'Could not enumerate first-party C++ files.' }

    $failed = @()
    foreach ($file in $files) {
        $style = if ($file -match '\.(h|hpp|inl)$') { $headerStyle } else { $sourceStyle }
        if ($Check) {
            & $formatter "--style=$style" --dry-run --Werror $file
        } else {
            & $formatter "--style=$style" -i $file
        }
        if ($LASTEXITCODE -ne 0) { $failed += $file }
    }
    if ($failed.Count -gt 0) {
        throw "C++ formatting failed for $($failed.Count) file(s): $($failed -join ', ')"
    }
    if ($Check) {
        Write-Host "Formatting check passed for $($files.Count) C++ files."
    } else {
        Write-Host "Formatted $($files.Count) C++ files."
    }
}
finally {
    Pop-Location
}
