#!/bin/sh
# Optional Linux smoke-test build (needs gcc/g++, cmake; no system SDL required, SDL is built from app/src/main/cpp).
#   sh tools/build_host.sh
#   mkdir -p /tmp/z3t && cd /tmp/z3t && ln -sf "$OLDPWD"/app/src/main/assets/data data
#   SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy Z3T_LANG=ar "$OLDPWD"/build_host/main
cd "$(dirname "$0")/.." || exit 1
cmake -S app/src/main/cpp -B build_host -DCMAKE_BUILD_TYPE=Release \
  -DSDL_WAYLAND=OFF -DSDL_X11=OFF -DSDL_KMSDRM=OFF -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_ALSA=OFF || exit 1
cmake --build build_host -j2
