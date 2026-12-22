# Cria os atalhos do Belero Stream na Area de Trabalho e no menu Iniciar.
$exe = Join-Path $PSScriptRoot 'build\Release\BeleroStream.exe'
$w = New-Object -ComObject WScript.Shell
foreach ($d in 'Desktop', 'Programs') {
	$a = $w.CreateShortcut((Join-Path ([Environment]::GetFolderPath($d)) 'Belero Stream.lnk'))
	$a.TargetPath = $exe
	$a.WorkingDirectory = Split-Path $exe
	$a.IconLocation = "$exe,0"
	$a.Description = 'Belero Stream'
	$a.Save()
	# o atalho com o nome antigo sai, se for mesmo deste app
	$o = Join-Path ([Environment]::GetFolderPath($d)) 'Fyw Studio.lnk'
	if ((Test-Path $o) -and $w.CreateShortcut($o).TargetPath -like "$PSScriptRoot\*") { Remove-Item $o; "trocado: $o" }
	"criado: $($a.FullName) $(Test-Path $a.FullName)"
}
Start-Sleep 3
Get-StartApps | Where-Object Name -eq 'Belero Stream' | ForEach-Object { "menu Iniciar: $($_.Name)" }
