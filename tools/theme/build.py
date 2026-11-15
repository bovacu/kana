# Copyright (c) 2026 Borja Vazquez Cuesta. All rights reserved.

# The theme's generator: fude's themes as an RDE theme asset, for an app whose Settings come from data (the kana app's,
# with FUDE_SETTINGS_DATA: fude/drawing/app/settings_data.c).
#
#   python3 tools/theme/build.py <app>...   # after changing fude/drawing/base/theme.c (or kit.c's looks)
#
# fude/drawing/base/theme.c's table stays the one source of the colours (until the apps' chrome is data: RDE's
# docs/ui_editor_plan.md, "After P3"), so the theme file is made from it, never edited by hand:
#   apps/<app>/assets/ui/fude.rdetheme    RDE's theme (RDE's docs/ui_editor_design.md, 8.1)
# - its variants are fude's themes, in FUDE_THEME_ order (paper first, the default), and each theme's colours its
#   tokens, by theme.h's names (page, text, accent...);
# - the looks are fude/drawing/widgets/kit.c's, worked out here as kit.c works them out when it styles a button: a
#   hovered and a pressed colour from each base (fude_kit_press: darker on a light colour, lighter on a dark one, by
#   8 and 22, or the plain button's for a clear base), the label's colour on it, and the disabled look. Its presets are
#   kit's looks: plain, quiet, selected, primary, danger, chip and chip_on; then Settings' own: a language's button
#   and its name (quiet or chosen, corners of 12) and each theme's button, which shows that theme's page and text
#   whatever theme is on (theme_<name>, and theme_<name>_chosen ringed in the accent);
# - its fonts are the app's: Roboto, with the app's script font (apps/<app>/<app>.c's script_font, then latin_font)
#   as fallbacks, so the languages' names show in their own scripts;
# - its numbers are the sizes Settings' words have (fude/drawing/app/side.h's FUDE_SIDE_*_PX), 10.5 and 11.5 as they
#   are: a UI node's text size may have a fraction, which Slug draws (RDE's `size` and `font_rendering`), and the
#   looks' words are drawn from curves, as fude's own are (ui.c loads its fonts as Slug).
import os, re, sys

K = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
THEME_H = os.path.join(K, 'fude/drawing/base/theme.h')
THEME_C = os.path.join(K, 'fude/drawing/base/theme.c')
UI_FONT = 'assets/fonts/Roboto-Regular.ttf'   # draw.h's FUDE_DRAW_FONT_REGULAR

# Sizes in UI units (side.h, kit.h), and kit.c's corners.
NUMBERS = [
    ('radius', 10, "kit.c's buttons' corners"),
    ('card_radius', 18, "a card's corners (fude_kit_modal_restyle's 18)"),
    ('language_radius', 12, "a language's button (fude_side_refresh_settings)"),
    ('chip_radius', 999, 'a chip: round ends'),
    ('button_px', 13, "a button's words (kit.h's FUDE_KIT_TEXT_SCALE: 13 of the 32-pixel font)"),
    ('title_px', 20, "a card's title (FUDE_SIDE_TITLE_PX)"),
    ('header_px', 10.5, "a section's header (FUDE_SIDE_HEADER_PX)"),
    ('row_px', 14, "a setting's name (FUDE_SIDE_ROW_PX)"),
    ('small_px', 11.5, "notes and the credits (FUDE_SIDE_SMALL_PX)"),
    ('language_px', 11, "a language's name under its flag (side.c's fude_side_flag)"),
]


def fields():
    # theme.h's fude_theme: every rde_color, in order (the tokens' order in the file).
    with open(THEME_H, encoding='utf-8') as f:
        body = re.search(r'RDE_STRUCT \{(.*?)\} fude_theme;', f.read(), re.S).group(1)
    return re.findall(r'rde_color (\w+);', body)


def themes():
    # theme.c's FUDE_THEMES: [(name, {field: (r, g, b, a)})], in FUDE_THEME_ order.
    with open(THEME_C, encoding='utf-8') as f:
        text = f.read()
    table = re.search(r'FUDE_THEMES\[FUDE_THEME_COUNT\] = \{(.*?)\n\};', text, re.S).group(1)
    out = []
    for entry in re.finditer(r'\[FUDE_THEME_\w+\] = \{(.*?)\n    \},', table, re.S):
        e = entry.group(1)
        name = re.search(r'\.name = "(\w+)"', e).group(1)
        colors = {}
        for m in re.finditer(r'\.(\w+) = (C|CA)\(([^)]*)\)', e):
            v = [int(x) for x in m.group(3).split(',')]
            colors[m.group(1)] = tuple(v) if m.group(2) == 'CA' else tuple(v + [255])
        out.append((name, colors))
    return out


def shade(c, d):
    # theme.c's fude_theme_shade.
    return tuple(max(0, min(255, x + d)) for x in c[:3]) + (c[3],)


