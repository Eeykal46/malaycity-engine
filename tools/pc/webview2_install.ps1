# PowerShell 7, tools/pc/webview2_install.ps1, Windows (CI: pc.yml, pc_ui.yml, pc_screens.yml): Microsoft Edge WebView2 Runtime, kalau mesin ni
# belum ada. Sama dengan yang pemasang akan buat (fasa P6): Windows Server tak semestinya ada runtime ni.
$key = 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}'
$version = (Get-ItemProperty $key -ErrorAction SilentlyContinue).pv
"WebView2 installed already: $version"
if (-not $version) {
  Invoke-WebRequest 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -OutFile webview2_setup.exe
  Get-AuthenticodeSignature webview2_setup.exe | Format-List Status, SignerCertificate
  Start-Process -Wait ./webview2_setup.exe -ArgumentList '/silent', '/install'
  "now: $((Get-ItemProperty $key).pv)"
}
