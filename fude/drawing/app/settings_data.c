// Copyright (c) 2026 Borja Vazquez Cuesta. All rights reserved.

#include "drawing/app/settings_data.h"
#include "drawing/app/ui.h"
#include "drawing/app/look.h"
#include "drawing/base/redraw.h"
#include "drawing/base/draw.h"
#include "drawing/base/text.h"
#include "drawing/base/theme.h"

// ===========================================================================
// See settings_data.h.
//
// The scene's UI nodes are found once it is loaded, by their paths (rde_scene_ui_find): their ids are the scene's
// records, which outlive the widgets a theme's variant makes again. A widget is asked for each time one is wanted
// (rde_scene_ui_get_widget), since a rebuild makes it anew.
//
// What the code puts on the scene follows two rules of RDE's canvases (rde.h: rde_scene_canvas_rebuild): a node code
// puts on the canvas's root stays through a rebuild, and one put under a UI node's widget goes with it. So Licences'
// and Your data's cards go on the root (moved there from the UI's canvas: they open over the card, and a canvas draws
// over the canvases of a lower sort_order, the UI's among them), and the app's sections, in the empty box's widget,
// are built again after each rebuild. Each section goes in a box of its own, as tall as it lays itself out: the
// scene's rows are a vertical box, so About follows the sections down, and what scrolls is as tall as all of them.
//
// Every value the code sets goes through the UI node API (rde_scene_ui_set_field), so it is the record's and a rebuild
// keeps it: a button's style (its mark), About's text, and the heights of what the code measures (the sections, About).
// ===========================================================================

#if defined(FUDE_SETTINGS_DATA)

#define FUDE_SETTINGS_DATA_SCENE "assets/ui/settings.rdescene"
#define FUDE_SETTINGS_DATA_THEME "assets/ui/fude.rdetheme"
#define FUDE_SETTINGS_DATA_ROWS  "frame/card/body/rows/"   // Where the rows are, under the canvas.
// The scene's rows put the centre of a row's first line this far under the row's top (About's label in its row), so a
// section's box is laid out from there: the section's first row then sits where side.c's layout puts it.
#define FUDE_SETTINGS_DATA_FIRST_LINE 29.0f
// About's words' size: the theme's small_px (side.h's FUDE_SIDE_SMALL_PX, 11.5, as a whole number).
#define FUDE_SETTINGS_DATA_SMALL_PX   11.0f

// The theme's variants, in FUDE_THEME_ order (tools/theme/build.py writes them so, and checks it).
static const c8* const FUDE_SETTINGS_DATA_VARIANTS[FUDE_THEME_COUNT] = { "paper", "washi", "night", "matcha", "sakura" };
// The languages' buttons, in FUDE_TEXT_LANGUAGE_LIST's order.
static const c8* const FUDE_SETTINGS_DATA_LANGUAGES[FUDE_TEXT_LANGUAGES] = { "en", "es", "pt", "ja", "fr" };
// The three sizes' buttons (the paper's and the interface's), and the pen's two widths.
static const c8* const FUDE_SETTINGS_DATA_SIZES[3]  = { "small", "medium", "large" };
static const c8* const FUDE_SETTINGS_DATA_WIDTHS[2] = { "even", "pressure" };

// A button whose mark the code sets: its UI node, and the style set last (so a style is set only when it changes, which
// makes its widget's look again).
typedef struct {
    rde_scene_ui_id id;
    const c8*       style;
} fude_settings_mark;

