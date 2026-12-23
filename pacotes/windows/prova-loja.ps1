# Instala o pacote da Microsoft Store num Windows sem OBS, abre com os ajustes da versão do instalador, grava, fecha, remove e passa o conferidor da Microsoft.
# Roda na máquina de teste do GitHub (windows.yml): mexe na tela e no teclado e aceita um certificado de teste. Não rode no seu PC.
# Uso: powershell -File prova-loja.ps1 <pacote.msix> <pasta das provas>
param([Parameter(Mandatory)][string]$Pacote, [Parameter(Mandatory)][string]$Provas)
if (-not $env:GITHUB_ACTIONS) { throw 'Só roda na máquina de teste do GitHub.' }
. "$PSScriptRoot\comum.ps1"
$kits = "${env:ProgramFiles(x86)}\Windows Kits\10"; $r = [Diagnostics.Stopwatch]::StartNew()

'# A máquina'
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force; Start-Sleep 3 } catch { "tela como estava: $_" }
"$((Get-CimInstance Win32_OperatingSystem).Caption), $([Windows.Forms.Screen]::PrimaryScreen.Bounds.Size)"
Confere (-not (Test-Path "$env:ProgramFiles\obs-studio")) 'o OBS não está instalado'

'', '# 1. Assinar com um certificado que só vale nesta máquina, e instalar'
# Na loja quem assina é a Microsoft. Aqui o Windows só instala o pacote se ele tiver alguma assinatura aceita.
$cert = New-SelfSignedCertificate -Type Custom -Subject 'CN=FYW Teste' -KeyUsage DigitalSignature -CertStoreLocation Cert:\CurrentUser\My -TextExtension '2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}'
Export-Certificate -Cert $cert -FilePath "$env:TEMP\teste.cer" | Out-Null; Import-Certificate -FilePath "$env:TEMP\teste.cer" -CertStoreLocation Cert:\LocalMachine\TrustedPeople | Out-Null
$sign = Get-ChildItem "$kits\bin\10.*\x64\signtool.exe" | Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
& $sign.FullName sign /fd SHA256 /sha1 $cert.Thumbprint $Pacote | Out-Null; Confere (-not $LASTEXITCODE) 'o pacote foi assinado'
# Os ajustes de quem já usava a versão do instalador.
$antes = "$env:APPDATA\Belero Stream"; New-Item -ItemType Directory -Force $antes | Out-Null
[IO.File]::WriteAllText("$antes\config.ini", "[app]`r`nmescla=39`r`nmodo=0`r`ntema=22`r`nidioma=pt-BR`r`nduas_versoes=0`r`ntela_leve=1`r`nmeu_nome=Teste da loja`r`n", [Text.Encoding]::Unicode)
try { Add-AppxPackage $Pacote } catch { "$_" }
$k = Get-AppxPackage FYW.BeleroStream.Teste; Confere ($null -ne $k) "instalou: $($k.PackageFullName), $($k.Status)"
if (-not $k) { exit 1 }

'', '# 2. Abrir pelo menu Iniciar'
Start-Process "shell:AppsFolder\$($k.PackageFamilyName)!BeleroStream"
$h = Janela FywStudio 60; $q = Get-Process BeleroStream -ErrorAction SilentlyContinue | Select-Object -First 1
Confere ($q -and $h -ne [IntPtr]::Zero) 'o app abriu'
if (-not $q) { exit 1 }
$null = $q.Handle; Start-Sleep 10; $q.Refresh(); Confere (-not $q.HasExited) 'continua aberto'
[J]::Tamanho($h, 1860, 960); [J]::SetForegroundWindow($h) | Out-Null; Start-Sleep 2; Foto loja-1-aberto
$fora = @($q.Modules | Where-Object { $_.FileName -notlike "$($k.InstallLocation)\*" -and $_.FileName -notlike "$env:windir\*" } | ForEach-Object FileName)
Confere (-not $fora.Count) "tudo o que ele carregou é do pacote ou do Windows $fora"
$novo = "$env:LOCALAPPDATA\Packages\$($k.PackageFamilyName)\LocalCache\Roaming\Belero Stream"
Confere (Test-Path "$novo\config.ini") 'os ajustes estão na pasta do pacote'
Tecla 17, 16, 122; Start-Sleep 12; Foto loja-2-gravando; Tecla 17, 16, 122; Start-Sleep 6 # Ctrl+Shift+F11, o atalho de gravar
$v = @(Get-ChildItem ([Environment]::GetFolderPath('MyVideos')) -Recurse -File -Include *.mp4, *.mkv, *.mov); Confere ($v.Count -and $v[0].Length -gt 50kb) "gravou $($v.Count) vídeo em $($v[0].DirectoryName), $([int](($v | Measure-Object Length -Sum).Sum / 1kb)) KB"
$v | Select-Object -First 1 | ForEach-Object { Copy-Item $_.FullName "$Provas\gravacao$($_.Extension)" }
Fecha $q $h
$c = [IO.File]::ReadAllText("$novo\config.ini"); Confere ($c.Contains('meu_nome=Teste da loja') -and $c -match '(?m)^mescla=39') 'os ajustes da versão do instalador vieram junto'
Copy-Item "$novo\log.txt" "$Provas\log-loja.txt" -ErrorAction SilentlyContinue
Select-String "$novo\log.txt" -Pattern 'fail|error|adapter|encoder' -ErrorAction SilentlyContinue | Select-Object -First 30 -ExpandProperty Line

'', '# 3. Remover'
Remove-AppxPackage $k.PackageFullName; Confere (-not (Get-AppxPackage FYW.BeleroStream.Teste)) 'o app saiu'
Confere (Test-Path "$antes\config.ini") 'os ajustes da versão do instalador continuam lá'

'', '# 4. O conferidor da Microsoft (Windows App Certification Kit)'
$wack = "$kits\App Certification Kit\appcert.exe"
if (Test-Path $wack) {
	& $wack reset | Out-Null
	$x = "$Provas\conferidor.xml"; $p = Start-Process $wack "test -appxpackagepath `"$Pacote`" -reportoutputpath `"$x`"" -PassThru; $null = $p.Handle
	if (-not $p.WaitForExit(900000)) { $p.Kill() }
	Confere (Test-Path $x) "o conferidor terminou, aos $([int]$r.Elapsed.TotalMinutes) min"
	if (Test-Path $x) {
		$d = [xml][IO.File]::ReadAllText($x); "resultado geral: $($d.REPORT.OVERALL_RESULT)"
		foreach ($t in $d.SelectNodes('//TEST')) { $s = $t.SelectSingleNode('RESULT').InnerText; $o = $t.GetAttribute('OPTIONAL'); if ($s -ne 'PASS') { "$s$(if ($o -eq 'TRUE') { ' (opcional)' }): $($t.GetAttribute('NAME'))"; $t.SelectNodes('MESSAGES/MESSAGE') | Select-Object -First 12 | ForEach-Object { "    $($_.GetAttribute('TEXT'))" }; if ($s -eq 'FAIL' -and $o -ne 'TRUE') { $script:ruim = 1 } } }
	}
} else { Confere $false 'esta máquina tem o conferidor da Microsoft' }
exit $script:ruim
