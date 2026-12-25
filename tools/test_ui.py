"""Exercise real LVGL widgets with an in-memory framebuffer."""
import subprocess
from PIL import Image
from host_build import OUT, build

exe = build('test_ui', ['tests/test_ui.c'])
subprocess.run([exe], cwd=OUT, check=True, timeout=90)
for ppm in OUT.glob('*.ppm'):
    with Image.open(ppm) as image:
        image.save(ppm.with_suffix('.png'))
print(f'UI integration and snapshots: PASS; {OUT}')
