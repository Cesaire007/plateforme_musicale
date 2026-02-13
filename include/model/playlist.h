#ifndef PLAYLIST_H
#define PLAYLIST_H

#include <stdbool.h>
#include <time.h>

//creation du type playlist
typedef struct {
    int id;                  
    char* name;              
    char* description;       
    int* music_ids;          
    int count;               
    int capacity;            
    time_t created_at;       
    time_t modified_at;      
} Playlist;

//creation d'une playlist
Playlist* playlist_new(const char* name);

// Libère une playlist
void playlist_free(Playlist* playlist);


bool playlist_add_music(Playlist* playlist, int music_id);


bool playlist_remove_music(Playlist* playlist, int music_id);


bool playlist_contains_music(Playlist* playlist, int music_id);


bool playlist_move_music(Playlist* playlist, int from_index, int to_index);


void playlist_clear(Playlist* playlist);


void playlist_set_name(Playlist* playlist, const char* name);

void playlist_set_description(Playlist* playlist, const char* description);


int playlist_get_music_index(Playlist* playlist, int music_id);

#endif 
