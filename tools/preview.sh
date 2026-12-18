#!/bin/sh
# Usage: tools/preview.sh [number-of-samples [view-hours [chart|menu|light|info|splash [usual|off] [abs|dew] [w=PIXELS]]]]   -> preview.png
# Needs the display library fetched first (run `pio run` once).
set -e
cd "$(dirname "$0")/.."
LIB=.pio/libdeps/t5s3/LilyGo-EPD47/src
OUT=.pio/preview
mkdir -p $OUT
cc -c -w -Itools/host_stubs -I$LIB $LIB/font.c -o $OUT/font.o
c++ -std=c++17 -w -Itools/host_stubs -I$LIB -Isrc tools/preview.cpp src/chart.cpp src/ui.cpp $OUT/font.o -lz -o $OUT/preview
$OUT/preview "$@" > $OUT/preview.pgm
python3 - $OUT/preview.pgm preview.png <<'EOF'
import struct, sys, zlib
d = open(sys.argv[1], 'rb').read()
head, w, h, _, pix = d.split(None, 4)[0], *map(int, d.split(None, 4)[1:4]), d.split(b'\n', 3)[3]
raw = b''.join(b'\0' + pix[y * w:(y + 1) * w] for y in range(h))
chunk = lambda t, c: struct.pack('>I', len(c)) + t + c + struct.pack('>I', zlib.crc32(t + c))
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 0, 0, 0, 0))
                              + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
EOF
echo "wrote preview.png"
