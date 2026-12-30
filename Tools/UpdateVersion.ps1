[CmdletBinding()]
param([string]$Version, [string]$RepoRoot)
$ErrorActionPreference = 'Stop'
if (-not $RepoRoot) { $RepoRoot = Split-Path -Parent $PSScriptRoot }
$interactive = -not $PSBoundParameters.ContainsKey('Version')

function Invoke-LoomGit {
    $output = & git -C $RepoRoot @args
    if ($LASTEXITCODE -ne 0) { throw "Git failed: git $($args -join ' ')" }
    $output
}

try {
    Import-Module (Join-Path $PSScriptRoot 'Loom.Version.psm1') -Force
    $current = Get-LoomVersion -RepoRoot $RepoRoot
    Write-Host "=== Release Loom (current version $current) ===" -ForegroundColor Cyan
    Write-Host 'This will commit the version, push main to origin and publish a release tag.'
    while ($true) {
        $candidate = if ($interactive) { Read-Host 'Version to publish (major.minor.patch)' } else { $Version }
        $candidate = $candidate.Trim()
        $tag = "v$candidate"
        $message = "Release Loom $tag"
        $resume = $candidate -eq $current -and (Invoke-LoomGit log -1 --format=%s) -ceq $message
        try {
            if (-not $resume) { Assert-LoomVersionIncrease $candidate $current }
            break
        } catch [ArgumentException] {
            if (-not $interactive) { throw }
            Write-Host $_.Exception.Message -ForegroundColor Red
        }
    }

    if ((Invoke-LoomGit branch --show-current) -cne 'main') { throw 'Switch to main before releasing.' }
    $changes = Invoke-LoomGit status --porcelain
    if ($changes) {
        $changes | Write-Host
        throw 'Commit or stash your changes before releasing. No files were changed.'
    }
    $commit = Invoke-LoomGit rev-parse HEAD
    $localTag = Invoke-LoomGit tag --list $tag
    if ($localTag -and (-not $resume -or (Invoke-LoomGit rev-parse "refs/tags/$tag^{commit}") -ne $commit)) {
        throw "Local tag $tag already exists. It will not be moved."
    }
    $refs = @(Invoke-LoomGit ls-remote --refs origin refs/heads/main "refs/tags/$tag")
    if ($refs -match '\srefs/tags/') { throw "Tag $tag already exists on origin." }
    if (-not $refs) { throw 'Could not find main on origin.' }
    $remoteMain = ($refs[0] -split '\s+')[0]
    & git -C $RepoRoot merge-base --is-ancestor $remoteMain $commit
    if ($LASTEXITCODE -ne 0) { throw 'Update your local main from origin before releasing.' }

    if (-not $resume) {
        $result = Set-LoomVersion -RepoRoot $RepoRoot -Version $candidate -CommitMessage $message
        Write-Host "Original files: $($result.BackupDirectory)"
        $commit = Invoke-LoomGit rev-parse HEAD
    }

    # Pin both pushes to the version commit, even if HEAD changes while pushing.
    try {
        Invoke-LoomGit push --no-follow-tags origin "${commit}:refs/heads/main"
        if (-not $localTag) { Invoke-LoomGit tag $tag $commit }
        Invoke-LoomGit push --no-follow-tags origin "refs/tags/$tag"
    } catch {
        throw "$($_.Exception.Message) The version commit is saved. Retry with version $candidate."
    }
    Write-Host "Pushed $tag at $commit. GitHub Actions will build and publish the SDK." -ForegroundColor Green
    Write-Host 'https://github.com/RebeccaSharkey/Loom/actions/workflows/release.yml'
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
