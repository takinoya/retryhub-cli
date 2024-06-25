# About this
## Overview
A prototype of CLI control to [CENTECH ReTRYHUB](https://www.century.co.jp/products/ct-usb4hubv2.html).
This supports Ubuntu20.04/22.04, MacOS(Sonoma 14.5) and Windows10/11 environment.

## Tested environment
- Ubuntu 22.04 x86_64 + CT-USB4HUB
- Windows10Pro + CT-USB4HUB
- M2 Macbook air + CT-USB4HUB

# Precondition/Dependencies
- Common
	- C++11 or newer compile environment
	- make
	- libusb-1.0-0-dev equivalent development package
- Ubuntu22.04
	- Just use official apt packages. No special build environment required.
	- fakeroot and dpkg-dev are required deb package built.
- MacOS
	- Build environment is HOMEBREW.
- Windows10/11
	-  Build environment is MSYS2::MINGW64.
	

## Install dependencies
### Ubuntu20.04/22.04
```
$ sudo apt install make build-essential libusb-1.0-0-dev fakeroot dpkg-dev
```

Note: Ubuntu 20.04 might be same way.

### MacOS(HOMEBREW)
```
$ brew install libusb
```

### Windows(MSYS2::MINGW64)
```
$ pacman -Ss make mingw-w64-x86_64-gcc mingw-w64-x86_64-libusb make
```

# How to build
## Ubuntu20.04/22.04 x86_64
Note: Ubuntu20.04 might be same way.

1. Confirm dependencies
2. Just do make.
```
$ cd ${YOUR_WORKSPACE}
$ git clone https://bitbucket.org/takinoya/retryhub-cli.git
$ cd retryhub-cli
$ make dev
```
	- Note:
		- "retryhubcli" is the CLI application.
		- "retryhubcli.elf" is the application with debug information for GDB.
		- "retryhubcli_*.deb" is the debian package.
3. Install built deb package
```
$ sudo apt install ./retruhubcli_*.deb
```

## MacOS(HOMEBREW)
1. Confirm dependencies
2. Just do make
```
$ cd ${YOUR_WORKSPACE}
$ git clone https://bitbucket.org/takinoya/retryhub-cli.git
$ cd retryhub-cli
$ make
```
- Note:
	- "retryhubcli" is the CLI application.
	- "retryhubcli.dSYM" is the directory to debug information.

## Windows MSYS2
Note:
Windows MSYS2 pre-built binary will be stored on [the bitbucket Download page](https://bitbucket.org/takinoya/retryhub-cli/downloads/) .

1. Confirm dependencies
2. Just do make
```
$ cd ${YOUR_WORKSPACE}
$ git clone https://bitbucket.org/takinoya/retryhub-cli.git
$ cd retryhub-cli
$ make
```
- Note:
	- "retryhubcli.exe" is the CLI application.
	- "retryhubcli.debug.exe" is the application with debug information.

# How to use
## How to use single ReTRYHUB
You can use without options.
### Turn on the port
`retryhubcli on 1`

### Turn off the port
`retryhubcli off 1`

### Turn on all port by 1 command
`retryhubcli all-on`

### Turn off all port by 1 command
`retryhubcli all-off`

## How to use multiple ReTRYHUB
1. Determine iSerial text with `retryhubcli list` command.
```
$ ./retryhubcli.exe list
# [Warn:get_iSerial_text] iSerialNumber is not set in this HCE. Try to use parent's one.
# [Warn:get_iSerial_text] Fail to parent's libusb_open().
# [Warn:init_instance] Could not fix up iSerial. Try to use dummy ID.
# [Warn:get_iSerial_text] iSerialNumber is not set in this HCE. Try to use parent's one.
# [Warn:get_iSerial_text] Fail to parent's libusb_open().
# [Warn:init_instance] Could not fix up iSerial. Try to use dummy ID.
[0] iSerial=__USB5744_index_3__
[1] iSerial=__USB5744_index_5__
```
2. Do operation with `-s <iSerial>` option. Here, "_USB5744_index_5_" is required iSerial text.
```
$ ./retryhubcli.exe -s __USB5744_index_5__ all-on
# [Warn:get_iSerial_text] iSerialNumber is not set in this HCE. Try to use parent's one.
# [Warn:get_iSerial_text] Fail to parent's libusb_open().
# [Warn:init_instance] Could not fix up iSerial. Try to use dummy ID.
# [Warn:get_iSerial_text] iSerialNumber is not set in this HCE. Try to use parent's one.
# [Warn:get_iSerial_text] Fail to parent's libusb_open().
# [Warn:init_instance] Could not fix up iSerial. Try to use dummy ID.
# iSerial matched : __USB5744_index_5__
```
# Appendix
## FAQ
### Why do not use LIBPT2?
Current LIBPT2(for linux annd MACOS) does not support multiple device.

### All port were turned off at 1st connect.
This behavior is caused to ReTRYHUB hardware design.
After cold boot, ReTRYHUB GPIO port direction was set to _INPUT_ .
The ports were turned on via pull-up registers.
When initialising to conrol, GPIO port direction was set to _OUTPUT_ .
All port were turned off this timing once.....


## ToDo
- \[Done\] Test&Bug-fix to with multi ReTRYHUB behavior
- \[Done\] Confirm windows environment (MSYS2::MINGW64)
- \[Done\] Confirm MacOS environment (HOMEBREW)
- \[ \] Change classic Makefile to CMAKE.
