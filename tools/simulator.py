"""Launch the Windows simulator or run a headless pointer smoke test."""
import argparse
import subprocess
import sys
from host_build import build

parser = argparse.ArgumentParser(description=__doc__)
mode = parser.add_mutually_exclusive_group()
mode.add_argument('--test', action='store_true', help='Run without opening a window')
mode.add_argument('--build-only', action='store_true')
args = parser.parse_args()
if sys.platform != 'win32':
    parser.error('The simulator requires Windows with MinGW-w64 GCC.')
exe = build('COMTOOL-Simulator', ['Core/UI/COM_UI.c', 'simulator/desktop.c',
                                'simulator/virtual_bus.c'], ['-lgdi32', '-luser32', '-static'])
print(exe, flush=True)
if args.test:
    subprocess.run([exe, '--test'], timeout=30, check=True)
elif not args.build_only:
    subprocess.run([exe], check=True)
