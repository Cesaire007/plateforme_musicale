#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "controller/app_controller.h"
#include "model/music_dao.h"
#include "model/playlist_dao.h"
#include "model/metadata_extractor.h"

AppController* app_controller_new(const char* db_path) {
    AppController* ctrl = (AppController*)calloc(1, sizeof(AppController));
    if (!ctrl) return NULL;
    
    ctrl->db_path = db_path ? strdup(db_path) : strdup("data/musicatalog.db");
    ctrl->current_view = strdup("catalog");
    ctrl->selected_music_id = -1;
    ctrl->selected_playlist_id = -1;
    
    return ctrl;
}

void app_controller_free(AppController* controller) {
    if (!controller) return;
    
    if (controller->catalog) catalog_free(controller->catalog);
    if (controller->player) audio_player_free(controller->player);
    if (controller->db) music_dao_close(controller->db);
    
    if (controller->playlists) {
        playlist_dao_free_array(controller->playlists, controller->playlist_count);
    }
    
    free(controller->current_view);
    free(controller->search_term);
    free(controller->db_path);
    free(controller->music_directory);
    free(controller);
}

bool app_controller_init(AppController* controller) {
    if (!controller) return false;
    
    // Ouvrir la base de données
    controller->db = music_dao_init(controller->db_path);
    if (!controller->db) {
        fprintf(stderr, "Erreur: impossible d'initialiser la base de données\n");
        return false;
    }
    
    // Créer le lecteur audio
    controller->player = audio_player_new();
    if (!controller->player) {
        fprintf(stderr, "Erreur: impossible de créer le lecteur audio\n");
        return false;
    }
    
    // Charger le catalogue
    controller->catalog = music_dao_get_all(controller->db);
    if (!controller->catalog) {
        fprintf(stderr, "Erreur: impossible de charger le catalogue\n");
        return false;
    }
    
    // Charger les playlists
    controller->playlists = playlist_dao_get_all(controller->db, &controller->playlist_count);
    
    printf("✅ Catalogue chargé: %d musiques, %d playlists\n", 
           controller->catalog->count, controller->playlist_count);
    
    return true;
}

bool app_controller_refresh_catalog(AppController* controller) {
    if (!controller || !controller->db) return false;
    
    if (controller->catalog) {
        catalog_free(controller->catalog);
    }
    
    controller->catalog = music_dao_get_all(controller->db);
    return controller->catalog != NULL;
}

int app_controller_import_files(AppController* controller, char** filepaths, int count) {
    if (!controller || !filepaths || count <= 0) return 0;
    
    int imported = 0;
    
    for (int i = 0; i < count; i++) {
        if (music_dao_exists(controller->db, filepaths[i])) {
            printf("⚠️  Fichier déjà importé: %s\n", filepaths[i]);
            continue;
        }
        
        Music* music = music_new();
        if (!music) continue;
        
        // Extraire les métadonnées
        if (metadata_extract(filepaths[i], music)) {
            music_set_filepath(music, filepaths[i]);
            
            // Insérer dans la BDD
            int result = music_dao_insert(controller->db, music);
            if (result == DAO_SUCCESS) {
                printf("✅ Importé: %s - %s\n", 
                       music->artist ? music->artist : "Unknown",
                       music->title ? music->title : "Unknown");
                imported++;
            } else {
                printf("❌ Erreur lors de l'import: %s\n", music_dao_error_string(result));
            }
        } else {
            printf("❌ Impossible d'extraire les métadonnées: %s\n", filepaths[i]);
        }
        
        music_free(music);
    }
    
    // Rafraîchir le catalogue
    app_controller_refresh_catalog(controller);
    
    return imported;
}

bool app_controller_delete_music(AppController* controller, int music_id) {
    if (!controller || !controller->db) return false;
    
    int result = music_dao_delete(controller->db, music_id);
    if (result == DAO_SUCCESS) {
        app_controller_refresh_catalog(controller);
        return true;
    }
    
    return false;
}

bool app_controller_play_music(AppController* controller, int music_id) {
    if (!controller || !controller->player) return false;
    
    Music* music = catalog_get_music_by_id(controller->catalog, music_id);
    if (!music) return false;
    
    // Trouver l'index de la musique dans le catalogue
    int index = -1;
    for (int i = 0; i < controller->catalog->count; i++) {
        if (controller->catalog->musics[i]->id == music_id) {
            index = i;
            break;
        }
    }
    
    if (index == -1) return false;
    
    // Charger le catalogue entier comme playlist dans le lecteur
    // Cela permet aux boutons "Suivant" et "Précédent" de fonctionner
    if (!audio_player_load_playlist(controller->player, controller->catalog, index)) {
        return false;
    }
    
    // Incrémenter le compteur de lectures
    music_dao_increment_play_count(controller->db, music_id);
    
    // Démarrer la lecture
    return audio_player_play(controller->player);
}

