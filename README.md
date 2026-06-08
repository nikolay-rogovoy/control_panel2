sudo picocom -b 115200 /dev/ttyACM0

ls -l /dev/ttyACM* /dev/ttyUSB* 2>/dev/null

sudo dmesg -w | grep -i tty

git submodule add https://github.com/STMicroelectronics/STM32CubeF1.git libs/STM32CubeF1

git submodule update --init --recursive libs/STM32CubeF1
