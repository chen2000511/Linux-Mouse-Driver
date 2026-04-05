# My Mouse Driver

This is a custom Linux HID driver for the Logitech G402 mouse. It provides basic mouse functionality including movement, buttons, and wheel support, with additional macro buttons mapped to copy (Ctrl+C) and paste (Ctrl+V) shortcuts.

## Features

- Relative mouse movement (X, Y)
- Left and right mouse buttons
- Mouse wheel support
- Side buttons mapped to:
  - Upper side button: Paste (Ctrl+V)
  - Lower side button: Copy (Ctrl+C)

## Installation
```
echo "obj-m += my-mouse.o" > Makefile
make -C /lib/modules/$(uname -r)/build M=$PWD modules
sudo insmod my-mouse.ko
```
## Uninstallation

To remove the module:
```
sudo rmmod my-mouse.ko
```

## Debugging

The driver prints raw HID data to the kernel log. Check with:
```
dmesg | grep my_mouse
```