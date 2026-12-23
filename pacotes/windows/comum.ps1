# Peças que os dois testes do Windows usam (prova.ps1 e prova-loja.ps1). Quem chama já tem $Provas, a pasta das provas.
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
