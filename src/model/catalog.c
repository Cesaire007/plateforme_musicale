#define _GNU_SOURCE
#include <stdio.h>    
#include <ctype.h>    
#include <stdlib.h>   
#include <string.h>
#include <strings.h>
#include "model/catalog.h"

#define INITIAL_CAPACITY 50

Catalog* catalog_new(int initial_capacity) {
    Catalog* catalog = (Catalog*)malloc(sizeof(Catalog));
    if (!catalog) return NULL;
    
    if (initial_capacity <= 0) initial_capacity = INITIAL_CAPACITY;
    
    catalog->musics = (Music**)calloc(initial_capacity, sizeof(Music*));
    if (!catalog->musics) {
        free(catalog);
        return NULL;
    }
    
    catalog->count = 0;
    catalog->capacity = initial_capacity;
    return catalog;
}

void catalog_free(Catalog* catalog) {
    if (!catalog) return;
    
    for (int i = 0; i < catalog->count; i++) {
        music_free(catalog->musics[i]);
    }
    free(catalog->musics);
    free(catalog);
}

bool catalog_add_music(Catalog* catalog, Music* music) {
    if (!catalog || !music) return false;
    
    if (catalog->count >= catalog->capacity) {
        int new_capacity = catalog->capacity * 2;
        Music** new_musics = (Music**)realloc(catalog->musics, new_capacity * sizeof(Music*));
        if (!new_musics) return false;
        catalog->musics = new_musics;
        catalog->capacity = new_capacity;
    }
    
    catalog->musics[catalog->count++] = music_copy(music);
    return true;
}

bool catalog_remove_music(Catalog* catalog, int music_id) {
    if (!catalog) return false;
    
    for (int i = 0; i < catalog->count; i++) {
        if (catalog->musics[i]->id == music_id) {
            music_free(catalog->musics[i]);
            for (int j = i; j < catalog->count - 1; j++) {
                catalog->musics[j] = catalog->musics[j + 1];
            }
            catalog->count--;
            return true;
        }
    }
    return false;
}

Music* catalog_get_music_by_id(Catalog* catalog, int music_id) {
    if (!catalog) return NULL;
    
    for (int i = 0; i < catalog->count; i++) {
        if (catalog->musics[i]->id == music_id) {
            return catalog->musics[i];
        }
    }
    return NULL;
}

Music* catalog_get_music_by_filepath(Catalog* catalog, const char* filepath) {
    if (!catalog || !filepath) return NULL;
    
    for (int i = 0; i < catalog->count; i++) {
        if (catalog->musics[i]->filepath && 
            strcmp(catalog->musics[i]->filepath, filepath) == 0) {
            return catalog->musics[i];
        }
    }
    return NULL;
}

Catalog* catalog_search(Catalog* catalog, const char* search_term) {
    if (!catalog || !search_term || strlen(search_term) == 0) {
        return catalog_new(0);
    }
    
    Catalog* results = catalog_new(catalog->count / 2 + 1);
    char search_lower[256];
    snprintf(search_lower, sizeof(search_lower), "%s", search_term);
    for (char* p = search_lower; *p; p++) *p = tolower(*p);
    
    for (int i = 0; i < catalog->count; i++) {
        Music* m = catalog->musics[i];
        char title_lower[256] = "", artist_lower[256] = "", album_lower[256] = "";
        
        if (m->title) {
            snprintf(title_lower, sizeof(title_lower), "%s", m->title);
            for (char* p = title_lower; *p; p++) *p = tolower(*p);
        }
        if (m->artist) {
            snprintf(artist_lower, sizeof(artist_lower), "%s", m->artist);
            for (char* p = artist_lower; *p; p++) *p = tolower(*p);
        }
        if (m->album) {
            snprintf(album_lower, sizeof(album_lower), "%s", m->album);
            for (char* p = album_lower; *p; p++) *p = tolower(*p);
        }
        
        if (strstr(title_lower, search_lower) || 
            strstr(artist_lower, search_lower) ||
            strstr(album_lower, search_lower)) {
            catalog_add_music(results, m);
        }
    }
    
    return results;
}