def press(c, amount):
    # kit.c's fude_kit_press: darker on a light colour, lighter on a dark one, by its luma.
    luma = 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]
    if abs(luma - 128.0) < 0.01:
        sys.exit('theme.c: a colour sits on fude_kit_press\'s edge (luma 128): float and double may disagree')
    return shade(c, -amount if luma > 128.0 else amount)


def derived(t):
    # What kit.c works out when it styles a button (fude_kit_button_colors), as tokens: each look's hovered and pressed
    # fill. A clear base (quiet) shows the plain button's colour as it is hovered, and that pressed a little.
    d = {}
    for look, base in (('button', 'button'), ('tint', 'tint'), ('accent', 'accent'), ('danger', 'danger')):
        d[look + '_hovered'] = press(t[base], 8)
        d[look + '_pressed'] = press(t[base], 22)
    d['quiet_pressed'] = press(t['button'], 14)
    d['grip_hovered'] = shade(t['grip'], 20)   # a scroll bar's thumb (side.c's fude_side_apply_theme)
    d['grip_pressed'] = shade(t['grip'], 40)
    return d


def rgba(c):
    return '{ %d, %d, %d, %d }' % c


def look(lines, name, cls, fill, text, hovered, pressed, disabled_fill, radius='$radius', border=None):
    # One look, as kit.c's fude_kit_button_colors makes it: the four states from one base, the label's colour on it.
    lines.append('')
    lines.append('[%s]' % name)
    if cls:
        lines.append('class = %s' % cls)
    lines += ['normal.fill = %s' % fill, 'normal.text = %s' % text, 'normal.radius = %s' % radius]
    if border:
        lines += ['normal.border_width = %s' % border[0], 'normal.border_color = %s' % border[1]]
    lines += ['hovered.fill = %s' % hovered, 'pressed.fill = %s' % pressed, 'disabled.fill = %s' % disabled_fill,
              'disabled.text = $button_text_disabled']


def app_fonts(app):
    # The app's script and Latin fonts (its info: apps/<app>/<app>.c), the UI font's fallbacks.
    with open(os.path.join(K, 'apps', app, app + '.c'), encoding='utf-8') as f:
        text = f.read()
    return [m.group(2) for m in re.finditer(r'\.(script_font|latin_font) = "([^"]+)"', text)]


