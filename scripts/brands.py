"""Embed the same 34 px provider badges into the two LVGL builds."""
from pathlib import Path
from PIL import Image
from face import BRAND_X, BRAND_Y, BRAND_SIZE

providers = {
    'muse': 'muse', 'google/gemini': 'gemini', 'openai/': 'openai',
    'qwen/': 'qwen', 'deepseek/': 'deepseek', 'mistralai/': 'mistral',
    'black-forest-labs/': 'flux', 'anthropic/': 'claude', 'x-ai/': 'grok',
    'meta-llama/': 'meta', 'moonshotai/': 'kimi', 'z-ai/': 'zai',
    '': 'openrouter',
}


def with_brands(ui, folder, simulator=False):
    definitions = []
    matches = []
    for prefix, icon in providers.items():
        image = Image.open(Path(__file__).with_name('brands') / (icon + '.png')).convert('RGBA')
        assert image.size == (34, 34)
        pixels = ','.join(map(str, image.tobytes('raw', 'BGRA')))
        definitions.append(f'''static const uint8_t brand_{icon}_pixels[] = {{{pixels}}};
static const lv_image_dsc_t brand_{icon} = {{
    .header = {{ .magic=LV_IMAGE_HEADER_MAGIC, .cf=LV_COLOR_FORMAT_ARGB8888, .w=34, .h=34, .stride=136 }},
    .data_size=sizeof brand_{icon}_pixels, .data=brand_{icon}_pixels
}};''')
        matches.append((f'if (!strncmp(id,"{prefix}",{len(prefix)})) ' if prefix else '') +
                       f'return &brand_{icon};')
    source = '\n'.join(definitions) + '''
static const lv_image_dsc_t *brand_for(const char *id) {
    ''' + '\n    '.join(matches) + '''
}
static lv_obj_t *brand_view;
static const lv_image_dsc_t *brand_current;
'''
    if simulator:
        source += '''
static char brand_id[224]="muse";
void pod_brand_set(const char *id) { snprintf(brand_id,sizeof brand_id,"%.223s",id); }
static const char *pod_brand_id(void) { return brand_id; }
'''
    else:
        source += 'extern const char *pod_brand_id(void);\n'
    source += '''
static void brand_update(void) {
    if (!brand_view) return;
    const lv_image_dsc_t *next=brand_for(pod_brand_id());
    if (brand_current!=next) {
        lv_image_set_src(brand_view,next);
        brand_current=next;
    }
}
'''
    path = folder / 'pod_brands.h'
    if not path.exists() or path.read_text() != source:
        path.write_text(source)
    anchor = '    s_canvas = lv_image_create(face);'
    if ui.count(anchor) != 1 or ui.count('    muse_latest_reply_tick();') != 1:
        raise RuntimeError('Unexpected SDK face layout')
    ui = ui.replace('static lv_obj_t *s_face;', '#include "pod_brands.h"\nstatic lv_obj_t *s_face;')
    ui = ui.replace(anchor, anchor + f'''
    brand_view = lv_image_create(face);
    lv_obj_remove_flag(brand_view, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_scale(brand_view, {round(256 * BRAND_SIZE / 34)});
    lv_obj_align(brand_view, LV_ALIGN_CENTER, {BRAND_X}, {BRAND_Y});
    brand_current = NULL;
    brand_update();''')
    return ui.replace('    muse_latest_reply_tick();', '    muse_latest_reply_tick();\n    brand_update();')