void catalog_clear(Catalog* catalog) {
    if (!catalog) return;
    
    for (int i = 0; i < catalog->count; i++) {
        music_free(catalog->musics[i]);
    }
    catalog->count = 0;
}

char** catalog_get_artists(Catalog* catalog, int* count) {
    if (!catalog || !count) return NULL;
    
    char** artists = (char**)malloc(catalog->count * sizeof(char*));
    *count = 0;
    
    for (int i = 0; i < catalog->count; i++) {
        if (!catalog->musics[i]->artist) continue;
        
        bool found = false;
        for (int j = 0; j < *count; j++) {
            if (strcmp(artists[j], catalog->musics[i]->artist) == 0) {
                found = true;
                break;
            }
        }
        
        if (!found) {
            artists[(*count)++] = strdup(catalog->musics[i]->artist);
        }
    }
    
    return artists;
}

void catalog_free_string_list(char** list, int count) {
    if (!list) return;
    for (int i = 0; i < count; i++) {
        free(list[i]);
    }
    free(list);
}

Catalog* catalog_filter_by_artist(Catalog* catalog, const char* artist) {
    if (!catalog || !artist) return catalog_new(0);
    
    Catalog* results = catalog_new(catalog->count / 4 + 1);
    for (int i = 0; i < catalog->count; i++) {
        if (catalog->musics[i]->artist &&
            strcmp(catalog->musics[i]->artist, artist) == 0) {
            catalog_add_music(results, catalog->musics[i]);
        }
    }
    return results;
}

char** catalog_get_albums(Catalog* catalog, int* count) {
    
    if (!catalog || !count) return NULL;
    char** albums = (char**)malloc(catalog->count * sizeof(char*));
    *count = 0;
    for (int i = 0; i < catalog->count; i++) {
        if (!catalog->musics[i]->album) continue;
        bool found = false;
        for (int j = 0; j < *count; j++) {
            if (strcmp(albums[j], catalog->musics[i]->album) == 0) {
                found = true;
                break;
            }
        }
        if (!found) albums[(*count)++] = strdup(catalog->musics[i]->album);
    }
    return albums;
}

Catalog* catalog_filter_by_album(Catalog* catalog, const char* album) {
    if (!catalog || !album) return catalog_new(0);
    Catalog* results = catalog_new(catalog->count / 4 + 1);
    for (int i = 0; i < catalog->count; i++) {
        if (catalog->musics[i]->album && strcmp(catalog->musics[i]->album, album) == 0) {
            catalog_add_music(results, catalog->musics[i]);
        }
    }
    return results;
}

void catalog_sort(Catalog* catalog, const char* sort_by, bool ascending) {
    (void)sort_by; (void)ascending;
}

char** catalog_get_genres(Catalog* catalog, int* count) {
    if (!catalog || !count) return NULL;
    *count = 0;
    return NULL;  // Simplified
}

Catalog* catalog_filter_by_genre(Catalog* catalog, const char* genre) {
    (void)catalog; (void)genre;
    return catalog_new(0);  // Simplified
}

void catalog_get_stats(Catalog* catalog, int* total_duration, int64_t* total_size, int* artist_count, int* album_count) {
    if (!catalog) return;
    if (total_duration) {
        *total_duration = 0;
        for (int i = 0; i < catalog->count; i++) {
            *total_duration += catalog->musics[i]->duration;
        }
    }
    
    if (total_size) {
        *total_size = 0;
        for (int i = 0; i < catalog->count; i++) {
            *total_size += catalog->musics[i]->filesize;
        }
    }
    
    if (artist_count) {
        char** artists = catalog_get_artists(catalog, artist_count);
        catalog_free_string_list(artists, *artist_count);
    }
    
    if (album_count) {
        char** albums = catalog_get_albums(catalog, album_count);
        catalog_free_string_list(albums, *album_count);
    }
}
