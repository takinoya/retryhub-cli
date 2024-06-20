all:	retryhubcli

retryhubcli:	retryhubcli.elf
	strip -g -o $@ $<

retryhubcli.elf:	main.cxx /usr/lib/x86_64-linux-gnu/libusb-1.0.so
	g++ -Libusb-1.0 -o $@ -g $^

.PHONY:	clean

clean:
	rm -f retryhubcli
	rm -f retryhubcli.elf
	rm -f *.o
