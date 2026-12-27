# Instala o app pela janela num Windows sem OBS, abre, grava, fecha e remove. Roda na máquina de teste do GitHub (windows.yml): mexe na tela e no teclado, não rode no seu PC.
# Uso: powershell -File prova.ps1 <instalador.exe> <pasta das provas>
param([Parameter(Mandatory)][string]$Instalador, [Parameter(Mandatory)][string]$Provas)
if (-not $env:GITHUB_ACTIONS) { throw 'Só roda na máquina de teste do GitHub.' }
. "$PSScriptRoot\comum.ps1"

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

function Ajuste($nome) { [regex]::Match([IO.File]::ReadAllText("$d\config.ini"), "(?m)^$nome=([^\r\n]*)").Groups[1].Value }

'', '# 3. Quem vem de uma versão antiga: entra o visual novo, grava, e o tema de antes fica guardado'
$meus = '7|1|FFE1E2 FFFFFF F43F5E FF9EA5 FAA7EA C8BDFF 0|1D0305 2B1012 F43F5E 962D39 792669 543890 0|Chá das cinco', '9|0|CDF3EC FFFFFF 14B8A6 46D8C6 6BD7FF AFC6FF 0|00110D 001F1B 14B8A6 006758 00566A 224992 0 p1=*FFD23F|Noite de sexta'
$env:FYW_AQUI = '1' # com pasta de teste, o app só fica visível na tela com FYW_AQUI
$d = "$Provas\dados-atualizou"; New-Item -ItemType Directory -Force $d | Out-Null; $env:FYW_DADOS = $d
[IO.File]::WriteAllText("$d\config.ini", "[app]`r`ntemas_meus=2`r`ntema_meu0=$($meus[0])`r`ntema_meu1=$($meus[1])`r`nminha_cor=$(0xF43F5E)`r`nmescla=115`r`nmodo=0`r`ntema=8`r`nidioma=pt-BR`r`nboas_vindas=1`r`nmeu_nome=Teste`r`n", [Text.Encoding]::Unicode)
$q = Start-Process "$app\BeleroStream.exe" -PassThru; $h = Janela FywStudio 60
Confere ($h -ne [IntPtr]::Zero) 'abriu no visual novo'
[J]::Tamanho($h, 1600, 960); [J]::SetForegroundWindow($h) | Out-Null; Start-Sleep 9; Foto 5-visual-novo
[J]::Clica($h, 723, 637, $false); Start-Sleep 2; Foto 5-atraso; Tecla 27; Start-Sleep 1 # o botão do atraso, ao lado dos quadros
Tecla 17, 16, 122; Start-Sleep 15; Foto 6-gravando; Tecla 17, 16, 122; Start-Sleep 6 # Ctrl+Shift+F11, o atalho de gravar
$v = @(Get-ChildItem $d -Recurse -File -Include *.mp4, *.mkv, *.mov); Confere ($v.Count -and $v[0].Length -gt 50kb) "gravou $($v.Count) vídeo, $([int](($v | Measure-Object Length -Sum).Sum / 1kb)) KB"
$v | ForEach-Object { Copy-Item $_.FullName "$Provas\gravacao$($_.Extension)" }
[J]::Tamanho($h, 900, 980); Start-Sleep 3; Foto 5-visual-novo-em-pe
Fecha $q $h
Confere ((Ajuste tema_meu0) -eq $meus[0] -and (Ajuste tema_meu1) -eq $meus[1]) 'os temas da pessoa continuam guardados'
Confere ((Ajuste novo_tema) -match '\|115\|') "o Modo legado lembra o tema de antes: $(Ajuste novo_tema)"

'', '# 3b. Modo legado: quatro temas prontos e três criados pela pessoa'
foreach ($t in @(38, 1, 21), @(39, 0, 22), @(40, 1, 23), @(41, 0, 24), @(114, 1, 8), @(115, 0, 8), @(119, 0, 8)) { # de 100 para cima é tema da pessoa: 100 + 2 x número, + 1 no escuro
	$d = "$Provas\dados-$($t[0])"; New-Item -ItemType Directory -Force $d | Out-Null
	[IO.File]::WriteAllText("$d\config.ini", "[app]`r`nvisual_legado=1`r`ntemas_meus=2`r`ntema_meu0=$($meus[0])`r`ntema_meu1=$($meus[1])`r`nminha_cor=$(if ($t[0] -eq 119) { 0x14B8A6 } else { 0xF43F5E })`r`nmescla=$($t[0])`r`nmodo=$($t[1])`r`ntema=$($t[2])`r`nidioma=pt-BR`r`nduas_versoes=0`r`ntela_leve=1`r`nmeu_nome=Teste`r`n", [Text.Encoding]::Unicode)
	$env:FYW_DADOS = $d
	$q = Start-Process "$app\BeleroStream.exe" -PassThru; $h = Janela FywStudio 60
	Confere ($h -ne [IntPtr]::Zero) "abriu com o tema $($t[0])"
	[J]::Tamanho($h, 1860, 960); [J]::SetForegroundWindow($h) | Out-Null; Start-Sleep 9; Foto "5-tema-$($t[0])"
	Fecha $q $h
	$c = [IO.File]::ReadAllText("$d\config.ini"); $li = foreach ($k in 'mescla', 'modo', 'tema') { [regex]::Match($c, "(?m)^$k=(-?\d+)").Groups[1].Value } # ao fechar, o app grava o tema que estava usando
	Confere ("$li" -eq "$($t -join ' ')") "fechou com o mesmo tema: $li"
	Confere ($c.Contains("tema_meu0=$($meus[0])") -and $c.Contains("tema_meu1=$($meus[1])")) 'os temas da pessoa continuam guardados'
}

'', '# 3c. Modo legado: criar um tema com o mouse e o teclado'
$d = "$Provas\dados-criar"; New-Item -ItemType Directory -Force $d | Out-Null; $env:FYW_DADOS = $d
[IO.File]::WriteAllText("$d\config.ini", "[app]`r`nvisual_legado=1`r`nmodo=0`r`nidioma=pt-BR`r`nduas_versoes=0`r`ntela_leve=1`r`nmeu_nome=Teste`r`n", [Text.Encoding]::Unicode)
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
