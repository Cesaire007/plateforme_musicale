
#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "model/music.h"

Music* music_new(void) {
    Music* music = (Music*)calloc(1, sizeof(Music));
    if (music) {
        music_init(music);
    }
    return music;
}

void music_init(Music* music) {
    if (!music) return;
    
    music->id = 0;
    music->title = NULL;
    music->artist = NULL;
    music->album = NULL;
    music->year = 0;
    music->genre = NULL;
    music->duration = 0;
    music->filepath = NULL;
    music->format = NULL;
    music->filesize = 0;
    music->cover_path = NULL;
    music->play_count = 0;
    music->has_lyrics = false;
}

void music_free(Music* music) {
    if (!music) return;
    
    free(music->title);
    free(music->artist);
    free(music->album);
    free(music->genre);
    free(music->filepath);
    free(music->format);
    free(music->cover_path);
    free(music);
}

Music* music_copy(const Music* music) {
    if (!music) return NULL;
    
    Music* copy = music_new();
    if (!copy) return NULL;
    
    copy->id = music->id;
    copy->year = music->year;
    copy->duration = music->duration;
    copy->filesize = music->filesize;
    copy->play_count = music->play_count;
    copy->has_lyrics = music->has_lyrics;
    
    
    if (music->title) copy->title = strdup(music->title);
    if (music->artist) copy->artist = strdup(music->artist); 
    if (music->album) copy->album = strdup(music->album);
    if (music->genre) copy->genre = strdup(music->genre);
    if (music->filepath) copy->filepath = strdup(music->filepath);
    if (music->format) copy->format = strdup(music->format);
    if (music->cover_path) copy->cover_path = strdup(music->cover_path);
    
    return copy;
}

void music_set_title(Music* music, const char* title) {
    if (!music) return;
    free(music->title);
    music->title = title ? strdup(title) : NULL;
}

void music_set_artist(Music* music, const char* artist) {
    if (!music) return;
    free(music->artist);
    music->artist = artist ? strdup(artist) : NULL;
}

void music_set_album(Music* music, const char* album) {
    if (!music) return;
    free(music->album);
    music->album = album ? strdup(album) : NULL;
}

void music_set_filepath(Music* music, const char* filepath) {
    if (!music) return;
    free(music->filepath);
    music->filepath = filepath ? strdup(filepath) : NULL;
}

bool music_equals(const Music* m1, const Music* m2) {
    if (!m1 || !m2) return false;
    if (m1->id > 0 && m2->id > 0) return m1->id == m2->id;
    if (m1->filepath && m2->filepath) {
        return strcmp(m1->filepath, m2->filepath) == 0;
    }
    return false;
}

void music_format_duration(int duration, char* buffer, size_t size) {
    if (!buffer || size < 8) return;
    
    int minutes = duration / 60;
    int seconds = duration % 60;
    snprintf(buffer, size, "%02d:%02d", minutes, seconds);
}

void music_format_filesize(int64_t filesize, char* buffer, size_t size) {
    if (!buffer || size < 16) return;
    
    if (filesize < 1024) {
        snprintf(buffer, size, "%ld B", (long)filesize);
    } else if (filesize < 1024 * 1024) {
        snprintf(buffer, size, "%.1f KB", filesize / 1024.0);
    } else if (filesize < 1024 * 1024 * 1024) {
        snprintf(buffer, size, "%.1f MB", filesize / (1024.0 * 1024.0));
    } else {
        snprintf(buffer, size, "%.2f GB", filesize / (1024.0 * 1024.0 * 1024.0));
    }
}
