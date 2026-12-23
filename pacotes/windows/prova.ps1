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
	[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
	[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
	[DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
	[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
	[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
	[DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, int d, UIntPtr e);
	[DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int t, uint f);
	[StructLayout(LayoutKind.Sequential)] struct Q { public int l, t, r, b; }
	[StructLayout(LayoutKind.Sequential)] struct P { public int x, y; }
	[DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h, out Q r);
	[DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out Q r);
	[DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr h, ref P p);
	static void Dorme(int ms) { System.Threading.Thread.Sleep(ms); }
	// A área de dentro da janela fica com este tamanho. Maximizar não serve: a cópia de teste passa por baixo da barra do Windows.
	public static void Tamanho(IntPtr h, int w, int t) { Q c, j; for (int i = 0; i < 3; i++) { GetClientRect(h, out c); GetWindowRect(h, out j); SetWindowPos(h, IntPtr.Zero, 30, 20, j.r - j.l - c.r + w, j.b - j.t - c.b + t, 4); Dorme(400); } }
	static void Vai(IntPtr h, int x, int y) { P p; p.x = x; p.y = y; ClientToScreen(h, ref p); SetCursorPos(p.x - 3, p.y); Dorme(120); SetCursorPos(p.x, p.y); Dorme(200); }
	public static void Clica(IntPtr h, int x, int y, bool direito) { Vai(h, x, y); mouse_event(direito ? 8u : 2u, 0, 0, 0, UIntPtr.Zero); Dorme(90); mouse_event(direito ? 16u : 4u, 0, 0, 0, UIntPtr.Zero); Dorme(300); }
	public static void Arrasta(IntPtr h, int x, int y, int x2, int y2) { Vai(h, x, y); mouse_event(2u, 0, 0, 0, UIntPtr.Zero); for (int i = 1; i <= 12; i++) { P p; p.x = x + (x2 - x) * i / 12; p.y = y + (y2 - y) * i / 12; ClientToScreen(h, ref p); SetCursorPos(p.x, p.y); Dorme(40); } mouse_event(4u, 0, 0, 0, UIntPtr.Zero); Dorme(300); }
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
	[J]::Tamanho($h, 1860, 960); [J]::SetForegroundWindow($h) | Out-Null; Start-Sleep 9; Foto "5-tema-$($t[0])"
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

'', '# 3b. Criar um tema com o mouse e o teclado'
$d = "$Provas\dados-criar"; New-Item -ItemType Directory -Force $d | Out-Null; $env:FYW_DADOS = $d
[IO.File]::WriteAllText("$d\config.ini", "[app]`r`nmodo=0`r`nidioma=pt-BR`r`nduas_versoes=0`r`ntela_leve=1`r`nmeu_nome=Teste`r`n", [Text.Encoding]::Unicode)
function Ajuste($nome) { [regex]::Match([IO.File]::ReadAllText("$d\config.ini"), "(?m)^$nome=([^\r\n]*)").Groups[1].Value }
function Meu($diz, $como) { $ok = Espera 10 { (Ajuste tema_meu0) -match $como }; Confere $ok "$diz`: $(Ajuste tema_meu0)" } # espera o app guardar
$q = Start-Process "$app\BeleroStream.exe" -PassThru; $h = Janela FywStudio 60; Start-Sleep 5
[J]::Tamanho($h, 1455, 818); [J]::SetForegroundWindow($h) | Out-Null; Start-Sleep 2 # neste tamanho, cada botão tem lugar certo
[J]::Clica($h, 346, 764, $false); Start-Sleep 2; Foto 8-temas
[J]::Clica($h, 860, 338, $false); Start-Sleep 1; Meu 'o botão Criar tema criou' '^\d+\|0\|.*\|Meu tema$'
[J]::Clica($h, 849, 510, $false); Start-Sleep 1; [Windows.Forms.SendKeys]::SendWait('FF5A1F{ENTER}'); Meu 'a cor escrita pintou o claro e o escuro' '^\d+\|0\|\w+ \w+ FF5A1F .*\|\w+ \w+ FF5A1F .*\|'
[J]::Clica($h, 676, 364, $false); Meu 'virou degradê' '^\d+\|1\|'
[J]::Clica($h, 153, 257, $false); Start-Sleep 1; [Windows.Forms.SendKeys]::SendWait('Do teste{ENTER}'); Meu 'mudou o nome' '\|Do teste$'
Start-Sleep 2; Foto 8-meu-tema
[J]::Clica($h, 420, 434, $false); Start-Sleep 1; [J]::Clica($h, 787, 378, $false); Meu 'clicou no Chat da miniatura e pintou só ele' ' p\d+=\*?2A4BE8'
Start-Sleep 2; Foto 8-so-o-chat
[J]::SetForegroundWindow($h) | Out-Null; Tecla 17, 90; $ok = Espera 10 { (Ajuste tema_meu0) -notmatch ' p\d+=' }; Confere $ok "Ctrl+Z desfez: $(Ajuste tema_meu0)"
Start-Sleep 1; Tecla 17, 89; Meu 'Ctrl+Y refez' ' p\d+=\*?2A4BE8'
[J]::Arrasta($h, 560, 520, 690, 560); $ok = Espera 10 { (Ajuste tema_meu0) -notmatch '2A4BE8' -and (Ajuste tema_meu0) -match ' p\d+=' }; Confere $ok "arrastou no quadro de cor: $(Ajuste tema_meu0)"
[J]::Clica($h, 256, 180, $true); Start-Sleep 1; Foto 8-botao-direito; Tecla 27; Start-Sleep 1
[J]::Clica($h, 1236, 33, $false); $ok = Espera 10 { (Ajuste modo) -eq '1' }; Start-Sleep 2; Foto 8-claro; Confere $ok "o botão do sol trocou para o claro do mesmo tema: modo $(Ajuste modo), mescla $(Ajuste mescla)"
$antes = Ajuste tema_meu0; Fecha $q $h; Confere ((Ajuste tema_meu0) -eq $antes -and $antes) 'fechou com o tema guardado'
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