static struct {
    struct fude_ui*    ui;
    rde_scene*         scene;
    rde_scene_theme*   theme;          // Held from before the scene loads, so its variant is set before the card is made.
    rde_scene_node_id  canvas;
    b8                 shown;
    u32                variant;        // The variant set last.
    u32                language;       // The text revision its words were rendered in (text.h: fude_text_revision).
    rde_scene_ui_id    body, rows, sections, about_text;
    fude_settings_mark themes[FUDE_THEME_COUNT];
    fude_settings_mark languages[FUDE_TEXT_LANGUAGES];
    fude_settings_mark names[FUDE_TEXT_LANGUAGES];   // A language's name, under its flag: the button's colour.
    fude_settings_mark widths[2];
    fude_settings_mark papers[3];
    fude_settings_mark ui_sizes[3];
    rde_ui_node*       boxes[FUDE_EXTENSION_SECTIONS];   // The sections' boxes, in the empty box's widget; NULL: none.
    rde_ui_node*       cards[4];       // Your data's backdrop and card, then Licences': moved onto the scene's root.
    b8                 attached;       // The code's part is on the scene.
} fude_settings_data;

// --- the handlers -----------------------------------------------------------------------

// Each button's argument as its press (side.h: fude_side_settings_press), the code version's button's. An argument
// that is none of the handler's is warned about and pressed nowhere.
RDE_INTERNAL void fude_settings_press(FUDE_SIDE_PRESS_ _what, i32 _value, const c8* _handler, const c8* _arg) {
    if(_value < 0) {
        rde_log_level(RDE_LOG_LEVEL_WARNING, "settings: %s(%s): not one of its arguments", _handler, _arg);
        return;
    }
    if(fude_settings_data.ui != NULL) {
        fude_side_settings_press(fude_settings_data.ui, _what, (u32)_value);
        fude_redraw_changed();   // (render on demand: a press is delivered in the scene's update, after its event)
    }
}

// Returns _arg's place among _names (_count of them), or -1.
RDE_INTERNAL i32 fude_settings_arg(const c8* _arg, const c8* const* _names, u32 _count) {
    for(u32 _i = 0; _i < _count; _i++) {
        if(rde_strcmp(_arg, _names[_i]) == 0) {
            return (i32)_i;
        }
    }
    return -1;
}

// on_theme(N): a theme, by its place (FUDE_THEME_).
RDE_INTERNAL void fude_settings_on_theme(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    const c8* _a = _payload->arg;
    const i32 _t = _a[0] >= '0' && _a[0] < '0' + (i32)FUDE_THEME_COUNT && _a[1] == 0 ? _a[0] - '0' : -1;
    fude_settings_press(FUDE_SIDE_PRESS_THEME, _t, "on_theme", _a);
}

// on_language(ES-ES): a language, by its code (rde_localization_language_code).
RDE_INTERNAL void fude_settings_on_language(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    i32 _found = -1;
    for(u32 _i = 0; _i < FUDE_TEXT_LANGUAGES; _i++) {
        if(rde_strcmp(_payload->arg, rde_localization_language_code(FUDE_TEXT_LANGUAGE_LIST[_i].language)) == 0) {
            _found = (i32)_i;
        }
    }
    fude_settings_press(FUDE_SIDE_PRESS_LANGUAGE, _found, "on_language", _payload->arg);
}

// on_width(even | pressure).
RDE_INTERNAL void fude_settings_on_width(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    fude_settings_press(FUDE_SIDE_PRESS_WIDTH, fude_settings_arg(_payload->arg, FUDE_SETTINGS_DATA_WIDTHS, 2u), "on_width", _payload->arg);
}

// on_paper(small | medium | large).
RDE_INTERNAL void fude_settings_on_paper(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    fude_settings_press(FUDE_SIDE_PRESS_PAPER, fude_settings_arg(_payload->arg, FUDE_SETTINGS_DATA_SIZES, 3u), "on_paper", _payload->arg);
}

// on_ui_size(small | medium | large).
RDE_INTERNAL void fude_settings_on_ui_size(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    fude_settings_press(FUDE_SIDE_PRESS_UI_SIZE, fude_settings_arg(_payload->arg, FUDE_SETTINGS_DATA_SIZES, 3u), "on_ui_size", _payload->arg);
}

// on_close (Close, and a tap on the backdrop), on_licences, on_data: no argument.
RDE_INTERNAL void fude_settings_on_close(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    fude_settings_press(FUDE_SIDE_PRESS_CLOSE, 0, "on_close", _payload->arg);
}

