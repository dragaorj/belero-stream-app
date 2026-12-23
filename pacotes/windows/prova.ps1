# Instala o app pela janela num Windows sem OBS, abre, grava, fecha e remove. Roda na máquina de teste do GitHub (windows.yml): mexe na tela e no teclado, não rode no seu PC.
# Uso: powershell -File prova.ps1 <instalador.exe> <pasta das provas>
param([Parameter(Mandatory)][string]$Instalador, [Parameter(Mandatory)][string]$Provas)
if (-not $env:GITHUB_ACTIONS) { throw 'Só roda na máquina de teste do GitHub.' }
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Provas | Out-Null; $Provas = (Resolve-Path $Provas).Path
$script:ruim = 0
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class J {
	[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
	[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
	[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
	[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int n);
	[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
	[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
	[DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
	[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
"@
[J]::SetProcessDPIAware() | Out-Null
function Confere($certo, $diz) { if ($certo) { "certo: $diz" } else { "FALHOU: $diz"; $script:ruim = 1 } }
function Espera($seg, $pronto) { for ($i = 0; $i -lt $seg * 5; $i++) { if (& $pronto) { return $true }; Start-Sleep -Milliseconds 200 }; $false }
function Janela($classe, $seg = 60) { # espera a janela aparecer e devolve o número dela; zero se ela não apareceu
	if (Espera $seg { $script:h = [J]::FindWindow($classe, [NullString]::Value); $script:h -ne [IntPtr]::Zero -and [J]::IsWindowVisible($script:h) }) { $script:h } else { [IntPtr]::Zero }
}
function Tecla([byte[]]$ks) { foreach ($k in $ks) { [J]::keybd_event($k, 0, 0, [UIntPtr]::Zero) }; Start-Sleep -Milliseconds 80; [array]::Reverse($ks); foreach ($k in $ks) { [J]::keybd_event($k, 0, 2, [UIntPtr]::Zero) } }
function Foto($nome) {
	$t = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $b = New-Object Drawing.Bitmap $t.Width, $t.Height, ([Drawing.Imaging.PixelFormat]::Format24bppRgb) # sem alfa: com ele, a cor #0D0B0C sai furada na foto
	$g = [Drawing.Graphics]::FromImage($b); $g.CopyFromScreen(0, 0, 0, 0, $b.Size); $g.Dispose()
	$b.Save("$Provas\$nome.png"); $b.Dispose(); "foto: $nome"
}
function Fecha($p, $h) {
	$null = $p.Handle; $r = [Diagnostics.Stopwatch]::StartNew()
	[J]::PostMessage($h, 0x10, [IntPtr]76, [IntPtr]0) | Out-Null # 76: o "Sair" do app
	if ($p.WaitForExit(20000)) { Confere ($p.ExitCode -eq 0) "fechou em $($r.ElapsedMilliseconds) ms, código $($p.ExitCode)" } else { Confere $false 'fechar em 20 s'; $p.Kill() }
}

'# A máquina'
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force; Start-Sleep 3 } catch { "tela como estava: $_" }
"$((Get-CimInstance Win32_OperatingSystem).Caption), $([Windows.Forms.Screen]::PrimaryScreen.Bounds.Size), $((Get-UICulture).Name), vídeo: $((Get-CimInstance Win32_VideoController).Name -join ', ')"
"Media Foundation: $(Test-Path "$env:windir\System32\mfplat.dll")"
Confere (-not (Test-Path "$env:ProgramFiles\obs-studio")) 'o OBS não está instalado'

'', '# 1. Instalar pela janela'
$p = Start-Process $Instalador -PassThru; $h = Janela BeleroInstala 60
Confere ($h -ne [IntPtr]::Zero) 'a janela do instalador abriu'
Start-Sleep 2; Foto 1-instalador
$lista = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\BeleroStream'; $r = [Diagnostics.Stopwatch]::StartNew()
[J]::SetForegroundWindow($h) | Out-Null; Start-Sleep -Milliseconds 300; Tecla 13
foreach ($i in 1..3) { Start-Sleep -Milliseconds 1500; Foto "2-instalando-$i" }
$ok = Espera 240 { Test-Path $lista }; Confere $ok "instalou em $([int]$r.Elapsed.TotalSeconds) s"
Start-Sleep 4; Foto 3-pronto
$app = (Get-ItemProperty $lista).InstallLocation; $atalhos = "$([Environment]::GetFolderPath('Desktop'))\Belero Stream.lnk", "$([Environment]::GetFolderPath('Programs'))\Belero Stream.lnk"
"$app, versão $((Get-ItemProperty $lista).DisplayVersion), $((Get-ChildItem $app -Recurse -File).Count) arquivos"
foreach ($a in $atalhos) { Confere (Test-Path $a) "atalho $a" }

'', '# 2. Abrir pelo botão do instalador, com as pastas de verdade'
[J]::SetForegroundWindow($h) | Out-Null; Start-Sleep -Milliseconds 300; Tecla 13
$h = Janela FywStudio 60; $q = Get-Process BeleroStream -ErrorAction SilentlyContinue | Select-Object -First 1
Confere ($q -and $h -ne [IntPtr]::Zero) 'o app abriu'
Confere ($p.WaitForExit(10000)) 'o instalador saiu da tela'
Start-Sleep 2; Confere ([J]::GetForegroundWindow() -eq $h) 'o app abriu na frente das outras janelas'
Start-Sleep 10; Foto 4-primeira-vez
if ($q) {
	$q.Refresh(); Confere (-not $q.HasExited) 'continua aberto'
	$q.Modules | Where-Object ModuleName -Match '^(obs|libobs|avcodec|vcruntime|msvcp)' | ForEach-Object { $_.FileName } | Sort-Object
	Fecha $q $h
}

'', '# 3. Quatro temas prontos, dois criados pela pessoa e uma gravação'
$meus = '7|1|FFE1E2 FFFFFF F43F5E FF9EA5 FAA7EA C8BDFF 0|1D0305 2B1012 F43F5E 962D39 792669 543890 0|Chá das cinco', '9|0|CDF3EC FFFFFF 14B8A6 46D8C6 6BD7FF AFC6FF 0|00110D 001F1B 14B8A6 006758 00566A 224992 0 p1=*FFD23F|Noite de sexta'
$n = 0
foreach ($t in @(38, 1, 21), @(39, 0, 22), @(40, 1, 23), @(41, 0, 24), @(114, 1, 8), @(115, 0, 8), @(119, 0, 8)) { # de 100 para cima é tema da pessoa: 100 + 2 x número, + 1 no escuro
	$d = "$Provas\dados-$($t[0])"; New-Item -ItemType Directory -Force $d | Out-Null
	[IO.File]::WriteAllText("$d\config.ini", "[app]`r`ntemas_meus=2`r`ntema_meu0=$($meus[0])`r`ntema_meu1=$($meus[1])`r`nminha_cor=$(if ($t[0] -eq 119) { 0x14B8A6 } else { 0xF43F5E })`r`nmescla=$($t[0])`r`nmodo=$($t[1])`r`ntema=$($t[2])`r`nidioma=pt-BR`r`nduas_versoes=0`r`ntela_leve=1`r`nmeu_nome=Teste`r`n", [Text.Encoding]::Unicode)
	$env:FYW_DADOS = $d; $env:FYW_AQUI = '1' # com pasta de teste, o app só fica visível na tela com FYW_AQUI
	$q = Start-Process "$app\BeleroStream.exe" -PassThru; $h = Janela FywStudio 60
	Confere ($h -ne [IntPtr]::Zero) "abriu com o tema $($t[0])"
	[J]::ShowWindow($h, 3) | Out-Null; [J]::SetForegroundWindow($h) | Out-Null; Start-Sleep 9; Foto "5-tema-$($t[0])"
	if (-not $n++) {
		Tecla 17, 16, 122; Start-Sleep 15; Foto 6-gravando; Tecla 17, 16, 122; Start-Sleep 6 # Ctrl+Shift+F11, o atalho de gravar
		$v = @(Get-ChildItem $d -Recurse -File -Include *.mp4, *.mkv, *.mov); Confere ($v.Count -and $v[0].Length -gt 50kb) "gravou $($v.Count) vídeo, $([int](($v | Measure-Object Length -Sum).Sum / 1kb)) KB"
		$v | ForEach-Object { Copy-Item $_.FullName "$Provas\gravacao$($_.Extension)" }
	}
	Fecha $q $h
	$c = [IO.File]::ReadAllText("$d\config.ini"); $li = foreach ($k in 'mescla', 'modo', 'tema') { [regex]::Match($c, "(?m)^$k=(-?\d+)").Groups[1].Value } # ao fechar, o app grava o tema que estava usando
	Confere ("$li" -eq "$($t -join ' ')") "fechou com o mesmo tema: $li"
	Confere ($c.Contains("tema_meu0=$($meus[0])") -and $c.Contains("tema_meu1=$($meus[1])")) 'os temas da pessoa continuam guardados'
}
Remove-Item Env:FYW_DADOS, Env:FYW_AQUI

'', '# 4. Remover'
$tinha = @([IO.File]::ReadAllLines("$app\instalado.txt") | Where-Object { $_ })
Start-Process "$app\desinstalar.exe" '/remover /S' -Wait
$ok = Espera 60 { -not (Test-Path $lista) }; Confere $ok 'o app saiu da lista de programas do Windows'
$ficou = @($tinha | Where-Object { Test-Path -LiteralPath "$app\$_" }); Confere ($tinha.Count -gt 1000 -and -not $ficou.Count) "dos $($tinha.Count) arquivos instalados, sobraram $($ficou.Count) $($ficou | Select-Object -First 5)"
Confere (-not (Test-Path $app)) 'a pasta do app saiu'
foreach ($a in $atalhos) { Confere (-not (Test-Path $a)) "sem o atalho $a" }
Confere (Test-Path "$env:APPDATA\Belero Stream\config.ini") 'os ajustes da pessoa ficaram'

'', '# O que o app escreveu'
foreach ($l in @("$env:APPDATA\Belero Stream\log.txt") + (Get-ChildItem $Provas -Filter dados-* -Directory | ForEach-Object { "$($_.FullName)\log.txt" })) {
	"## $l"; if (Test-Path $l) { Copy-Item $l "$Provas\log-$((Split-Path (Split-Path $l) -Leaf) -replace ' ', '-').txt"; Select-String $l -Pattern '\[(100|200)\]|fail|error|adapter|encoder|Output .*stopped|lagged|skipped' | Select-Object -First 40 -ExpandProperty Line }
}
exit $script:ruim
