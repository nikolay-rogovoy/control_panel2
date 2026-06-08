sudo picocom -b 115200 /dev/ttyACM0

ls -l /dev/ttyACM* /dev/ttyUSB* 2>/dev/null

sudo dmesg -w | grep -i tty

