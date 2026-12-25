"""Build the LVGL host programs with the same configuration and compiler."""
from concurrent.futures import ThreadPoolExecutor
import hashlib
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build-check' / 'ui-host'
LVGL = ROOT / 'Middlewares' / 'LVGL'


def build(name, extra_sources, libraries=()):
    OUT.mkdir(parents=True, exist_ok=True)
    config = (LVGL / 'lv_conf.h').read_text(encoding='utf-8')
    for macro, value in [('LV_ASSERT_HANDLER_INCLUDE', '<stdlib.h>'),
                         ('LV_ASSERT_HANDLER', 'exit(1);')]:
        config = re.sub(r'^#define ' + macro + r' .*$', f'#define {macro} {value}',
                        config, flags=re.M)
    (OUT / 'lv_conf_host.h').write_text(config, encoding='utf-8')
    flags = ['-std=c99', '-O1', '-DLV_CONF_PATH=lv_conf_host.h',
             '-Ibuild-check/ui-host', '-Itests/ui_mocks', '-ICore/Inc',
             '-ICore/APP', '-ICore/UI', '-IMiddlewares/LVGL']
    digest = hashlib.sha256(config.encode())
    digest.update(repr(flags).encode())
    digest.update(subprocess.check_output(['gcc', '-v'], stderr=subprocess.STDOUT))
    for header in sorted(LVGL.rglob('*.h')):
        digest.update(header.relative_to(ROOT).as_posix().encode())
        digest.update(header.read_bytes())
    # Content-address the LVGL objects; always rebuild project sources.
    def compile_one(source):
        if source.is_relative_to(LVGL):
            key = digest.copy()
            key.update(source.relative_to(ROOT).as_posix().encode())
            key.update(source.read_bytes())
            obj = OUT / (key.hexdigest() + '.o')
            if obj.is_file():
                return obj
        else:
            obj = OUT / (name + '_' + source.stem + '.o')
        tmp = obj.with_suffix('.tmp')
        subprocess.run(['gcc', *flags, '-c', source, '-o', tmp], cwd=ROOT, check=True)
        tmp.replace(obj)
        return obj

    sources = sorted((LVGL / 'src').rglob('*.c'))
    sources += [ROOT / 'Core/UI/com_font_14.c', ROOT / 'Core/APP/com_parse.c']
    sources += [ROOT / s for s in extra_sources]
    with ThreadPoolExecutor(max_workers=4) as pool:
        objects = list(pool.map(compile_one, sources))
    response = OUT / (name + '.rsp')
    response.write_text('\n'.join(o.name for o in objects), encoding='ascii')
    exe = OUT / (name + '.exe')
    subprocess.run(['gcc', '@' + response.name, '-lm', *libraries, '-o', exe],
                   cwd=OUT, check=True)
    return exe
