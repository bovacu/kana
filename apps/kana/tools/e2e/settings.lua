-- Kana's Settings, built in RDEditor: the script that makes apps/kana/assets/ui/settings.rdescene (RDE's
-- docs/ui_editor_plan.md, step 38), the card fude/drawing/app/side.c builds in code, as data (settings_data.h). RDE's
-- end-to-end runner opens a copy of this app in the editor with this script as its extension, and compares the scene it
-- saves with the app's:
--
--   sh tools/editor/tests/e2e/run.sh settings --project=<kana>/apps/kana [--write]     (from RDE's folder)
--
-- It does what a person does in the editor (RDE's tools/editor/tests/e2e/lib/e2e.lua says how each action is done):
-- waits for the editor to learn the app's behaviours (fude_settings and its handlers, from --scene-registry), then
-- builds the scene in the UI view, each UI node added as its toolbox adds one (an image as its file dropped there),
-- named, its fields set as the inspector sets them, its click wired to fude_settings with its argument as the events
-- section wires it:
--   - the canvas over the app's own (constant pixels, no safe area: fude keeps clear of the edges itself), in fude's
--     themes (assets/ui/fude.rdetheme, made by tools/theme/build.py);
--   - the dimmed backdrop, whose click closes Settings;
--   - the card, at side.c's sizes (580 by 888, or the screen less 16 on each side where it is smaller), what is on it
--     laid out for a phone in a size class (compact_portrait), as side.c lays out a narrow card;
--   - its title; its rows, which scroll: the themes, the languages (each a flag and its name), the pen's width, the
--     paper, the interface's size, an empty box the code puts the app's sections in, About and its text (the code's);
--   - Your data, Licences and Close.
-- Every place is side.c's layout to the unit: its rows are a vertical box with the card's margins as padding, each row
-- as tall as side.c's steps between them, and in a row what it holds is placed from the row's top (a phone's as side.c
-- lays out a narrow card: a setting's name over its choices, the languages in rows of three). Words are text ids of the
-- app's assets/text/strings.rdel; the languages' names are their own, in their own scripts.

local e2e = rde.require("lib.e2e")
local num, v2 = e2e.num, e2e.v2

local SCENE = "assets/ui/settings.rdescene"
local THEMES = { { "paper", "THEME_PAPER" }, { "washi", "THEME_WASHI" }, { "night", "THEME_NIGHT" }, { "matcha", "THEME_MATCHA" }, { "sakura", "THEME_SAKURA" } }
-- fude/drawing/base/text.c's FUDE_TEXT_LANGUAGE_LIST: the button's name, the language's code (on_language's
-- argument), its name in its own script and its flag.
local LANGUAGES = {
    { "en", "EN-US", "English", "assets/flags/en.png" },
    { "es", "ES-ES", "Español", "assets/flags/es.png" },
    { "pt", "PT-BR", "Português (Brasil)", "assets/flags/br.png" },
    { "ja", "JA-JP", "日本語", "assets/flags/jp.png" },
    { "fr", "FR-FR", "Français", "assets/flags/fr.png" },
}
local SIZES = { { "small", "SIZE_SMALL" }, { "medium", "SIZE_MEDIUM" }, { "large", "SIZE_LARGE" } }
local GAP = 6          -- side_parts.h's FUDE_SIDE_GAP: between buttons
local PHONE = "compact_portrait"

local ROWS = "settings/frame/card/body/rows"

-- --- places ---------------------------------------------------------------------

-- A rect from its anchors and offsets.
local function rect(amin_x, amin_y, amax_x, amax_y, omin_x, omin_y, omax_x, omax_y)
    return { { "anchor_min", v2(amin_x, amin_y) }, { "anchor_max", v2(amax_x, amax_y) }, { "offset_min", v2(omin_x, omin_y) }, { "offset_max", v2(omax_x, omax_y) } }
end

-- The i-th (from 0) of n cells across its row, GAP between them, from top to bottom units under the row's top: as
-- side.c lays out a row of equal buttons, (width - GAP x (n - 1)) / n each.
local function cell(i, n, top, bottom)
    return rect(i / n, 1, (i + 1) / n, 1, GAP * i / n, -bottom, GAP * (i - n + 1) / n, -top)
end

-- Across the row's width, from top to bottom under its top.
local function across(top, bottom)
    return rect(0, 1, 1, 1, 0, -bottom, 0, -top)
end

-- At the row's right: from left to right units from its right edge (negative), top to bottom under its top.
local function right(left, rightmost, top, bottom)
    return rect(1, 1, 1, 1, left, -bottom, rightmost, -top)
end

-- The fields that set a node's rect, then the same fields again as a size class's overrides (a phone's).
local function with(fields, condition, place)
    for _, f in ipairs(place or {}) do
        fields[#fields + 1] = { "when." .. condition .. "." .. f[1], f[2] }
    end
    return fields
end

local function join(...)
    local out = {}
    for _, list in ipairs({ ... }) do
        for _, f in ipairs(list) do
            out[#out + 1] = f
        end
    end
    return out
end

-- --- the nodes ------------------------------------------------------------------

-- A label with its text id (its class's sample word taken away), its size (a theme's token), and how it sits: side.c's
-- labels are left and middle, shrinking to fit a longer language down to 0.6 (fude_side_label).
local function label(s, parent, name, id, size, fields)
    return s:ui(parent, name, "label", "text_id = " .. id .. "\n", join({ { "text", "" }, { "size", size }, { "v_align", "middle" },
                                                                        { "auto_fit", "true" }, { "auto_fit_min_scale", "0.6" } }, fields))
end

-- A button with its text id (its class's sample word taken away), wired to fude_settings's handler (with its argument).
local function button(s, parent, name, id, handler, fields)
    local path = s:ui(parent, name, "button", "text_id = " .. id .. "\n", join({ { "text", "" } }, fields))
    s:wire(path, "click", "logic", handler)
    return path
end

-- A row of the rows' box: a plain rect, side.c's step tall (a phone's when it differs), taking no pointer (a drag on it
-- scrolls the rows).
local function row(s, name, height, phone_height)
    local fields = { { "preferred_size", v2(0, height) }, { "raycast_target", "false" } }
    if phone_height then
        fields[#fields + 1] = { "when." .. PHONE .. ".preferred_size", v2(0, phone_height) }
    end
    return s:ui(ROWS, name, "generic", nil, fields)
end

-- The canvas, the backdrop and the card with its title and its three buttons.
local function card(s)
    s:add("", "logic", "empty")
    s:set("logic", "behaviour", "fude_settings")
    s:add("", "settings", "canvas", { { "scale_mode", "constant_pixel" }, { "safe_area", "false" }, { "sort_order", "10" },
                                      { "theme", "assets/ui/fude.rdetheme" } })
    -- The backdrop: kit.c's dimming over the whole screen (its look the theme's); a tap on it closes Settings, as the
    -- code's does.
    s:ui("settings", "backdrop", "image", nil, join(rect(0, 0, 1, 1, 0, 0, 0, 0), { { "style", "backdrop" } }))
    s:wire("settings/backdrop", "click", "logic", "on_close")
    -- The card: side.c's, 580 by 888 in the middle of the screen, or as wide and as high as the screen less 16 on each
    -- side where it is smaller (side.c's min): the card in a box over the whole screen, 16 in, which centres it at its
    -- size and gives it no more than the box has. The box takes no press (a tap beside the card is the backdrop's); the
    -- card takes those that miss its buttons (kit.c's card blocks them), so they never reach the backdrop.
    s:ui("settings", "frame", "vbox", nil, join(rect(0, 0, 1, 1, 0, 0, 0, 0),
        { { "padding", "{ 16, 16, 16, 16 }" }, { "justify", "center" }, { "raycast_target", "false" } }))
    s:ui("settings/frame", "card", "image", nil, { { "preferred_size", v2(580, 888) }, { "style", "card" } })
    label(s, "settings/frame/card", "title", "SETTINGS", "$title_px", rect(0, 1, 1, 1, 20, -58, -20, -14))
    -- Between the title and the buttons, the rows scroll (a phone's card is too short for them), with side.c's thin bar;
    -- what scrolls is as big as the code measures it (the card's width; the rows' heights, with the app's sections and
    -- About's lines: settings_data.c), as side.c sets its own.
    s:ui("settings/frame/card", "body", "scroll_area", nil, join(rect(0, 0, 1, 1, 0, 76, 0, -60),
        { { "bar_thickness", "4" }, { "auto_content_size", "false" }, { "content_size", v2(580, 760) } }))
    -- The rows, one under the other from the top, the card's margins their padding.
    s:ui("settings/frame/card/body", "rows", "vbox", nil, join(rect(0, 0, 1, 1, 0, 0, 0, 0),
        { { "padding", "{ 20, 20, 0, 0 }" }, { "align", "stretch" }, { "raycast_target", "false" } }))
    -- Your data, Licences and Close: at the card's bottom right, 120 wide each; across a phone's card.
    local feet = { { "data", "DATA", "on_data" }, { "licences", "LICENCES", "on_licences" }, { "close", "CLOSE", "on_close" } }
    for i, f in ipairs(feet) do
        local k = i - 1
        local fields = with(rect(1, 0, 1, 0, -392 + 126 * k, 20, -272 + 126 * k, 64), PHONE,
            -- (side.c's: (width - 40 - 2 x GAP) / 3 each, from the margin)
            rect(k / 3, 0, (k + 1) / 3, 0, 20 - 34 * k / 3, 20, 8 / 3 - 34 * k / 3, 64))
        if f[1] == "close" then
            fields[#fields + 1] = { "style", "primary" }
        end
        button(s, "settings/frame/card", f[1], f[2], f[3], fields)
    end
end

-- The themes: the header, then a button for each across the card, in its own theme's look (the code marks the one on).
local function themes(s)
    local r = row(s, "themes", 86)
    label(s, r, "label", "SETTINGS_THEME", "$header_px", join(across(9, 39), { { "style", "soft" } }))
    for i, t in ipairs(THEMES) do
        button(s, r, t[1], t[2], "on_theme(" .. (i - 1) .. ")", join(cell(i - 1, 5, 46, 86), { { "style", "theme_" .. t[1] } }))
    end
end

-- The languages: the header, then each language's flag and its name, five across; on a phone in rows of three, the
-- short last row in the middle.
local function languages(s)
    local r = row(s, "languages", 109, 177)
    label(s, r, "label", "SETTINGS_LANGUAGE", "$header_px", join(across(15, 45), { { "style", "soft" } }))
    for i, l in ipairs(LANGUAGES) do
        local k = i - 1
        local phone
        if k < 3 then
            phone = cell(k, 3, 47, 109)
        else
            -- the second row's two, centred: half a cell in (the cell is (width - 2 x GAP) / 3 + GAP)
            local j = k - 3
            phone = rect((j + 0.5) / 3, 1, (j + 1.5) / 3, 1, 2 * j + 1, -177, 2 * j - 3, -115)
        end
        -- (the button has no words of its own: its name is a label under the flag, placed as side.c places it)
        local b = s:ui(r, l[1], "button", nil, with(join(cell(k, 5, 47, 109), { { "text", "" }, { "style", "language" } }), PHONE, phone))
        s:wire(b, "click", "logic", "on_language(" .. l[2] .. ")")
        -- its flag, 30 by 20 at the top (side.c's fude_side_flag), taking no press
        s:ui_image(b, "flag", l[4], join(rect(0.5, 1, 0.5, 1, -15, -28, 15, -8), { { "raycast_target", "false" } }))
        -- its name in its own script, under the flag, in the button's colour (the code marks the chosen one's)
        s:ui(b, "name", "label", "text = " .. l[3] .. "\n", join(rect(0, 0, 1, 0, 3, 6, -3, 24),
            { { "size", "$language_px" }, { "h_align", "center" }, { "v_align", "middle" }, { "auto_fit", "true" },
              { "auto_fit_min_scale", "0.3" }, { "style", "language_name" } }))
    end
end

-- A setting: its name, then its choices. A tablet's card has the name at the left and the choices at the right, 100
-- (or 120) wide; a phone's the name over its choices, across. _top: where the row's line is, under its top, on a tablet
-- (the name 44 tall, the buttons 40); _phone_top the name's on a phone (30 tall, the buttons 3 under it).
local function setting(s, name, id, choices, height, phone_height, top, phone_top, wide)
    local r = row(s, name, height, phone_height)
    local n = #choices
    local label_place = wide and rect(0, 1, 0.5, 1, 0, -(top + 22), 0, -(top - 22)) or rect(0, 1, 1, 1, 0, -(top + 22), -318, -(top - 22))
    label(s, r, "label", id, "$row_px", with(label_place, PHONE, across(phone_top - 15, phone_top + 15)))
    for i, c in ipairs(choices) do
        local k = i - 1
        local from_right = (n - 1 - k) * ((wide and 120 or 100) + GAP)
        local w = wide and 120 or 100
        button(s, r, c[1], c[2], c[3], with(right(-w - from_right, -from_right, top - 20, top + 20), PHONE,
            cell(k, n, phone_top + 18, phone_top + 58)))
    end
end

-- The rest: the app's sections' box (empty: the code's), About's header, and About's text (the code's).
local function rest(s)
    s:ui(ROWS, "app_sections", "vbox", nil, { { "preferred_size", v2(0, 0) }, { "align", "stretch" }, { "raycast_target", "false" } })
    local r = row(s, "about", 49)
    label(s, r, "label", "SETTINGS_ABOUT", "$header_px", join(across(12, 46), { { "style", "soft" } }))
    s:ui(ROWS, "about_text", "label", "text = About\n", { { "preferred_size", v2(0, 20) }, { "size", "$small_px" }, { "style", "soft" },
                                                      { "wrap", "true" }, { "auto_fit", "true" }, { "h_align", "left" }, { "v_align", "top" } })
end

local function settings(s)
    card(s)
    coroutine.yield()
    themes(s)
    languages(s)
    coroutine.yield()
    setting(s, "width", "SETTINGS_PEN_WIDTH", { { "even", "SETTINGS_EVEN", "on_width(even)" }, { "pressure", "SETTINGS_PRESSURE", "on_width(pressure)" } },
            62, 96, 35, 35, true)
    local function sizes(handler)
        local out = {}
        for _, z in ipairs(SIZES) do
            out[#out + 1] = { z[1], z[2], handler .. "(" .. z[1] .. ")" }
        end
        return out
    end
    setting(s, "paper", "SETTINGS_PAPER", sizes("on_paper"), 54, 88, 27, 27, false)
    setting(s, "ui_size", "SETTINGS_UI_SIZE", sizes("on_ui_size"), 54, 92, 27, 27, false)
    coroutine.yield()
    rest(s)
end

-- --- the run ---------------------------------------------------------------------

-- The handlers fude_settings has, as the app tells the editor (settings_data.c).
local HANDLERS = { "on_theme", "on_language", "on_width", "on_paper", "on_ui_size", "on_close", "on_licences", "on_data" }

-- Waits for the project's opening (its check, its debug build, the app's behaviours) and checks that the editor knows
-- fude_settings and its handlers, which the wiring names.
local function behaviours(editor)
    while true do
        local state = rde_editor.project_state(editor)
        if state == rde_editor.PROJECT.READY then
            break
        elseif state == rde_editor.PROJECT.FAILED then
            error("the project did not open (check, build or --scene-registry: the console says which)")
        end
        coroutine.yield()
    end
    local have = {}
    for h = 0, rde_editor.behaviour_handler_count(editor, "fude_settings") - 1 do
        have[ffi.string(rde_editor.behaviour_handler(editor, "fude_settings", h))] = true
    end
    for _, h in ipairs(HANDLERS) do
        if not have[h] then
            error("the app's fude_settings has no " .. h .. " (built without FUDE_SETTINGS_DATA?)")
        end
    end
end

e2e.module {
    id    = "settings",
    title = "Kana's Settings build",
    run   = function(editor)
        e2e.say("Waiting for the app's behaviours")
        behaviours(editor)
        e2e.say("Building Settings")
        local s = e2e.new_scene(editor, SCENE)
        settings(s)
        s:save()
        return ("ok settings.rdescene %d nodes %d steps"):format(s.nodes, s.steps)
    end,
}
