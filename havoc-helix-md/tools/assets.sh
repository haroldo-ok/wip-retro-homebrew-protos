#!/bin/bash
set -e; mkdir -p ../gen ../shots; python3 frames.py; python3 palfit.py; CYC=131000 NL=6912 python3 stream.py 0.8 1 -d; python3 build_scene.py; python3 gfx.py; python3 fm.py