// See above.
RDE_INTERNAL void fude_settings_on_licences(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    fude_settings_press(FUDE_SIDE_PRESS_LICENCES, 0, "on_licences", _payload->arg);
}

// See above.
RDE_INTERNAL void fude_settings_on_data(rde_scene* _scene, rde_scene_node_id _node, any _data, rde_scene_node_id _source, const rde_scene_payload* _payload) {
    RDE_UNUSED(_scene); RDE_UNUSED(_node); RDE_UNUSED(_data); RDE_UNUSED(_source);
    fude_settings_press(FUDE_SIDE_PRESS_DATA, 0, "on_data", _payload->arg);
}

void fude_settings_data_register(void) {
    static b8 _registered = false;
    if(_registered) {
        return;
    }
    _registered = true;
    rde_scene_behaviour_register(&(rde_scene_behaviour){ .name = "fude_settings" });
    static const struct { const c8* name; rde_scene_handler_fn fn; } _HANDLERS[] = {
        { "on_theme", fude_settings_on_theme }, { "on_language", fude_settings_on_language }, { "on_width", fude_settings_on_width },
        { "on_paper", fude_settings_on_paper }, { "on_ui_size", fude_settings_on_ui_size }, { "on_close", fude_settings_on_close },
        { "on_licences", fude_settings_on_licences }, { "on_data", fude_settings_on_data },
    };
    for(u32 _i = 0; _i < sizeof(_HANDLERS) / sizeof(_HANDLERS[0]); _i++) {
        rde_scene_behaviour_add_handler("fude_settings", _HANDLERS[_i].name, _HANDLERS[_i].fn);
    }
}

b8 fude_settings_data_on(void) {
    return !fude_look_has("--settings-code");
}

// --- the scene ------------------------------------------------------------------------------

// The UI node at _path under the rows (or the canvas, for _rows false); a scene without it is an app built wrong, so
// it is said and the node is none (each call on it then fails, said by RDE).
RDE_INTERNAL rde_scene_ui_id fude_settings_find(const c8* _path, b8 _rows) {
    c8 _full[160];   // (the longest path here is under 60 bytes)
    rde_snprintf(_full, sizeof(_full), "%s%s", _rows ? FUDE_SETTINGS_DATA_ROWS : "", _path);
    const rde_scene_ui_id _id = rde_scene_ui_find(fude_settings_data.scene, fude_settings_data.canvas, _full);
    if(_id == RDE_SCENE_UI_ID_INVALID) {
        rde_log_level(RDE_LOG_LEVEL_WARNING, "settings: %s has no %s", FUDE_SETTINGS_DATA_SCENE, _full);
    }
    return _id;
}

// Finds a marked button: _row's _name.
RDE_INTERNAL fude_settings_mark fude_settings_mark_of(const c8* _row, const c8* _name) {
    c8 _path[96];
    rde_snprintf(_path, sizeof(_path), "%s/%s", _row, _name);
    return (fude_settings_mark){ fude_settings_find(_path, true), NULL };
}

// Sets a marked node's style, when it is not that already.
RDE_INTERNAL void fude_settings_mark_set(fude_settings_mark* _mark, const c8* _style) {
    if(_mark->style == NULL || rde_strcmp(_mark->style, _style) != 0) {
        _mark->style = _style;
        rde_scene_ui_set_field(fude_settings_data.scene, _mark->id, "style", _style);
    }
}

// Sets a UI node's preferred height (its width is its box's).
RDE_INTERNAL void fude_settings_set_height(rde_scene_ui_id _id, f32 _h) {
    c8 _v[64];
    rde_snprintf(_v, sizeof(_v), "{ 0, %g }", (f64)_h);
    rde_scene_ui_set_field(fude_settings_data.scene, _id, "preferred_size", _v);
}

// The width inside the card's margins: the card's width as the scene's size classes make it (side.c's: the card is
// FUDE_SIDE_CARD_W wide, or the screen less its margins), less the rows' padding (the card's margin).
RDE_INTERNAL f32 fude_settings_inner_width(struct fude_ui* _ui) {
    const rde_vec_2F _screen = fude_kit_screen_size(_ui->window);
    return rde_math_min_f32(FUDE_SIDE_CARD_W, _screen.x - 2.0f * FUDE_SIDE_MARGIN) - 2.0f * FUDE_SIDE_CARD_MARGIN;
}

