#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "model/playlist.h"

#define INITIAL_CAPACITY 50

Playlist* playlist_new(const char* name) {
    Playlist* playlist = (Playlist*)calloc(1, sizeof(Playlist));
    if (!playlist) return NULL;
    
    playlist->name = name ? strdup(name) : strdup("Nouvelle Playlist");
    playlist->music_ids = (int*)calloc(INITIAL_CAPACITY, sizeof(int));
    playlist->capacity = INITIAL_CAPACITY;
    playlist->count = 0;
    playlist->created_at = time(NULL);
    playlist->modified_at = playlist->created_at;
    
    return playlist;
}

void playlist_free(Playlist* playlist) {
    if (!playlist) return;
    free(playlist->name);
    free(playlist->description);
    free(playlist->music_ids);
    free(playlist);
}

bool playlist_add_music(Playlist* playlist, int music_id) {
    if (!playlist) return false;
    
    if (playlist_contains_music(playlist, music_id)) return false;
    
    if (playlist->count >= playlist->capacity) {
        int new_cap = playlist->capacity * 2;
        int* new_ids = (int*)realloc(playlist->music_ids, new_cap * sizeof(int));
        if (!new_ids) return false;
        playlist->music_ids = new_ids;
        playlist->capacity = new_cap;
    }
    
    playlist->music_ids[playlist->count++] = music_id;
    playlist->modified_at = time(NULL);
    return true;
}

bool playlist_remove_music(Playlist* playlist, int music_id) {
    if (!playlist) return false;
    
    for (int i = 0; i < playlist->count; i++) {
        if (playlist->music_ids[i] == music_id) {
            for (int j = i; j < playlist->count - 1; j++) {
                playlist->music_ids[j] = playlist->music_ids[j + 1];
            }
            playlist->count--;
            playlist->modified_at = time(NULL);
            return true;
        }
    }
    return false;
}

bool playlist_contains_music(Playlist* playlist, int music_id) {
    if (!playlist) return false;
    for (int i = 0; i < playlist->count; i++) {
        if (playlist->music_ids[i] == music_id) return true;
    }
    return false;
}

void playlist_clear(Playlist* playlist) {
    if (!playlist) return;
    playlist->count = 0;
    playlist->modified_at = time(NULL);
}

void playlist_set_name(Playlist* playlist, const char* name) {
    if (!playlist || !name) return;
    free(playlist->name);
    playlist->name = strdup(name);
    playlist->modified_at = time(NULL);
}

void playlist_set_description(Playlist* playlist, const char* description) {
    if (!playlist) return;
    free(playlist->description);
    playlist->description = description ? strdup(description) : NULL;
    playlist->modified_at = time(NULL);
}

int playlist_get_music_index(Playlist* playlist, int music_id) {
    if (!playlist) return -1;
    for (int i = 0; i < playlist->count; i++) {
        if (playlist->music_ids[i] == music_id) return i;
    }
    return -1;
}

bool playlist_move_music(Playlist* playlist, int from_index, int to_index) {
    if (!playlist || from_index < 0 || from_index >= playlist->count ||
        to_index < 0 || to_index >= playlist->count) return false;
    
    int music_id = playlist->music_ids[from_index];
    
    if (from_index < to_index) {
        for (int i = from_index; i < to_index; i++) {
            playlist->music_ids[i] = playlist->music_ids[i + 1];
        }
    } else {
        for (int i = from_index; i > to_index; i--) {
            playlist->music_ids[i] = playlist->music_ids[i - 1];
        }
    }
    
    playlist->music_ids[to_index] = music_id;
    playlist->modified_at = time(NULL);
    return true;
}
