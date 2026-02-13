
#ifndef CATALOG_H
#define CATALOG_H

#include "music.h"
#include <stdbool.h>

//creation d'une structure de catlogue qaui gere pls music
typedef struct {
    Music** musics;      
    int count;           
    int capacity;        
} Catalog;

//creation d'un nouveau catalogue
Catalog* catalog_new(int initial_capacity);

//liberation de l'espace de toutes les music et on prend en param un catalogue
void catalog_free(Catalog* catalog);


bool catalog_add_music(Catalog* catalog, Music* music);


bool catalog_remove_music(Catalog* catalog, int music_id);


Music* catalog_get_music_by_id(Catalog* catalog, int music_id);


Music* catalog_get_music_by_filepath(Catalog* catalog, const char* filepath);


Catalog* catalog_search(Catalog* catalog, const char* search_term);

void catalog_sort(Catalog* catalog, const char* sort_by, bool ascending);


Catalog* catalog_filter_by_artist(Catalog* catalog, const char* artist);


Catalog* catalog_filter_by_album(Catalog* catalog, const char* album);


Catalog* catalog_filter_by_genre(Catalog* catalog, const char* genre);


char** catalog_get_artists(Catalog* catalog, int* count);


char** catalog_get_albums(Catalog* catalog, int* count);

char** catalog_get_genres(Catalog* catalog, int* count);


void catalog_free_string_list(char** list, int count);

void catalog_clear(Catalog* catalog);


void catalog_get_stats(Catalog* catalog, int* total_duration, int64_t* total_size, int* artist_count, int* album_count);

#endif 