// How many sections the app adds to Settings (extension.h), up to FUDE_EXTENSION_SECTIONS, as side.c counts them.
RDE_INTERNAL u32 fude_settings_section_count(const struct fude_ui* _ui) {
    const fude_extension* _ext = fude_app_ext(_ui->app);
    return _ext->sections == NULL ? 0u : _ext->section_count < FUDE_EXTENSION_SECTIONS ? _ext->section_count : FUDE_EXTENSION_SECTIONS;
}

// Measures what the code puts in the rows and gives the rows their heights: each section's box as tall as the section
// lays itself out (its layout from the box's top, as side.c lays it out in the card), About's text as tall as its
// lines (side.c's measure), and what scrolls as tall as every row (each a row of the scene's, with its height, or one
// the code measured).
RDE_INTERNAL void fude_settings_measure(struct fude_ui* _ui) {
    const f32 _lw = fude_settings_inner_width(_ui);
    f32       _sections_h = 0.0f;
    for(u32 _i = 0; _i < FUDE_EXTENSION_SECTIONS; _i++) {
        if(fude_settings_data.boxes[_i] == NULL) {
            continue;
        }
        const fude_extension_section* _s = &fude_app_ext(_ui->app)->sections[_i];
        // Laid out from 0 to learn how far down it goes (to where the next row's first line is), then from its box's
        // top: its first line FUDE_SETTINGS_DATA_FIRST_LINE under it, and the next row's that far under its bottom.
        const f32 _h = -(_s->layout(_ui, 0.0f, 0.0f, _lw));
        _s->layout(_ui, _h - FUDE_SETTINGS_DATA_FIRST_LINE, 0.0f, _lw);
        rde_ui_node_set_preferred_size(fude_settings_data.boxes[_i], (rde_vec_2F){ _lw, _h });
        _sections_h += _h;
    }
    fude_settings_set_height(fude_settings_data.sections, _sections_h);
    const u32 _lines = fude_draw_text_wrap_lines(_ui->font, (f32)FUDE_KIT_FONT_SIZE, fude_side_about_text(), FUDE_SETTINGS_DATA_SMALL_PX, _lw - 12.0f);
    fude_settings_set_height(fude_settings_data.about_text, (f32)_lines * FUDE_SETTINGS_DATA_SMALL_PX * 1.4f + 8.0f);
    // The rows' box: its rows' heights (each the one in effect for the screen: rde_scene_ui_resolve_field) one under
    // the other.
    f32 _total = 0.0f;
    for(u32 _i = 0; _i < rde_scene_ui_child_count(fude_settings_data.scene, fude_settings_data.rows); _i++) {
        const rde_scene_ui_id _row = rde_scene_ui_get_child(fude_settings_data.scene, fude_settings_data.rows, _i);
        rde_str               _v   = rde_scene_ui_resolve_field(fude_settings_data.scene, _row, "preferred_size", NULL, NULL);
        rde_vec_2F            _size = { 0.0f, 0.0f };
        rde_sscanf(rde_str_to_char_ptr(&_v), "{ %f, %f }", &_size.x, &_size.y);
        rde_str_free(&_v);
        _total += _size.y;
    }
    // What scrolls: the card's width by the rows' height (the rows' box fills it, from the top: a shorter one than the view
    // does not scroll).
    c8 _content[64];
    rde_snprintf(_content, sizeof(_content), "{ %g, %g }", (f64)(_lw + 2.0f * FUDE_SIDE_CARD_MARGIN), (f64)_total);
    rde_scene_ui_set_field(fude_settings_data.scene, fude_settings_data.body, "content_size", _content);
}