bool app_controller_play_catalog_music(AppController* controller, Catalog* catalog, int music_id) {
    if (!controller || !controller->player || !catalog) {
        printf("❌ app_controller_play_catalog_music: INVALID ARGS (ctrl=%p, cat=%p)\n", controller, catalog);
        return false;
    }
    
    printf("🔍 Looking for music ID %d in catalog of %d items\n", music_id, catalog->count);
    
    // Trouver l'index
    int index = -1;
    for (int i = 0; i < catalog->count; i++) {
        if (catalog->musics[i]->id == music_id) {
            index = i;
            printf("✅ Found at index %d: %s\n", index, catalog->musics[i]->title);
            break;
        }
    }
    
    if (index == -1) {
        printf("❌ Music ID %d NOT FOUND in this catalog\n", music_id);
        return false;
    }
    
    // Charger ce catalogue spécifique comme playlist
    if (!audio_player_load_playlist(controller->player, catalog, index)) {
        printf("❌ audio_player_load_playlist FAILED\n");
        return false;
    }
    
    music_dao_increment_play_count(controller->db, music_id);
    return audio_player_play(controller->player);
}

Playlist* app_controller_create_playlist(AppController* controller, const char* name) {
    if (!controller || !name) return NULL;
    
    Playlist* playlist = playlist_new(name);
    if (!playlist) return NULL;
    
    int result = playlist_dao_insert(controller->db, playlist);
    if (result != 0) {
        playlist_free(playlist);
        return NULL;
    }
    
    // Rafraîchir les playlists
    if (controller->playlists) {
        playlist_dao_free_array(controller->playlists, controller->playlist_count);
    }
    controller->playlists = playlist_dao_get_all(controller->db, &controller->playlist_count);
    
    return playlist;
}

bool app_controller_delete_playlist(AppController* controller, int playlist_id) {
    if (!controller) return false;
    
    int result = playlist_dao_delete(controller->db, playlist_id);
    
    if (result == 0) {
        // Rafraîchir
        if (controller->playlists) {
            playlist_dao_free_array(controller->playlists, controller->playlist_count);
        }
        controller->playlists = playlist_dao_get_all(controller->db, &controller->playlist_count);
        return true;
    }
    
    return false;
}

bool app_controller_add_to_playlist(AppController* controller, int playlist_id, int music_id) {
    if (!controller) return false;
    
    return playlist_dao_add_music(controller->db, playlist_id, music_id, -1) == 0;
}

Catalog* app_controller_search(AppController* controller, const char* search_term) {
    if (!controller || !search_term || strlen(search_term) == 0) {
        return controller->catalog;
    }
    
    free(controller->search_term);
    controller->search_term = strdup(search_term);
    
    return music_dao_search(controller->db, search_term);
}

void app_controller_set_view(AppController* controller, const char* view_name) {
    if (!controller || !view_name) return;
    
    free(controller->current_view);
    controller->current_view = strdup(view_name);
}

Catalog* app_controller_get_current_catalog(AppController* controller) {
    if (!controller) return NULL;
    
    if (controller->search_term && strlen(controller->search_term) > 0) {
        return music_dao_search(controller->db, controller->search_term);
    }
    
    return controller->catalog;
}

Catalog* app_controller_get_musics_by_artist(AppController* controller, const char* artist) {
    if (!controller || !controller->db || !artist) return NULL;
    return music_dao_get_by_artist(controller->db, artist);
}

Catalog* app_controller_get_musics_by_album(AppController* controller, const char* album) {
    if (!controller || !controller->db || !album) return NULL;
    return music_dao_get_by_album(controller->db, album);
}

Catalog* app_controller_get_musics_by_genre(AppController* controller, const char* genre) {
    if (!controller || !controller->db || !genre) return NULL;
    return music_dao_get_by_genre(controller->db, genre);
}

ArtistStat* app_controller_get_artist_stats(AppController* controller, int* count) {
    if (!controller || !controller->db || !count) {
        if (count) *count = 0;
        return NULL;
    }
    
    return music_dao_get_artist_stats(controller->db, count);
}

AlbumStat* app_controller_get_album_stats(AppController* controller, int* count) {
    if (!controller || !controller->db || !count) {
        if (count) *count = 0;
        return NULL;
    }
    return music_dao_get_album_stats(controller->db, count);
}

GenreStat* app_controller_get_genre_stats(AppController* controller, int* count) {
    if (!controller || !controller->db || !count) {
        if (count) *count = 0;
        return NULL;
    }
    return music_dao_get_genre_stats(controller->db, count);
}
