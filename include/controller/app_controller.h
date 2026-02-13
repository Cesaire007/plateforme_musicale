
#ifndef APP_CONTROLLER_H
#define APP_CONTROLLER_H

#include "model/catalog.h"
#include "model/playlist.h"
#include "model/audio_player.h"
#include "model/music_dao.h"
#include <sqlite3.h>
#include <gtk/gtk.h>
#include <stdbool.h>

/**
 * @struct AppController
 * @brief Contrôleur central de l'application
 */
typedef struct {
    /* Modèle */
    Catalog* catalog;
    Playlist** playlists;
    int playlist_count;
    AudioPlayer* player;
    
    /* Base de données */
    sqlite3* db;
    
    /* État de l'application */
    char* current_view;          /**< "catalog", "artists", "albums", "playlists", "karaoke" */
    char* search_term;           /**< Terme de recherche actif */
    int selected_music_id;       /**< ID de la musique sélectionnée */
    int selected_playlist_id;    /**< ID de la playlist sélectionnée */
    
    /* Configuration */
    char* db_path;               /**< Chemin de la base de données */
    char* music_directory;       /**< Répertoire par défaut des musiques */
} AppController;

/**
 * @brief Crée un nouveau contrôleur
 * @param db_path Chemin vers la base de données
 * @return Pointeur vers le contrôleur, ou NULL en cas d'erreur
 */
AppController* app_controller_new(const char* db_path);

/**
 * @brief Libère le contrôleur
 * @param controller Contrôleur à libérer
 */
void app_controller_free(AppController* controller);

/**
 * @brief Initialise le contrôleur (charge les données)
 * @param controller Contrôleur
 * @return true si succès, false sinon
 */
bool app_controller_init(AppController* controller);

/**
 * @brief Rafraîchit le catalogue depuis la base de données
 * @param controller Contrôleur
 * @return true si succès, false sinon
 */
bool app_controller_refresh_catalog(AppController* controller);

/**
 * @brief Importe des fichiers audio
 * @param controller Contrôleur
 * @param filepaths Tableau de chemins de fichiers
 * @param count Nombre de fichiers
 * @return Nombre de fichiers importés avec succès
 */
int app_controller_import_files(AppController* controller, char** filepaths, int count);

/**
 * @brief Supprime une musique
 * @param controller Contrôleur
 * @param music_id ID de la musique
 * @return true si succès, false sinon
 */
bool app_controller_delete_music(AppController* controller, int music_id);

/**
 * @brief Lance la lecture d'une musique
 * @param controller Contrôleur
 * @param music_id ID de la musique
 * @return true si succès, false sinon
 */
bool app_controller_play_music(AppController* controller, int music_id);
bool app_controller_play_catalog_music(AppController* controller, Catalog* catalog, int music_id);

/**
 * @brief Crée une nouvelle playlist
 * @param controller Contrôleur
 * @param name Nom de la playlist
 * @return Playlist créée, ou NULL en cas d'erreur
 */
Playlist* app_controller_create_playlist(AppController* controller, const char* name);

/**
 * @brief Supprime une playlist
 * @param controller Contrôleur
 * @param playlist_id ID de la playlist
 * @return true si succès, false sinon
 */
bool app_controller_delete_playlist(AppController* controller, int playlist_id);

/**
 * @brief Ajoute une musique à une playlist
 * @param controller Contrôleur
 * @param playlist_id ID de la playlist
 * @param music_id ID de la musique
 * @return true si succès, false sinon
 */
bool app_controller_add_to_playlist(AppController* controller, int playlist_id, int music_id);

/**
 * @brief Recherche dans le catalogue
 * @param controller Contrôleur
 * @param search_term Terme de recherche
 * @return Catalogue filtré (à ne pas libérer)
 */
Catalog* app_controller_search(AppController* controller, const char* search_term);

/**
 * @brief Change la vue actuelle
 * @param controller Contrôleur
 * @param view_name Nom de la vue ("catalog", "artists", "albums", "playlists", "karaoke")
 */
void app_controller_set_view(AppController* controller, const char* view_name);

/**
 * @brief Obtient le catalogue actuel (filtré si recherche active)
 * @param controller Contrôleur
 * @return Catalogue actuel
 */
Catalog* app_controller_get_current_catalog(AppController* controller);

/**
 * @brief Récupère les musiques d'un artiste
 * @param controller Contrôleur
 * @param artist Nom de l'artiste
 * @return Catalogue (à libérer)
 */
Catalog* app_controller_get_musics_by_artist(AppController* controller, const char* artist);

/**
 * @brief Récupère les musiques d'un album
 * @param controller Contrôleur
 * @param album Nom de l'album
 * @return Catalogue (à libérer)
 */
Catalog* app_controller_get_musics_by_album(AppController* controller, const char* album);

/**
 * @brief Récupère les musiques d'un genre
 * @param controller Contrôleur
 * @param genre Nom du genre
 * @return Catalogue (à libérer)
 */
Catalog* app_controller_get_musics_by_genre(AppController* controller, const char* genre);

/**
 * @brief Récupère les statistiques des artistes
 * @param controller Contrôleur
 * @param count Output: nombre d'artistes
 * @return Tableau de ArtistStat (libérer avec music_dao_free_artist_stats)
 */
ArtistStat* app_controller_get_artist_stats(AppController* controller, int* count);

/**
 * @brief Récupère les statistiques des albums
 * @param controller Contrôleur
 * @param count Output: nombre d'albums
 * @return Tableau de AlbumStat (libérer avec music_dao_free_album_stats)
 */
AlbumStat* app_controller_get_album_stats(AppController* controller, int* count);

/**
 * @brief Récupère les statistiques des genres
 * @param controller Contrôleur
 * @param count Output: nombre de genres
 * @return Tableau de GenreStat (libérer avec music_dao_free_genre_stats)
 */
GenreStat* app_controller_get_genre_stats(AppController* controller, int* count);

#endif /* APP_CONTROLLER_H */