// Styles what the code made on the card from the theme on: the app's sections (their own restyle), and the rows' scroll
// bar, which no theme's look covers (rde_ui's scroll area takes its colours from code), as side.c styles its own.
RDE_INTERNAL void fude_settings_style_code(struct fude_ui* _ui) {
    for(u32 _i = 0; _i < FUDE_EXTENSION_SECTIONS; _i++) {
        if(fude_settings_data.boxes[_i] != NULL) {
            fude_app_ext(_ui->app)->sections[_i].restyle(_ui);
        }
    }
    const fude_theme*   _t    = fude_theme_active();
    rde_ui_scroll_area* _body = (rde_ui_scroll_area*)rde_scene_ui_get_widget(fude_settings_data.scene, fude_settings_data.body);
    rde_ui_scroll_area_set_track_color(_body, (rde_color){ 0, 0, 0, 0 });
    rde_ui_scroll_area_set_thumb_colors(_body, _t->grip, fude_theme_shade(_t->grip, 20), fude_theme_shade(_t->grip, 40));
}

// Builds the app's sections (extension.h) in the empty box's widget, each in a box of its own, as side.c builds them
// on its card; then they are measured with the rest, and styled.
RDE_INTERNAL void fude_settings_build_sections(struct fude_ui* _ui) {
    rde_ui_node* _box = rde_scene_ui_get_widget(fude_settings_data.scene, fude_settings_data.sections);
    for(u32 _i = 0; _i < fude_settings_section_count(_ui); _i++) {
        fude_settings_data.boxes[_i] = rde_ui_node_create(NULL);
        rde_ui_node_add_child(_box, fude_settings_data.boxes[_i]);
        fude_app_ext(_ui->app)->sections[_i].build(_ui, fude_settings_data.boxes[_i]);
    }
    fude_settings_measure(_ui);
    fude_settings_style_code(_ui);
}

// Lets go of the sections' boxes, and what is in them, when the widget they are in is not about to go with them.
RDE_INTERNAL void fude_settings_drop_sections(b8 _destroy) {
    for(u32 _i = 0; _i < FUDE_EXTENSION_SECTIONS; _i++) {
        if(_destroy && fude_settings_data.boxes[_i] != NULL) {
            rde_ui_node_destroy(fude_settings_data.boxes[_i]);
        }
        fude_settings_data.boxes[_i] = NULL;
    }
}

// Loads the theme (its variant set to the theme on, so the card is made once, in it), then the scene, hidden, and
// finds the UI nodes the code touches.
RDE_INTERNAL b8 fude_settings_load(struct fude_ui* _ui) {
    fude_settings_data.theme = rde_scene_theme_load(FUDE_SETTINGS_DATA_THEME);
    if(fude_settings_data.theme != NULL) {
        fude_settings_data.variant = (u32)fude_theme_index();
        rde_scene_theme_set_variant(FUDE_SETTINGS_DATA_THEME, FUDE_SETTINGS_DATA_VARIANTS[fude_settings_data.variant]);
    }
    fude_settings_data.scene = rde_scene_load(FUDE_SETTINGS_DATA_SCENE, NULL);
    if(fude_settings_data.scene == NULL) {
        return false;   // (RDE said why; Settings then does not open)
    }
    fude_settings_data.ui       = _ui;
    fude_settings_data.language = fude_text_revision();
    fude_settings_data.canvas   = rde_scene_node_find(fude_settings_data.scene, rde_scene_get_root(fude_settings_data.scene), "settings");
    rde_scene_node_set_active(fude_settings_data.scene, fude_settings_data.canvas, false);
    fude_settings_data.shown = false;
    fude_settings_data.body       = fude_settings_find("frame/card/body", false);
    fude_settings_data.rows       = fude_settings_find("frame/card/body/rows", false);
    fude_settings_data.sections   = fude_settings_find("app_sections", true);
    fude_settings_data.about_text = fude_settings_find("about_text", true);
    for(u32 _i = 0; _i < FUDE_THEME_COUNT; _i++) {
        fude_settings_data.themes[_i] = fude_settings_mark_of("themes", FUDE_SETTINGS_DATA_VARIANTS[_i]);
    }
    for(u32 _i = 0; _i < FUDE_TEXT_LANGUAGES; _i++) {
        fude_settings_data.languages[_i] = fude_settings_mark_of("languages", FUDE_SETTINGS_DATA_LANGUAGES[_i]);
        c8 _name[32];
        rde_snprintf(_name, sizeof(_name), "%s/name", FUDE_SETTINGS_DATA_LANGUAGES[_i]);
        fude_settings_data.names[_i] = fude_settings_mark_of("languages", _name);
        // Only the languages the app offers (text.h): an app that teaches none has no fourth.
        if(!fude_text_language_shown(_i)) {
            rde_scene_ui_set_field(fude_settings_data.scene, fude_settings_data.languages[_i].id, "active", "false");
        }
    }
    for(u32 _i = 0; _i < 2u; _i++) {
        fude_settings_data.widths[_i] = fude_settings_mark_of("width", FUDE_SETTINGS_DATA_WIDTHS[_i]);
    }
    for(u32 _i = 0; _i < 3u; _i++) {
        fude_settings_data.papers[_i]   = fude_settings_mark_of("paper", FUDE_SETTINGS_DATA_SIZES[_i]);
        fude_settings_data.ui_sizes[_i] = fude_settings_mark_of("ui_size", FUDE_SETTINGS_DATA_SIZES[_i]);
    }
    return true;
}

