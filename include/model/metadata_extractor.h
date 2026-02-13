
#ifndef METADATA_EXTRACTOR_H
#define METADATA_EXTRACTOR_H

#include "music.h"
#include <stdbool.h>


  //Utilise GStreamer pour extraire les métadonnées des fichiers audio.
  //Supporte : MP3 (ID3v1/v2), OGG Vorbis, FLAC, WAV, M4A, etc.

bool metadata_extract(const char* filepath, Music* music);


void metadata_extract_from_filename(const char* filepath, Music* music);


const char* metadata_detect_format(const char* filepath);


int64_t metadata_get_filesize(const char* filepath);

//pochette de l'album
char* metadata_extract_cover(const char* filepath, const char* output_path);

// a implementer pb avec les parole ou recuperé
bool metadata_has_lyrics(const char* filepath);

char* metadata_extract_lyrics(const char* filepath);


bool metadata_is_audio_file(const char* filepath);


int metadata_get_duration(const char* filepath);

#endif 