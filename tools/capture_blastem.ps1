# Abre una ROM en BlastEm, espera unos segundos y guarda una captura SOLO de su ventana (PrintWindow), luego cierra BlastEm.
# Uso: powershell -File tools\capture_blastem.ps1 -Rom ports\md\outom.bin -Out captura.png -Wait 6
om.bin -Out captura.png -Wait 6
# Al cerrar BlastEm a la fuerza no se guarda su SRAM (las pruebas no ensucian el record).
param([string]$Rom, [string]$Out, [int]$Wait = 8)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class W {
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint f);
  public struct RECT { public int L, T, R, B; }
}
"@
$root = "C:\@MIS PROYECTOS\OPA_SMS"
$p = Start-Process -FilePath "$root\blastem\blastem.exe" -ArgumentList "`"$Rom`"" -PassThru
Start-Sleep -Seconds $Wait
$p.Refresh()
$h = $p.MainWindowHandle
$r = New-Object W+RECT
[W]::GetWindowRect($h, [ref]$r) | Out-Null
$w = $r.R - $r.L; $ht = $r.B - $r.T
$bmp = New-Object System.Drawing.Bitmap $w, $ht
$g = [System.Drawing.Graphics]::FromImage($bmp)
$dc = $g.GetHdc(); [W]::PrintWindow($h, $dc, 2) | Out-Null; $g.ReleaseHdc($dc)
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Stop-Process -Id $p.Id
"saved $w x $ht"