void fude_settings_data_attach(struct fude_ui* _ui) {
    fude_settings_data.ui = _ui;
    if(fude_settings_data.scene == NULL || fude_settings_data.attached) {
        return;
    }
    fude_settings_data.attached = true;
    // Its words are text ids: a change of language (the UI is built again for one) renders them again, as RDE asks of
    // a game that loads its language itself (rde.h: rde_ui_invalidate_localization).
    if(fude_settings_data.language != fude_text_revision()) {
        fude_settings_data.language = fude_text_revision();
        rde_ui_invalidate_localization();
    }
    // Licences and Your data over the card: their nodes moved from the UI's canvas onto the scene's, in the order they
    // stack (side.c builds Your data, then Licences).
    fude_side* _side = &_ui->side;
    rde_ui_node* const _cards[4] = { rde_ui_button_as_node(_side->data.backdrop), rde_ui_image_as_node(_side->data.card),
                                     rde_ui_button_as_node(_side->licences.backdrop), rde_ui_image_as_node(_side->licences.card) };
    rde_ui_node* _root = rde_ui_canvas_get_root(rde_scene_node_get_canvas(fude_settings_data.scene, fude_settings_data.canvas));
    for(u32 _i = 0; _i < 4u; _i++) {
        rde_ui_node_remove_child(rde_ui_node_get_parent(_cards[_i]), _cards[_i]);
        rde_ui_node_add_child(_root, _cards[_i]);
        fude_settings_data.cards[_i] = _cards[_i];
    }
    rde_scene_ui_set_field(fude_settings_data.scene, fude_settings_data.about_text, "text", fude_side_about_text());
    fude_settings_build_sections(_ui);
    // The marks are set again from nothing: a rebuild of the UI may follow a change made while it was not looking.
    fude_settings_mark* const _all[] = { fude_settings_data.themes, fude_settings_data.languages, fude_settings_data.names,
                                         fude_settings_data.widths, fude_settings_data.papers, fude_settings_data.ui_sizes };
    const u32 _counts[] = { FUDE_THEME_COUNT, FUDE_TEXT_LANGUAGES, FUDE_TEXT_LANGUAGES, 2u, 3u, 3u };
    for(u32 _k = 0; _k < sizeof(_counts) / sizeof(_counts[0]); _k++) {
        for(u32 _i = 0; _i < _counts[_k]; _i++) {
            _all[_k][_i].style = NULL;
        }
    }
}

