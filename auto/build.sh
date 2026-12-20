#!/bin/sh
set -eu
: "${PS3DEV:?Set PS3DEV to PSL1GHT toolchain root}"
export PSL1GHT="${PSL1GHT:-$PS3DEV}"
export PATH="$PS3DEV/ppu/bin:$PS3DEV/bin:$PATH"
mkdir -p build/stage/USRDIR
ppu-g++ -DENABLE_APM_WRITE=1 -std=gnu++20 -O2 -Wall -Wextra -mcpu=cell -mhard-float -I"$PS3DEV/ppu/include" -I../ps3gfx/source -I../ps3gfx/source/gfx main.cpp -L"$PS3DEV/ppu/lib" ../ps3gfx/lib/libps3gfx.a -lrsx -lgcm_sys -lio -lsysutil -lrt -llv2 -lm -o build/optimizer.elf
ppu-strip build/optimizer.elf -o build/optimizer-stripped.elf
sprxlinker build/optimizer-stripped.elf
cid=UP0001-RGLHD0004_00-0000000000000000
make_self_npdrm build/optimizer-stripped.elf build/stage/USRDIR/EBOOT.BIN "$cid"
sfo --title 'RGL HDD Optimizer Auto 0.1.4' --appid RGLHD0004 -f "$PS3DEV/bin/sfo.xml" build/stage/PARAM.SFO
cp ../ps3gfx/OFL.txt ../ps3gfx/LICENSES/PHOSPHOR.txt build/stage/USRDIR/
test ! -f ICON0.PNG || cp ICON0.PNG build/stage/
pkg --contentid "$cid" "$PWD/build/stage/" "$PWD/RGL-HDD-Optimizer-PS3-0.1.4-auto.pkg"
sha256sum RGL-HDD-Optimizer-PS3-0.1.4-auto.pkg build/stage/USRDIR/EBOOT.BIN

