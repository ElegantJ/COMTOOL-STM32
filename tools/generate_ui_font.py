"""Generate the UI's exact CJK subset as LVGL v8, 4bpp, uncompressed ROM data.
Requires Pillow and fontTools only for regeneration. Firmware builds need neither.
"""
from pathlib import Path
import argparse, hashlib, json, re

root = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser()
p.add_argument('--font', default='C:/Windows/Fonts/NotoSansSC-VF.ttf')
p.add_argument('--check', action='store_true')
args = p.parse_args()
source = (root/'Core/UI/COM_UI.c').read_text(encoding='utf-8')
strings = re.findall(r'"(?:[^"\\]|\\.)*"', source)
chars = sorted({c for text in strings for c in text if ord(c) > 127})
manifest_path = root/'Core/UI/fonts/manifest.json'
if args.check:
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    missing = set(chars) - set(manifest['characters'])
    assert not missing, 'Missing UI glyphs: '+repr(missing)
    print(f'Font coverage: {len(chars)} UI characters, no missing glyphs')
    raise SystemExit(0)
font_path = Path(args.font)
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
tt = TTFont(font_path)
cmap = tt.getBestCmap()
assert all(ord(c) in cmap for c in chars), 'Source font is missing requested glyphs'
font = ImageFont.truetype(str(font_path), 14)
if 'fvar' in tt:
    font.set_variation_by_axes([500 if a.axisTag == 'wght' else a.defaultValue for a in tt['fvar'].axes])
bitmap, desc = [], ['    {0, 0, 0, 0, 0, 0},']
for c in chars:
    left, top, right, bottom = font.getbbox(c, anchor='ls')
    width, height = right-left, bottom-top
    image = Image.new('L', (width,height))
    ImageDraw.Draw(image).text((-left,-top),c,font=font,fill=255,anchor='ls')
    pixels = [(v*15+127)//255 for v in image.getdata()]
    if len(pixels)%2: pixels.append(0)
    desc.append(f'    {{{len(bitmap)}, {round(font.getlength(c)*16)}, {width}, {height}, {left}, {-bottom}}}, /* U+{ord(c):04X} */')
    bitmap.extend((pixels[i]<<4)|pixels[i+1] for i in range(0,len(pixels),2))
start = ord(chars[0])
offsets = ','.join(str(ord(c)-start) for c in chars)
hexlines = ['    '+','.join(f'0x{b:02x}' for b in bitmap[i:i+20])+',' for i in range(0,len(bitmap),20)]
out = '''/* Generated Noto Sans SC subset, SIL Open Font License 1.1.
 * See fonts/NOTICE.txt and fonts/OFL.txt. Regenerate: tools/generate_ui_font.py.
 * ROM bitmaps / descriptors, no glyph cache allocation. */
#include "lvgl.h"
static const uint8_t bitmap[] = {
'''+ '\n'.join(hexlines)+ '\n};\nstatic const lv_font_fmt_txt_glyph_dsc_t glyphs[] = {\n'+ '\n'.join(desc)+ '''
};
static const uint16_t unicodes[] = {'''+offsets+'''};
static const lv_font_fmt_txt_cmap_t cmaps[] = {{
    .range_start = '''+str(start)+''', .range_length = '''+str(ord(chars[-1])-start+1)+''', .glyph_id_start = 1,
    .unicode_list = unicodes, .glyph_id_ofs_list = NULL, .list_length = '''+str(len(chars))+''', .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY
}};
static const lv_font_fmt_txt_dsc_t description = {
    .glyph_bitmap = bitmap, .glyph_dsc = glyphs, .cmaps = cmaps,
    .kern_dsc = NULL, .kern_scale = 0, .cmap_num = 1, .bpp = 4,
    .kern_classes = 0, .bitmap_format = 0, .cache = NULL
};
const lv_font_t com_font_14 = {
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = 18, .base_line = 4, .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1, .underline_thickness = 1,
    .dsc = &description, .fallback = &lv_font_montserrat_14
};
'''
(root/'Core/UI/com_font_14.c').write_text(out,encoding='utf-8')
manifest_path.parent.mkdir(exist_ok=True)
metadata = {str(key):next((n.toUnicode() for n in tt['name'].names if n.nameID==key),'') for key in (0,1,13,14)}
manifest_path.write_text(json.dumps({'source':font_path.name,'sha256':hashlib.sha256(font_path.read_bytes()).hexdigest(),'size':14,'weight':500,'bpp':4,'bitmap_bytes':len(bitmap),'characters':''.join(chars),'metadata':metadata},ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
(manifest_path.parent/'NOTICE.txt').write_text('COMTOOL UI font subset\nSource: Noto Sans SC\n'+metadata['0']+'\n\n'+metadata['13']+'\n'+metadata['14']+'\n\nModified: 14 px, weight 500, UI-only glyphs, LVGL 4bpp bitmaps.\nSubset name: com_font_14. Latin and symbols fall back to LVGL Montserrat 14.\n',encoding='utf-8')
print(f'Generated {len(chars)} glyphs; bitmap {len(bitmap)} bytes in Flash')