void fude_settings_data_forget(struct fude_ui* _ui) {
    RDE_UNUSED(_ui);
    if(!fude_settings_data.attached) {
        return;
    }
    fude_settings_data.attached = false;
    // On the scene's canvas, they would outlive the UI's canvas they belong to.
    for(u32 _i = 0; _i < 4u; _i++) {
        rde_ui_node_destroy(fude_settings_data.cards[_i]);
        fude_settings_data.cards[_i] = NULL;
    }
    fude_settings_drop_sections(true);
}

void fude_settings_data_show(struct fude_ui* _ui, b8 _open) {
    if(_open && fude_settings_data.scene == NULL) {
        if(!fude_settings_load(_ui)) {
            _ui->side.settings_open = false;
            return;
        }
        fude_settings_data_attach(_ui);
        fude_settings_data_refresh(_ui);
    }
    if(fude_settings_data.scene != NULL && _open != fude_settings_data.shown) {
        fude_settings_data.shown = _open;
        rde_scene_node_set_active(fude_settings_data.scene, fude_settings_data.canvas, _open);
    }
    for(u32 _i = 0; _open && _i < FUDE_EXTENSION_SECTIONS; _i++) {
        if(fude_settings_data.boxes[_i] != NULL) {
            fude_app_ext(_ui->app)->sections[_i].refresh(_ui, false);   // What moves on by itself (ML Kit's download, say).
        }
    }
}

b8 fude_settings_data_shown(void) {
    return fude_settings_data.shown;
}

void fude_settings_data_refresh(struct fude_ui* _ui) {
    if(fude_settings_data.scene == NULL) {
        return;
    }
    // Each theme's button wears its own theme's look, ringed when it is the one on (fude_side_apply_theme's).
    for(u32 _i = 0; _i < FUDE_THEME_COUNT; _i++) {
        static const c8* const _LOOKS[FUDE_THEME_COUNT][2] = {
            { "theme_paper", "theme_paper_chosen" }, { "theme_washi", "theme_washi_chosen" }, { "theme_night", "theme_night_chosen" },
            { "theme_matcha", "theme_matcha_chosen" }, { "theme_sakura", "theme_sakura_chosen" } };
        fude_settings_mark_set(&fude_settings_data.themes[_i], _LOOKS[_i][(FUDE_THEME_)_i == fude_theme_index()]);
    }
    for(u32 _i = 0; _i < FUDE_TEXT_LANGUAGES; _i++) {
        const b8 _on = FUDE_TEXT_LANGUAGE_LIST[_i].language == fude_text_language();
        fude_settings_mark_set(&fude_settings_data.languages[_i], _on ? "language_chosen" : "language");
        fude_settings_mark_set(&fude_settings_data.names[_i], _on ? "language_name_chosen" : "language_name");
    }
    const b8 _pressure = _ui->app->ink->width_mode == FUDE_INK_WIDTH_MODE_PRESSURE;
    fude_settings_mark_set(&fude_settings_data.widths[0], _pressure ? "plain" : "selected");
    fude_settings_mark_set(&fude_settings_data.widths[1], _pressure ? "selected" : "plain");
    for(u32 _i = 0; _i < 3u; _i++) {
        fude_settings_mark_set(&fude_settings_data.papers[_i], _ui->app->canvas->paper_size == (FUDE_PAPER_SIZE_)_i ? "selected" : "plain");
        fude_settings_mark_set(&fude_settings_data.ui_sizes[_i], fude_app_ui_size(_ui->app) == (FUDE_UI_SIZE_)(FUDE_UI_SIZE_SMALL + _i) ? "selected" : "plain");
    }
    for(u32 _i = 0; _i < FUDE_EXTENSION_SECTIONS; _i++) {
        if(fude_settings_data.boxes[_i] != NULL) {
            fude_app_ext(_ui->app)->sections[_i].refresh(_ui, true);
        }
    }
}