def write(app):
    names = fields()
    table = themes()
    if [n.lower() for n, _ in table] != ['paper', 'washi', 'night', 'matcha', 'sakura']:
        sys.exit('theme.c: the themes are not Paper, Washi, Night, Matcha, Sakura in that order (FUDE_THEME_)')
    for n, t in table:
        missing = [f for f in names if f not in t]
        if missing:
            sys.exit('theme.c: %s has no %s' % (n, ', '.join(missing)))
    lines = [
        "// fude's themes for an app's Settings from data (fude/drawing/app/settings_data.c): RDE's theme asset. Made by",
        '// tools/theme/build.py from fude/drawing/base/theme.c (the colours) and fude/drawing/widgets/kit.c (the looks):',
        '// edit those, then run it; never edit this by hand.',
        '[theme]',
        'format = 1',
        "// fude's five themes, in FUDE_THEME_ order: Paper, the first, is the default",
        'variants = ' + ', '.join(n.lower() for n, _ in table),
    ]
    for i, (n, t) in enumerate(table):
        d = derived(t)
        lines.append('')
        if i == 0:
            lines.append("// %s's colours (theme.c), the default; then what kit.c works out from them" % n)
            lines.append('[colors]')
        else:
            lines.append("// %s's" % n)
            lines.append('[colors.%s]' % n.lower())
        lines += ['%s = %s' % (f, rgba(t[f])) for f in names]
        lines += ['%s = %s' % (k, rgba(v)) for k, v in d.items()]
        if i == 0:
            lines.append("// each theme's own button in Settings shows that theme, whatever theme is on: the same in every variant")
            lines.append('backdrop = { 0, 0, 0, 110 }')
            for pn, pt in table:
                p = pn.lower()
                lines += ['%s_page = %s' % (p, rgba(pt['page'])), '%s_page_hovered = %s' % (p, rgba(press(pt['page'], 8))),
                          '%s_page_pressed = %s' % (p, rgba(press(pt['page'], 22))), '%s_text = %s' % (p, rgba(pt['text'])),
                          '%s_outline = %s' % (p, rgba(pt['outline']))]
    lines += ['', "// sizes, in UI units", '[numbers]']
    for name, value, why in NUMBERS:   # (rdef has no comment after a value: each goes on its own line)
        lines += ['// ' + why, '%s = %g' % (name, value)]
    fallbacks = app_fonts(app)
    lines += ['', "// the app's UI font; its script's (and its Latin) font after it draw what Roboto lacks: the languages' names", '[fonts]',
              'body = ' + UI_FONT]
    if fallbacks:
        lines.append('body.fallbacks = ' + ', '.join(fallbacks))
    lines += ['', "// rde_ui's roles, for what no look covers (a widget's inner parts)", '[palette]',
              'surface = $surface', 'raised = $surface_2', 'control = $grip', 'accent = $accent', 'on_accent = $on_accent',
              'text = $text', 'text_muted = $text_soft', 'corner_radius = $radius']
    lines += ['', "// every button: kit.c's plain look (fude_kit_button, fude_kit_button_plain); its words from curves, as fude's are",
              '[class.button]', 'font = $body', 'size = $button_px', 'font_rendering = slug',
              'normal.fill = $button', 'normal.text = $button_text', 'normal.radius = $radius', 'hovered.fill = $button_hovered',
              'pressed.fill = $button_pressed', 'disabled.fill = $button', 'disabled.text = $button_text_disabled']
    lines += ['', "// every label: the text's colour (side.c's fude_side_label), from curves", '[class.label]', 'font = $body',
              'font_rendering = slug', 'normal.text = $text']
    lines += ['', "// a scroll area shows what it holds and no box of its own (side.c clears its rows' background)", '[class.scroll_area]',
              'normal.fill = { 0, 0, 0, 0 }']
    lines += ['', "// --- kit.c's looks ---"]
    look(lines, 'preset.plain', 'button', '$button', '$button_text', '$button_hovered', '$button_pressed', '$button')
    look(lines, 'preset.quiet', 'button', '{ 0, 0, 0, 0 }', '$button_text', '$button', '$quiet_pressed', '{ 0, 0, 0, 0 }')
    look(lines, 'preset.selected', 'button', '$tint', '$accent', '$tint_hovered', '$tint_pressed', '$button')
    look(lines, 'preset.primary', 'button', '$accent', '$on_accent', '$accent_hovered', '$accent_pressed', '$button')
    look(lines, 'preset.danger', 'button', '$danger', '$on_accent', '$danger_hovered', '$danger_pressed', '$button')
    look(lines, 'preset.chip', 'button', '$button', '$button_text', '$button_hovered', '$button_pressed', '$button', '$chip_radius')
    look(lines, 'preset.chip_on', 'button', '$accent', '$on_accent', '$accent_hovered', '$accent_pressed', '$button', '$chip_radius')
    lines += ['', "// a card over the dimmed backdrop (kit.c's fude_kit_modal_restyle: a panel with corners of 18 and a hairline)",
              '[preset.card]', 'class = image', 'normal.fill = $panel', 'normal.radius = $card_radius', 'normal.border_width = 1',
              'normal.border_color = $panel_border']
    lines += ['', "// the dimmed backdrop under a card (kit.c's fude_kit_modal_create: a button over the screen, with kit's corners)",
              '[preset.backdrop]', 'class = image', 'normal.fill = $backdrop', 'normal.radius = $radius']
    lines += ['', "// a section's header and the credits: the soft text", '[preset.soft]', 'class = label', 'normal.text = $text_soft']
    lines += ['', "// --- Settings' own ---", "// a language: quiet, or chosen, with corners of 12; its name under its flag in the button's colour"]
    look(lines, 'preset.language', 'button', '{ 0, 0, 0, 0 }', '$button_text', '$button', '$quiet_pressed', '{ 0, 0, 0, 0 }', '$language_radius')
    look(lines, 'preset.language_chosen', 'button', '$tint', '$accent', '$tint_hovered', '$tint_pressed', '$button', '$language_radius')
    lines += ['', '[preset.language_name]', 'class = label', 'normal.text = $button_text',
              '', '[preset.language_name_chosen]', 'class = label', 'normal.text = $accent']
    lines += ['', "// each theme's button, in that theme's page and text; the chosen one ringed in the accent of the theme that is on"]
    for pn, _ in table:
        p = pn.lower()
        for chosen in (False, True):
            look(lines, 'preset.theme_%s%s' % (p, '_chosen' if chosen else ''), 'button', '$%s_page' % p, '$%s_text' % p,
                 '$%s_page_hovered' % p, '$%s_page_pressed' % p, '$%s_page' % p,
                 border=('3', '$accent') if chosen else ('1', '$%s_outline' % p))
    out = os.path.join(K, 'apps', app, 'assets', 'ui', 'fude.rdetheme')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, 'w', encoding='utf-8') as f:
        f.write('\n'.join(lines) + '\n')
    print('%s: %d themes, %d colours each' % (os.path.relpath(out, K), len(table), len(names)))


if __name__ == '__main__':
    apps = sys.argv[1:]
    if not apps:
        sys.exit('usage: python3 tools/theme/build.py <app>...   (an app whose Settings come from data: kana)')
    for a in apps:
        write(a)
