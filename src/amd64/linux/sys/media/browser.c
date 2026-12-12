#include <stdint.h>
#include <string.h>

#include <dangling/core/macros.h>
#include <dangling/str/str.h>

#include "browser.h"

#define SYS_MEDIA_BUS_PREFIX "org.mpris.MediaPlayer2."
#define SYS_MEDIA_PLASMA_BRIDGE "plasma-browser-integration"

typedef enum sys_media_name_field
{
    SYS_MEDIA_NAME_INSTANCE,
    SYS_MEDIA_NAME_DESKTOP,
    SYS_MEDIA_NAME_IDENTITY
} sys_media_name_field_t;

typedef enum sys_media_browser_kind
{
    SYS_MEDIA_BROWSER_UNKNOWN,
    SYS_MEDIA_BROWSER_CHROMIUM,
    SYS_MEDIA_BROWSER_BRANDED
} sys_media_browser_kind_t;

static uint8_t sys_media_alias_is(const char *name, const char *alias, sys_media_name_field_t field)
{
    while (*alias && *alias == ldg_char_lower_get(*name))
    {
        alias++;
        name++;
    }

    if (*alias) { return LDG_TRUTH_FALSE; }

    if (!*name) { return LDG_TRUTH_TRUE; }

    if (field == SYS_MEDIA_NAME_INSTANCE) { return *name == '.' && name[1] != LDG_STR_TERM; }

    if (field == SYS_MEDIA_NAME_DESKTOP) { return strcmp(name, ".desktop") == 0; }

    return LDG_TRUTH_FALSE;
}

static uint8_t sys_media_plasma_bridge_is(const char *instance)
{
    const char *suffix = 0x0;

    if (!instance || strncmp(instance, SYS_MEDIA_PLASMA_BRIDGE, sizeof(SYS_MEDIA_PLASMA_BRIDGE) - LDG_STR_TERM_SIZE) != 0) { return LDG_TRUTH_FALSE; }

    suffix = instance + sizeof(SYS_MEDIA_PLASMA_BRIDGE) - LDG_STR_TERM_SIZE;
    if (!*suffix) { return LDG_TRUTH_TRUE; }

    if (*suffix != '-' || !suffix[1]) { return LDG_TRUTH_FALSE; }

    suffix++;
    while (ldg_char_digit_is((uint8_t)*suffix) == LDG_TRUTH_TRUE) { suffix++; }
    return *suffix == LDG_STR_TERM;
}

static sys_media_browser_kind_t sys_media_browser_kind_get(const char *name, sys_media_name_field_t field)
{
    static const char *const chromium[] = {
        "chromium", "chromium-browser", "chromium_chromium", "chromium web browser", "org.chromium.chromium"
    };
    static const char *const browsers[] = {
        "brave", "brave browser", "brave-browser", "brave-browser-beta", "brave-browser-nightly", "brave_brave", "com.brave.browser", "chrome", "google chrome", "google chrome beta", "google chrome dev", "google-chrome", "google-chrome-stable", "google-chrome-beta", "google-chrome-unstable", "com.google.chrome", "com.google.chrome.beta", "com.google.chrome.dev", "firefox", "mozilla firefox", "firefox-esr", "firefox esr", "mozilla firefox esr", "firefox-devedition", "firefox-developer-edition", "firefox developer edition", "firefox-nightly", "firefox nightly", "firefox_firefox", "org.mozilla.firefox", "org.mozilla.firefoxdeveloperedition", "org.mozilla.firefoxnightly", "microsoft edge", "microsoft edge beta", "microsoft edge dev", "microsoft-edge", "microsoft-edge-stable", "microsoft-edge-beta", "microsoft-edge-dev", "msedge", "com.microsoft.edge", "com.microsoft.edge.beta", "com.microsoft.edge.dev", "vivaldi", "vivaldi-stable", "vivaldi-snapshot", "com.vivaldi.vivaldi", "opera", "opera-beta", "opera-developer", "com.opera.opera", "librewolf", "io.gitlab.librewolf-community", "waterfox", "net.waterfox.waterfox", "floorp", "one.ablaze.floorp", "tor browser", "tor-browser", "torbrowser", "torbrowser-launcher", "org.torproject.torbrowser-launcher", "zen browser", "zen-browser", "app.zen_browser.zen", "epiphany", "gnome web", "org.gnome.epiphany", "falkon", "org.kde.falkon", "qutebrowser", "org.qutebrowser.qutebrowser", "plasma-browser-integration", "plasma-browser-integration-host", "plasma browser integration", "org.kde.plasma.browser_integration"
    };
    uint64_t idx = 0;

    if (!name || !*name) { return SYS_MEDIA_BROWSER_UNKNOWN; }

    for (idx = 0; idx < sizeof(chromium) / sizeof(chromium[0]); idx++) { if (sys_media_alias_is(name, chromium[idx], field) == LDG_TRUTH_TRUE) { return SYS_MEDIA_BROWSER_CHROMIUM; } }
    for (idx = 0; idx < sizeof(browsers) / sizeof(browsers[0]); idx++) { if (sys_media_alias_is(name, browsers[idx], field) == LDG_TRUTH_TRUE) { return SYS_MEDIA_BROWSER_BRANDED; } }
    return SYS_MEDIA_BROWSER_UNKNOWN;
}

uint8_t ldg_sys_media_browser_is(const char *instance, const char *desktop_entry, const char *identity)
{
    sys_media_browser_kind_t kind = SYS_MEDIA_BROWSER_UNKNOWN;

    if (instance && strncmp(instance, SYS_MEDIA_BUS_PREFIX, sizeof(SYS_MEDIA_BUS_PREFIX) - LDG_STR_TERM_SIZE) == 0) { instance += sizeof(SYS_MEDIA_BUS_PREFIX) - LDG_STR_TERM_SIZE; }

    if (sys_media_plasma_bridge_is(instance) == LDG_TRUTH_TRUE) { return LDG_TRUTH_TRUE; }

    if (desktop_entry && *desktop_entry)
    {
        kind = sys_media_browser_kind_get(desktop_entry, SYS_MEDIA_NAME_DESKTOP);
        if (kind == SYS_MEDIA_BROWSER_BRANDED) { return LDG_TRUTH_TRUE; }

        if (kind == SYS_MEDIA_BROWSER_UNKNOWN || !identity || !*identity) { return kind == SYS_MEDIA_BROWSER_CHROMIUM; }
    }

    if (identity && *identity) { return sys_media_browser_kind_get(identity, SYS_MEDIA_NAME_IDENTITY) != SYS_MEDIA_BROWSER_UNKNOWN; }

    return sys_media_browser_kind_get(instance, SYS_MEDIA_NAME_INSTANCE) != SYS_MEDIA_BROWSER_UNKNOWN;
}