void fude_settings_data_restyle(struct fude_ui* _ui) {
    if(fude_settings_data.scene == NULL) {
        return;
    }
    if(fude_settings_data.variant != (u32)fude_theme_index()) {
        fude_settings_data.variant = (u32)fude_theme_index();
        // The card is made again in the variant (its focus dropped), the empty box's widget with it: the sections in it
        // went, and are built again (and styled).
        fude_settings_drop_sections(false);
        rde_scene_theme_set_variant(FUDE_SETTINGS_DATA_THEME, FUDE_SETTINGS_DATA_VARIANTS[fude_settings_data.variant]);
        if(fude_settings_data.attached) {
            fude_settings_build_sections(_ui);
        }
    } else if(fude_settings_data.attached) {
        fude_settings_style_code(_ui);
    }
}

void fude_settings_data_relayout(struct fude_ui* _ui) {
    if(fude_settings_data.attached) {
        fude_settings_measure(_ui);
    }
}

void fude_settings_data_scroll(f32 _y) {
    if(fude_settings_data.scene != NULL) {
        rde_ui_scroll_area_set_scroll((rde_ui_scroll_area*)rde_scene_ui_get_widget(fude_settings_data.scene, fude_settings_data.body), (rde_vec_2F){ 0.0f, _y });
    }
}

void fude_settings_data_frame(f32 _dt) {
    if(fude_settings_data.scene != NULL) {
        rde_scene_update(fude_settings_data.scene, _dt);
    }
}

void fude_settings_data_end(void) {
    if(fude_settings_data.scene != NULL) {
        rde_scene_unload(fude_settings_data.scene);
    }
    if(fude_settings_data.theme != NULL) {
        rde_scene_theme_unload(fude_settings_data.theme);
    }
    rde_memset(&fude_settings_data, 0, sizeof(fude_settings_data));
}

void fude_settings_data_measure(struct fude_ui* _ui, u32 _times) {
    if(fude_settings_data.scene == NULL || _times == 0u) {
        return;
    }
    const FUDE_THEME_ _on = fude_theme_index();
    f64 _least = 1.0e9, _most = 0.0, _sum = 0.0;
    for(u32 _i = 0; _i < _times; _i++) {
        // Every theme in turn, the one on last, so the card ends as it began.
        fude_theme_set((FUDE_THEME_)((_on + 1u + _i) % FUDE_THEME_COUNT));
        const f64 _t0 = rde_engine_get_time_now();
        fude_settings_data_restyle(_ui);
        const f64 _t = rde_engine_get_time_now() - _t0;
        _least = _t < _least ? _t : _least;
        _most  = _t > _most ? _t : _most;
        _sum  += _t;
    }
    fude_theme_set(_on);
    fude_settings_data_restyle(_ui);
    fude_settings_data_refresh(_ui);
    rde_log_level(RDE_LOG_LEVEL_INFO, "settings: a theme's rebuild of Settings from data, %u times: shortest %.2f ms, mean %.2f ms, longest %.2f ms",
                  _times, _least * 1000.0, _sum / (f64)_times * 1000.0, _most * 1000.0);
}

#else

// Built without FUDE_SETTINGS_DATA: the code version only.
b8   fude_settings_data_on(void) { return false; }
void fude_settings_data_register(void) {}
void fude_settings_data_attach(struct fude_ui* _ui) { RDE_UNUSED(_ui); }
void fude_settings_data_forget(struct fude_ui* _ui) { RDE_UNUSED(_ui); }
void fude_settings_data_refresh(struct fude_ui* _ui) { RDE_UNUSED(_ui); }
void fude_settings_data_restyle(struct fude_ui* _ui) { RDE_UNUSED(_ui); }
void fude_settings_data_relayout(struct fude_ui* _ui) { RDE_UNUSED(_ui); }
void fude_settings_data_show(struct fude_ui* _ui, b8 _open) { RDE_UNUSED(_ui); RDE_UNUSED(_open); }
b8   fude_settings_data_shown(void) { return false; }
void fude_settings_data_scroll(f32 _y) { RDE_UNUSED(_y); }
void fude_settings_data_frame(f32 _dt) { RDE_UNUSED(_dt); }
void fude_settings_data_end(void) {}
void fude_settings_data_measure(struct fude_ui* _ui, u32 _times) { RDE_UNUSED(_ui); RDE_UNUSED(_times); }

#endif
