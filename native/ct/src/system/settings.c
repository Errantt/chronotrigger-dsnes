/* settings.c: the settings of the program itself, their file, and full screen (settings.h). */
#include <string.h>

#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "system/settings.h"
#include "video/picture.h"

/* FILE_VERSION goes up when SavedSettings changes. The language was a yes or no to Japanese before there were three:
   its numbers mean what they did. */
enum { FILE_VERSION = 1 };
typedef struct SavedSettings {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u8 full_screen;
    u8 language;                        /* Language */
    Bindings bindings;
    u8 filter;                          /* Filter; 0 in the files from before there was one: they had no use for this byte */
    u8 crt_output;                      /* as that one */
} SavedSettings;
_Static_assert(sizeof(SavedSettings) == 48, "a record of another size is not read, and the player's choices are lost");

static const char settings_file[] = "settings.sav";
static bool wants_full_screen = true;   /* until the player chooses a window */
static Language wants_language = LANGUAGE_RESTORED;     /* until the player chooses another */
static Filter wants_filter;
static bool wants_crt_output;

/* A file that is not whole, or whose controls could not be played with, is left alone, and everything is as usual. */
static void settings_load(void)
{
    SavedSettings file;

    if (nshvc_save_read(settings_file, &file, sizeof file) != (int)sizeof file || file.version != FILE_VERSION
        || file.size != sizeof file || !controls_valid(&file.bindings)) {
        return;
    }
    wants_full_screen = file.full_screen != 0;
    wants_language = file.language < LANGUAGES ? (Language)file.language : LANGUAGE_RESTORED;
    wants_filter = file.filter < FILTERS ? (Filter)file.filter : FILTER_OFF;
    wants_crt_output = file.crt_output != 0;
    bindings = file.bindings;
}

void settings_save(void)
{
    SavedSettings file;

    memset(&file, 0, sizeof file);
    file.version = FILE_VERSION;
    file.size = sizeof file;
    file.full_screen = wants_full_screen;
    file.language = (u8)wants_language;
    file.filter = (u8)wants_filter;
    file.crt_output = wants_crt_output;
    file.bindings = bindings;
    nshvc_save_write(settings_file, &file, sizeof file);
}

#ifdef CT_FILTER
bool settings_has_filter(void)
{
    return true;
}

static bool has_beam_scan(void)
{
    return nshvc_cathode_beam_offered() != 0;
}

static void show_filter(void)
{
    nshvc_picture_shader_set(wants_filter == FILTER_OFF ? NSHVC_SHADER_NONE : NSHVC_SHADER_CATHODE);
    nshvc_cathode_beam_scan(wants_filter == FILTER_BEAM_SCAN);
}
#else
bool settings_has_filter(void)
{
    return false;
}

static bool has_beam_scan(void)
{
    return false;
}

static void show_filter(void) {}
#endif

void settings_start(void)
{
    controls_defaults();
    settings_load();
    show_filter();
    if (settings_has_window() && settings_full_screen() != wants_full_screen) {
        nshvc_full_screen(wants_full_screen);
    }
}

void settings_update(void)
{
    if (settings_has_window() && settings_full_screen() != wants_full_screen) {
        wants_full_screen = !wants_full_screen;
        settings_save();
    }
}

bool settings_has_window(void)
{
    return nshvc_display_info().full_screen_switch != 0;
}

bool settings_full_screen(void)
{
    return nshvc_display_info().full_screen != 0;
}

void settings_switch_full_screen(void)
{
    if (settings_has_window()) {
        wants_full_screen = !settings_full_screen();
        nshvc_full_screen(wants_full_screen);
        settings_save();
    }
}

/* From the picture's own rows up to the tallest mode in which a television's tube draws a whole picture at once. */
bool settings_has_crt_output(void)
{
    enum { MOST_LINES = 300 };
    int lines = nshvc_display_info().height;

    return settings_has_window() && lines >= SCREEN_LINES && lines <= MOST_LINES;
}

bool settings_crt_output(void)
{
    return wants_crt_output && settings_has_crt_output();
}

void settings_switch_crt_output(void)
{
    wants_crt_output = !wants_crt_output;
    settings_save();
}

Filter settings_filter(void)
{
    return wants_filter == FILTER_BEAM_SCAN && !has_beam_scan() ? FILTER_CATHODE : wants_filter;
}

bool settings_switch_filter(void)
{
    static bool refused;                /* Cathode stands since Beam Scan was asked for: Off comes after it */
    Filter now = settings_filter();
    bool wants_beam = now == FILTER_CATHODE && !refused;

    refused = wants_beam && !has_beam_scan();
    if (now == FILTER_OFF || refused) {
        wants_filter = FILTER_CATHODE;
    } else {
        wants_filter = wants_beam ? FILTER_BEAM_SCAN : FILTER_OFF;
    }
    show_filter();
    settings_save();
    return !refused;
}

Language settings_language(void)
{
    return wants_language;
}

void settings_choose_language(Language of)
{
    wants_language = of;
    settings_save();
}
