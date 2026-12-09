# vault-orphans.ps1 - list notes with no links in or out (Obsidian graph orphans).
# Called at the end of vault-push.bat. Warning only: never blocks a push.
# Purpose/date: 2026-12-09, orphan prevention ([orphan-check] in docs/decisions.md).
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
# Folders intentionally left unlinked (other projects). Prefix match on vault-relative path.
$ignore = @('private/raw/harness-purpose-analysis/', 'private/raw/japanese-learning-app/')

function Get-Rel([string]$full) { return $full.Substring($root.Length + 1).Replace('\', '/') }
function Join-Norm([string]$dir, [string]$rel) {
    $parts = New-Object System.Collections.Generic.List[string]
    foreach ($s in (($dir + '/' + $rel) -split '/')) {
        if ($s -eq '' -or $s -eq '.') { continue }
        if ($s -eq '..') { if ($parts.Count -gt 0) { $parts.RemoveAt($parts.Count - 1) }; continue }
        $parts.Add($s)
    }
    return ($parts -join '/')
}

$files = Get-ChildItem -Path $root -Recurse -File -Filter *.md |
    Where-Object { (Get-Rel $_.FullName) -notmatch '(^|/)\.' }
$set = @{}; $byName = @{}; $inc = @{}; $out = @{}
foreach ($f in $files) {
    $r = Get-Rel $f.FullName
    $set[$r] = $true; $inc[$r] = 0; $out[$r] = 0
    $n = [System.IO.Path]::GetFileNameWithoutExtension($f.Name)
    if (-not $byName.ContainsKey($n)) { $byName[$n] = $r }
}
$mdRe = [regex]'\]\(([^)\s]+?)(?:\s+"[^"]*")?\)'
$wlRe = [regex]'\[\[([^\]|#]+)'
foreach ($f in $files) {
    $r = Get-Rel $f.FullName
    $dir = if ($r.Contains('/')) { $r.Substring(0, $r.LastIndexOf('/')) } else { '' }
    $t = [System.IO.File]::ReadAllText($f.FullName, [System.Text.Encoding]::UTF8)
    $t = [regex]::Replace($t, '(?s)```.*?```', '')
    foreach ($m in $mdRe.Matches($t)) {
        $p = $m.Groups[1].Value
        if ($p -match '^(https?:|mailto:|#)') { continue }
        $p = [System.Uri]::UnescapeDataString(($p -split '#')[0])
        if (-not $p.EndsWith('.md')) { continue }
        $tgt = Join-Norm $dir $p
        if ($set.ContainsKey($tgt) -and $tgt -ne $r) { $out[$r]++; $inc[$tgt]++ }
    }
    foreach ($m in $wlRe.Matches($t)) {
        $n = [System.IO.Path]::GetFileName($m.Groups[1].Value.Trim())
        if ($byName.ContainsKey($n)) { $out[$r]++; $inc[$byName[$n]]++ }
    }
}
$orphans = @($set.Keys | Where-Object {
    $k = $_; ($inc[$k] -eq 0) -and ($out[$k] -eq 0) -and -not ($ignore | Where-Object { $k.StartsWith($_) })
} | Sort-Object)
Write-Host ("notes: {0}  orphans: {1}" -f $set.Count, $orphans.Count)
if ($orphans.Count -gt 0) {
    Write-Host 'WARNING: these notes have no links in or out. Add a link line (see AGENTS.md live-record rule 1):'
    $orphans | ForEach-Object { Write-Host ('  - ' + $_) }
}
