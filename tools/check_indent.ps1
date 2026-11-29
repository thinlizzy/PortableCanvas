<#
.SYNOPSIS
	Flag indentation anomalies in tab-indented C/C++ sources. Exits 1 when an
	anomaly is found. House style: tabs only; after a line ending in '{' the
	next line goes exactly one tab deeper (unless it closes the block); deeper
	jumps are only allowed as continuation of an open '(' or ',' expression.
	Run this over every file you touched before declaring style work done;
	edits and code-generation can silently mis-indent inserted blocks.
.EXAMPLE
	powershell -File tools\check_indent.ps1 src\base\Canvas.cpp src\win32\WindowImpl.cpp
	Run from the repo root; with no arguments every tracked-or-untracked
	*.cpp/*.h file minus vendored ones is checked.
#>
param(
	[Parameter(Position = 0)]
	[string[]]$Files = @()
)

if (-not $Files) {
	$Files = @(git ls-files '*.cpp' '*.h'; git ls-files --others --exclude-standard '*.cpp' '*.h') |
		Sort-Object -Unique |
		Where-Object { $_ -notmatch 'third_party|stb_' -and (Test-Path $_) }
}
if (-not $Files) { Write-Output 'no files given'; exit 2 }

$failed = $false
foreach ($file in $Files) {
	if (-not (Test-Path $file)) {
		Write-Output "SKIP (missing): $file"
		continue
	}
	$lines = [IO.File]::ReadAllLines((Resolve-Path $file))
	$prev = ''
	for ($i = 1; $i -lt $lines.Count; $i++) {
		$line = $lines[$i]
		if ($line -match '^(\t* +)') {
			# leading spaces after optional tabs; continuation comment bodies are fine
			if ($line.TrimStart() -notmatch '^[\*/]') {
				Write-Output ("{0}:{1}: SPACES: {2}" -f $file, ($i + 1), $line.Trim())
				$failed = $true
			}
		}
		if ($line -match '^(\t+)' -and $prev -match '^(\t+)') {
			$tl = ([regex]::Match($line, '^\t+')).Length
			$tp = ([regex]::Match($prev, '^\t+')).Length
			$trimmed = $prev.Trim()
			$closes = $line.TrimStart().StartsWith('}')
			if ($trimmed.EndsWith('{') -and -not $closes -and $tl -ge $tp + 2) {
				Write-Output ("{0}:{1}: BRACE {2}->{3}: {4}" -f $file, ($i + 1), $tp, $tl, $line.Trim())
				$failed = $true
			} elseif ($trimmed -notmatch '[({,:]$' -and -not $closes -and $tl -ge $tp + 2) {
				Write-Output ("{0}:{1}: JUMP {2}->{3}: {4}" -f $file, ($i + 1), $tp, $tl, $line.Trim())
				$failed = $true
			}
		}
		$prev = $line
	}
}
if ($failed) { exit 1 } else { Write-Output 'indentation OK' }