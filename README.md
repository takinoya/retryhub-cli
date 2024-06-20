# About this
A prototype of CLI control to [CENTECH ReTRYHUB](https://www.century.co.jp/products/ct-usb4hubv2.html).

# Precondition/Dependencies
- Common
  - C++11 or newer
  - make
  - libusb-1.0 development package
- Ubuntu22.04 dependent packages
  - build-essential
  - make
  - libusb-dev
- MacOS dependent packages
  - (TBD)
- Windows Msys dependent packages
  - (TBD)

## Install dependencies
### Ubuntu 22.04
```
$ sudo apt install make build-essential libusb-dev
```

### MacOS
(TBD)

### Windows MSYS2
(TBD)

# How to build
- Ubuntu 22.04 x86_64
  1. Confirm dependencies
  1. Just do make.
- MacOS
  1. (TBD)
- Windows MSYS2
  1. (TBD)

# Tested environment
- Ubuntu 22.04 x86_64 + CT-USB4HUB

# ToDo
- Confirm newer HW CT-4HUBV2
- multi ReTRYHUB behavior
- Confirm multi ReTRYHUB behavior
- Confirm windows environment (MinGW)
- Confirm MacOS environment
  - should be use CMAKE?