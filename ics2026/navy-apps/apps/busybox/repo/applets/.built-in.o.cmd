cmd_applets/built-in.o :=  riscv64-unknown-elf-gcc -nostdlib -nostdlib -Wl,--no-relax -Wl,-Ttext-segment -Wl,0x40000000 -Wl,-melf32lriscv  -r -o applets/built-in.o applets/applets.o
