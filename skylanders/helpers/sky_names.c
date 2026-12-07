// CHANGED: Dateinamen der Skylanders-App (lesbar, FAT-tauglich). New, not part of the original app.
#include "sky_names.h"

#include <stdio.h>
#include <string.h>

static void sky_names_clean(char* s) {
    for(char* c = s; *c; c++) {
        if(*c == '/' || *c == '\\' || *c == ':' || *c == '*' || *c == '?' || *c == '"' ||
           *c == '<' || *c == '>' || *c == '|') {
            *c = '_';
        }
    }
    size_t len = strlen(s);
    while(len > 0 && (s[len - 1] == ' ' || s[len - 1] == '.')) {
        s[--len] = '\0';
    }
}

static void sky_names_base_name(const SkyCatalogEntry* entry, char* out, size_t out_size) {
    uint16_t index = (uint16_t)(entry - sky_catalog_entries);
    const SkyCatalogGroup* group = sky_catalog_group_of_entry(index);
    const char* group_name = group ? sky_catalog_group_name(group) : "Unbekannt";
    const char* label = sky_catalog_entry_label(entry);

    if(label[0]) {
        snprintf(out, out_size, "%s - %s", group_name, label);
    } else {
        snprintf(out, out_size, "%s", group_name);
    }
    sky_names_clean(out);
}

// Gibt es im selben Spiel einen zweiten Eintrag mit demselben Namen?
static bool sky_names_is_ambiguous(const SkyCatalogEntry* entry, const char* base) {
    char other[SKY_NAMES_FILE_MAX];
    for(uint16_t i = 0; i < sky_catalog_entry_total; i++) {
        const SkyCatalogEntry* e = &sky_catalog_entries[i];
        if(e == entry || e->game != entry->game) continue;
        sky_names_base_name(e, other, sizeof(other));
        if(strcmp(other, base) == 0) return true;
    }
    return false;
}

void sky_names_entry_name(const SkyCatalogEntry* entry, char* out, size_t out_size) {
    if(!entry) {
        snprintf(out, out_size, "Unbekannt");
        return;
    }

    sky_names_base_name(entry, out, out_size);
    if(sky_names_is_ambiguous(entry, out)) {
        size_t len = strlen(out);
        snprintf(out + len, out_size - len, " [%04X-%04X]", entry->id, entry->variant);
    }
}

void sky_names_game_folder(uint8_t game, char* out, size_t out_size) {
    if(game < SkyGameCount) {
        snprintf(out, out_size, "%u %s", (unsigned)game + 1, sky_game_name((SkyGame)game));
    } else {
        snprintf(out, out_size, "Sonstige");
    }
    sky_names_clean(out);
}

bool sky_names_find_entry(uint8_t game, const char* name, uint16_t* out_id, uint16_t* out_variant) {
    // Eine Kennung am Ende " [IIII-VVVV]" trennt gleich benannte Figuren.
    char base[SKY_NAMES_FILE_MAX];
    snprintf(base, sizeof(base), "%s", name);
    bool has_key = false;
    unsigned int want_id = 0;
    unsigned int want_variant = 0;
    char* open = strrchr(base, '[');
    if(open && open > base && open[-1] == ' ' &&
       sscanf(open, "[%04X-%04X]", &want_id, &want_variant) == 2) {
        has_key = true;
        open[-1] = '\0';
    }

    char buf[SKY_NAMES_FILE_MAX];
    for(uint16_t i = 0; i < sky_catalog_entry_total; i++) {
        const SkyCatalogEntry* entry = &sky_catalog_entries[i];
        if(entry->game != game) continue;
        sky_names_base_name(entry, buf, sizeof(buf));
        if(strcmp(buf, base) != 0) continue;
        if(has_key && (entry->id != want_id || entry->variant != want_variant)) continue;
        *out_id = entry->id;
        *out_variant = entry->variant;
        return true;
    }
    return false;
}

void sky_names_unknown_name(uint16_t id, uint16_t variant, char* out, size_t out_size) {
    snprintf(out, out_size, SKY_NAMES_UNKNOWN_PREFIX "%04X-%04X", id, variant);
}

bool sky_names_parse_unknown(const char* name, uint16_t* out_id, uint16_t* out_variant) {
    unsigned int id = 0;
    unsigned int variant = 0;
    if(strncmp(name, SKY_NAMES_UNKNOWN_PREFIX, strlen(SKY_NAMES_UNKNOWN_PREFIX)) != 0)
        return false;
    if(sscanf(name + strlen(SKY_NAMES_UNKNOWN_PREFIX), "%04X-%04X", &id, &variant) != 2) {
        return false;
    }
    *out_id = (uint16_t)id;
    *out_variant = (uint16_t)variant;
    return true;
}
