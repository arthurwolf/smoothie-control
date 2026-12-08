#!/bin/sh
# Run as root inside the disposable QEMU guest with the composite boot bundle.
set -eu

disk=${1:?Read-only fixture disk image required}
grep -Eq '(^| )smoothie_control\.emulated=1( |$)' /proc/cmdline
test -f "$disk"

configfs=/sys/kernel/config
mountpoint -q "$configfs" || mount -t configfs configfs "$configfs"
gadget="$configfs/usb_gadget/smoothie-controller-fixture"
mkdir "$gadget"
cd "$gadget"
printf '%s' 0x1d6b > idVendor
printf '%s' 0x0104 > idProduct
mkdir strings/0x409 configs/c.1 functions/acm.usb0 functions/mass_storage.usb0
printf '%s' sc-pi-composite-fixture > strings/0x409/serialnumber
printf '%s' 'Smoothie Control emulator fixture' > strings/0x409/product
printf '%s' 1 > functions/mass_storage.usb0/lun.0/ro
printf '%s' "$disk" > functions/mass_storage.usb0/lun.0/file
ln -s functions/acm.usb0 configs/c.1/
ln -s functions/mass_storage.usb0 configs/c.1/

# Bind exclusively to the emulated controller, even if the guest has another UDC.
set -- /sys/class/udc/dummy_udc.*
test "$#" -eq 1 && test -e "$1"
printf '%s' "${1##*/}" > UDC
printf '%s\n' 'Composite USB fixture bound'
