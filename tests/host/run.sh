#!/bin/sh
# Builds and runs the host tests; renders PNG screenshots of the OLED UI into ./out
set -e
cd "$(dirname "$0")"
mkdir -p out && cd out
g++ -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter ../render_test.cpp ../../../src/core/oledui/nav_bus.cpp \
  ../../../src/core/oledui/oled_canvas.cpp ../../../src/core/oledui/oled_icons.cpp ../../../src/core/oledui/oled_ui.cpp -o render_test
./render_test
g++ -std=c++17 ../gpio_guard_test.cpp -o gpio_guard_test && echo "GPIO GUARD COMPILE-TIME CHECK OK"
g++ -std=c++17 -Wall -Wextra ../button_test.cpp ../../../src/core/oledui/nav_bus.cpp -o button_test && ./button_test
python3 -I - <<'PY'
from PIL import Image
import glob
for f in glob.glob("*.pgm"):
    Image.open(f).resize((512,256), Image.NEAREST).save(f.replace(".pgm",".png"))
PY
