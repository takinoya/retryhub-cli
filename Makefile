UNAME_OS := $(shell uname -s)

ifeq ($(UNAME_OS),Linux)
#
# Linux : Ubuntu 20.04/22.04
#
all:	retryhubcli

retryhubcli:	retryhubcli.elf
	strip -g -o $@ $<

retryhubcli.elf:	main.cxx /usr/lib/x86_64-linux-gnu/libusb-1.0.so
	g++ -o $@ -g $^

deb:	retryhubcli
	install -d ./debian/usr/bin
	install -m 0755 ./retryhubcli ./debian/usr/bin/
	fakeroot dpkg-deb --build debian .

else
ifeq ($(findstring MINGW64_NT-,$(UNAME_OS),MINGW64_NT-))
#
# Windows MSYS::MINGW64
#
all:	retryhubcli.exe

retryhubcli.exe:	retryhubcli.debug.exe
	strip -g -o $@ $<

retryhubcli.debug.exe:	main.cxx /mingw64/lib/libusb-1.0.a
	g++ -static -o $@ -g $^

else
ifeq ($(UNAME_OS),Darwin)
#
# MacOS(Darwin) Xcode + HOMEBREW
#
all:	retryhubcli

retryhubcli:	main.cxx /opt/homebrew/Cellar/libusb/1.0.27/lib/libusb-1.0.dylib
	g++ -std=c++11 -I /opt/homebrew/Cellar/libusb/1.0.27/include -o $@ -g $^

else
#
# Unsupported build environment
#
all:
	$(error Unknown build environment $(UNAME_OS))

endif
endif
endif

.PHONY:	clean
clean:
	rm -f retryhubcli retryhubcli.elf retryhubcli.debug.exe retryhubcli.exe
	rm -rf retryhubcli_*.deb ./debian/usr
	rm -rf retryhubcli.dSYM
