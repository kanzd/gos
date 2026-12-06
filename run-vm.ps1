# Try the GOS ISO in a virtual machine (QEMU, UEFI firmware, 4 GB RAM).
#   powershell -ExecutionPolicy Bypass -File run-vm.ps1 [path\to\gos.iso]
param([string]$Iso = (Get-ChildItem "$PSScriptRoot\out\*.iso" | Select-Object -First 1).FullName)
$q = 'C:\Program Files\qemu'
if (-not $Iso) { Write-Error 'No ISO found in .\out - build GOS first.'; exit 1 }
& "$q\qemu-system-x86_64.exe" -machine q35 -m 4096 -smp 2 -cpu max `
  -drive "if=pflash,format=raw,readonly=on,file=$q\share\edk2-x86_64-code.fd" `
  -cdrom $Iso -boot d -vga virtio -display sdl -usb -device usb-tablet `
  -nic user,model=virtio-net-pci -audiodev dsound,id=snd -device intel-hda -device hda-duplex,audiodev=snd
