#!/usr/bin/env python3
"""usage: check.py RUN_FOLDER. Layer 2 of a run of boot.scn against the loading screen.

Each pixel is the index in art/loading/screen.png."""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
run = sys.argv[1]
ram = open(run + '/dump-loading-ram.bin', 'rb').read()[:49152]
want = Image.open(ROOT + '/art/loading/screen.png').tobytes()
wrong = sum(a != b for a, b in zip(ram, want))
print('equal' if not wrong else f'DIFFERENT: {wrong}')
sys.exit(bool(wrong))
