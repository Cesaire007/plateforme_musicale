#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <libgen.h>
#include <ctype.h>
#include <strings.h>
#include "model/metadata_extractor.h"
#include <gst/gst.h>
#include <gst/pbutils/pbutils.h>

bool metadata_extract(const char* filepath, Music* music) {
    if (!filepath || !music) return false;
    
    // Initialiser GStreamer si nécessaire
    if (!gst_is_initialized()) {
        gst_init(NULL, NULL);
    }
    
    // Utiliser GstDiscoverer pour extraire les métadonnées
    GError* error = NULL;
    GstDiscoverer* discoverer = gst_discoverer_new(5 * GST_SECOND, &error);
    if (!discoverer) {
        if (error) g_error_free(error);
        return false;
    }
    
    gchar* uri = g_filename_to_uri(filepath, NULL, NULL);
    if (!uri) {
        g_object_unref(discoverer);
        return false;
    }
    
    GstDiscovererInfo* info = gst_discoverer_discover_uri(discoverer, uri, &error);
    g_free(uri);
    
    if (!info || error) {
        if (error) g_error_free(error);
        g_object_unref(discoverer);
        return false;
    }
    
    // Extraire les tags
    const GstTagList* tags = gst_discoverer_info_get_tags(info);
    if (tags) {
        gchar* str = NULL;
        
        if (gst_tag_list_get_string(tags, GST_TAG_TITLE, &str)) {
            music_set_title(music, str);
            g_free(str);
        }
        
        if (gst_tag_list_get_string(tags, GST_TAG_ARTIST, &str)) {
            music_set_artist(music, str);
            g_free(str);
        }
        
        if (gst_tag_list_get_string(tags, GST_TAG_ALBUM, &str)) {
            music_set_album(music, str);
            g_free(str);
        }
        
        if (gst_tag_list_get_string(tags, GST_TAG_GENRE, &str)) {
            free(music->genre);
            music->genre = strdup(str);
            g_free(str);
        }
        
        GDate* date = NULL;
        if (gst_tag_list_get_date(tags, GST_TAG_DATE, &date)) {
            music->year = g_date_get_year(date);
            g_date_free(date);
        }
    }
    
    // Durée
    GstClockTime duration = gst_discoverer_info_get_duration(info);
    if (duration != GST_CLOCK_TIME_NONE) {
        music->duration = (int)(duration / GST_SECOND);
    }
    
    // Nettoyer
    gst_discoverer_info_unref(info);
    g_object_unref(discoverer);
    
    // Compléter avec extraction depuis nom de fichier si nécessaire
    if (!music->title || strlen(music->title) == 0) {
        metadata_extract_from_filename(filepath, music);
    }
    
    // Format et taille
    const char* format = metadata_detect_format(filepath);
    free(music->format);
    music->format = strdup(format);
    music->filesize = metadata_get_filesize(filepath);
    
    return true;
}

void metadata_extract_from_filename(const char* filepath, Music* music) {
    if (!filepath || !music) return;
    
    char* path_copy = strdup(filepath);
    char* filename = basename(path_copy);
    
    // Retirer l'extension
    char* dot = strrchr(filename, '.');
    if (dot) *dot = '\0';
    
    // Chercher le pattern "Artiste - Titre"
    char* dash = strstr(filename, " - ");
    if (dash) {
        *dash = '\0';
        if (!music->artist || strlen(music->artist) == 0) {
            music_set_artist(music, filename);
        }
        if (!music->title || strlen(music->title) == 0) {
            music_set_title(music, dash + 3);
        }
    } else {
        // Juste le titre
        if (!music->title || strlen(music->title) == 0) {
            music_set_title(music, filename);
        }
    }
    
    free(path_copy);
}

const char* metadata_detect_format(const char* filepath) {
    if (!filepath) return "unknown";
    
    const char* ext = strrchr(filepath, '.');
    if (!ext) return "unknown";
    ext++; // Skip le point
    
    if (strcasecmp(ext, "mp3") == 0) return "mp3";
    if (strcasecmp(ext, "flac") == 0) return "flac";
    if (strcasecmp(ext, "ogg") == 0) return "ogg";
    if (strcasecmp(ext, "wav") == 0) return "wav";
    if (strcasecmp(ext, "m4a") == 0) return "m4a";
    if (strcasecmp(ext, "opus") == 0) return "opus";
    if (strcasecmp(ext, "wma") == 0) return "wma";
    
    return "unknown";
}

int64_t metadata_get_filesize(const char* filepath) {
    if (!filepath) return -1;
    struct stat st;
    if (stat(filepath, &st) == 0) {
        return (int64_t)st.st_size;
    }
    return -1;
}

bool metadata_is_audio_file(const char* filepath) {
    const char* format = metadata_detect_format(filepath);
    return strcmp(format, "unknown") != 0;
}

int metadata_get_duration(const char* filepath) {
    Music temp_music;
    music_init(&temp_music);
    
    if (metadata_extract(filepath, &temp_music)) {
        int duration = temp_music.duration;
        // Pas besoin de free car pas d'allocation dynamique dans _init
        return duration;
    }
    
    return -1;
}

char* metadata_extract_cover(const char* filepath, const char* output_path) {
    (void)filepath; (void)output_path;
    return NULL; // incomplète
}

bool metadata_has_lyrics(const char* filepath) {
    (void)filepath;
    return false; //  incomplète
}

char* metadata_extract_lyrics(const char* filepath) {
    (void)filepath;
    return NULL; // incomplète
}
