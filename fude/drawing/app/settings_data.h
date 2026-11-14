// Copyright (c) 2026 Borja Vazquez Cuesta. All rights reserved.

// (Its guard is not FUDE_SETTINGS_DATA: that is the build flag.)
#ifndef FUDE_SETTINGS_FROM_DATA
#define FUDE_SETTINGS_FROM_DATA

#include "rde.h"

// ===========================================================================
// Settings from data: an app's Settings card loaded from a scene made in RDEditor (its assets/ui/settings.rdescene,
// in fude's themes: assets/ui/fude.rdetheme, which tools/theme/build.py writes from theme.c), in place of the card
// side.c builds in code. Only an app built with FUDE_SETTINGS_DATA has it (its project file says so); every other app
// keeps the code version, and so does a look launched with --settings-code (the harness's pictures of both, side by
// side).
//
// The scene holds the layout and the looks: its canvas (over the UI's), a dimmed backdrop, the card at fude's modal
// card's sizes (a phone's in the scene's size classes), the title, the rows that scroll (the themes, the languages
// with their flags, the pen's width, the paper, the interface's size, an empty box for the app's sections, About), and
// Close, Licences and Your data. Each button is wired to a handler of the fude_settings behaviour, on an empty node of
// the scene, with an argument (on_theme(2), on_language(ES-ES), on_paper(small)...), which does what the code version's
// button does (side.h: fude_side_settings_press). The code still does what is not layout: it marks the chosen theme,
// language and sizes by their buttons' style, writes About's text, and puts the app's own sections (extension.h) in
// the empty box, built as in the code version; Licences and Your data, still the code's cards, go on the scene's canvas
// over the card.
//
// Where it sits: drawing/app, beside side.c, which calls it where the code version builds, shows, styles and marks its
// card. The study shell updates the scene once a frame (fude_settings_data_frame).
//
// Its main types and their lifecycle: one scene per process, kept in settings_data.c's statics. It is loaded the
// first time Settings opens, then shown and hidden with Settings; a change of language keeps it (its words are text ids:
// they follow the language) and only lets go of the code's widgets on it with the UI (fude_settings_data_forget), to
// put the new ones there (fude_settings_data_attach). A change of theme switches the theme's variant, which makes the
// card's widgets again from the scene, and the app's sections are built again in the new box. Unloaded with the UI
// (fude_settings_data_end).
//
// Threads: main thread only, like all of RDE's UI.
//
// Files: reads assets/ui/settings.rdescene and assets/ui/fude.rdetheme.
// ===========================================================================

struct fude_ui;

// Whether Settings comes from data: built with FUDE_SETTINGS_DATA, and not launched with --settings-code.
b8   fude_settings_data_on(void);
// Registers the fude_settings behaviour and its handlers, once, before anything is built (the UI's start). Its
// handlers are what RDEditor learns from the app (--scene-registry) to wire the scene's buttons. Does nothing without
// FUDE_SETTINGS_DATA.
void fude_settings_data_register(void);
// Puts the code's part on the scene when it is loaded (the UI was just built: its first build, or a language's): the
// app's sections, About's text, and Licences' and Your data's cards over the card.
void fude_settings_data_attach(struct fude_ui* _ui);
// Lets go of the code's widgets on the scene, as the UI goes (fude_side_forget).
void fude_settings_data_forget(struct fude_ui* _ui);
// Marks the chosen theme, language, pen width, paper and interface size (fude_side_refresh_settings).
void fude_settings_data_refresh(struct fude_ui* _ui);
// The theme changed: the scene's theme takes its variant, and the app's sections are built again on the card made
// again (fude_side_apply_theme, before the sections restyle).
void fude_settings_data_restyle(struct fude_ui* _ui);
// The screen's size changed: the app's sections and About are measured again (fude_side_layout).
void fude_settings_data_relayout(struct fude_ui* _ui);
// Shows or hides the card, loading the scene the first time it shows (fude_side_update).
void fude_settings_data_show(struct fude_ui* _ui, b8 _open);
// Whether the card shows (fude_side_hit).
b8   fude_settings_data_shown(void);
// Scrolls the card's rows to _y from their top (the look harness's --settings-end, --scroll).
void fude_settings_data_scroll(f32 _y);
// Once a frame, from the shell's update (never from inside the UI's callbacks): the scene's update, which delivers
// its buttons' presses to the handlers.
void fude_settings_data_frame(f32 _dt);
// Unloads the scene and its theme (the UI's end).
void fude_settings_data_end(void);
// The rebuild's cost (RDE's docs/ui_editor_design.md, 23): switches the theme's variant _times times, through every
// theme and back to the one on, and logs the shortest, mean and longest (the look harness's --settings-rebuilds=N).
void fude_settings_data_measure(struct fude_ui* _ui, u32 _times);

#endif
