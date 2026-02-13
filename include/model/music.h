
#ifndef MUSIC_H
#define MUSIC_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h> 

// different champs de music
typedef struct {
    int id;                 
    char* title;             
    char* artist;            
    char* album;             
    int year;                
    char* genre;             
    int duration;            
    char* filepath;        
    char* format;           
    int64_t filesize;        
    char* cover_path;        
    int play_count;          
    bool has_lyrics;         
} Music;

// creation d'une nouvelle struture musique qui retourne un l'adresse vers espace crrer
Music* music_new(void);

//initialisation d'une musique 
void music_init(Music* music);

//libere la memoire d'une music
void music_free(Music* music);

//copie d'une musique renvoie la musique copier et prend en paramètre la musique a copier
Music* music_copy(const Music* music);

//definition du titre d'une musique et sauvegarde
void music_set_title(Music* music, const char* title);

//artiste
void music_set_artist(Music* music, const char* artist);

//album
void music_set_album(Music* music, const char* album);

//retourne le chemin d'accest vers une musique 
void music_set_filepath(Music* music, const char* filepath);

//comparaison de 2 music
bool music_equals(const Music* m1, const Music* m2);

//transformer le temps au format hh:mm:ss
void music_format_duration(int duration, char* buffer, size_t size);

// format la taille du fichier en mb ou kb ...
void music_format_filesize(int64_t filesize, char* buffer, size_t size);

#endif 