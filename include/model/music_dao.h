
#ifndef MUSIC_DAO_H
#define MUSIC_DAO_H

#include "music.h"
#include "catalog.h"
#include <sqlite3.h>
#include <stdbool.h>

/**
 * @brief Codes d'erreur DAO
 */
typedef enum {
    DAO_SUCCESS = 0,
    DAO_ERROR_NULL_POINTER = -1,
    DAO_ERROR_DB_OPEN = -2,
    DAO_ERROR_DB_EXEC = -3,
    DAO_ERROR_NOT_FOUND = -4,
    DAO_ERROR_DUPLICATE = -5,
    DAO_ERROR_INVALID_PARAM = -6
} DaoErrorCode;

/**
 * @brief Initialise la base de données et crée les tables si nécessaires
 * @param db_path Chemin vers le fichier SQLite
 * @return Pointeur vers la connexion SQLite, ou NULL en cas d'erreur
 */
sqlite3* music_dao_init(const char* db_path);

/**
 * @brief Ferme la connexion à la base de données
 * @param db Connexion SQLite
 */
void music_dao_close(sqlite3* db);

/**
 * @brief Insère une nouvelle musique dans la base
 * @param db Connexion SQLite
 * @param music Musique à insérer (l'ID sera mis à jour)
 * @return DAO_SUCCESS ou code d'erreur
 */
int music_dao_insert(sqlite3* db, Music* music);

/**
 * @brief Met à jour une musique existante
 * @param db Connexion SQLite
 * @param music Musique avec les nouvelles valeurs
 * @return DAO_SUCCESS ou code d'erreur
 */
int music_dao_update(sqlite3* db, const Music* music);

/**
 * @brief Supprime une musique par ID
 * @param db Connexion SQLite
 * @param music_id ID de la musique
 * @return DAO_SUCCESS ou code d'erreur
 */
int music_dao_delete(sqlite3* db, int music_id);

/**
 * @brief Récupère une musique par ID
 * @param db Connexion SQLite
 * @param music_id ID recherché
 * @return Musique trouvée (à libérer), ou NULL si non trouvée
 */
Music* music_dao_get_by_id(sqlite3* db, int music_id);

/**
 * @brief Récupère une musique par chemin de fichier
 * @param db Connexion SQLite
 * @param filepath Chemin du fichier
 * @return Musique trouvée (à libérer), ou NULL si non trouvée
 */
Music* music_dao_get_by_filepath(sqlite3* db, const char* filepath);

/**
 * @brief Récupère toutes les musiques
 * @param db Connexion SQLite
 * @return Catalogue contenant toutes les musiques (à libérer)
 */
Catalog* music_dao_get_all(sqlite3* db);

/**
 * @brief Recherche des musiques par terme de recherche
 * @param db Connexion SQLite
 * @param search_term Terme recherché (titre, artiste, album)
 * @return Catalogue des résultats (à libérer)
 */
Catalog* music_dao_search(sqlite3* db, const char* search_term);

/**
 * @brief Récupère les musiques d'un artiste
 * @param db Connexion SQLite
 * @param artist Nom de l'artiste
 * @return Catalogue filtré (à libérer)
 */
Catalog* music_dao_get_by_artist(sqlite3* db, const char* artist);

/**
 * @brief Récupère les musiques d'un album
 * @param db Connexion SQLite
 * @param album Nom de l'album
 * @return Catalogue filtré (à libérer)
 */
Catalog* music_dao_get_by_album(sqlite3* db, const char* album);

/**
 * @brief Récupère les musiques d'un genre
 * @param db Connexion SQLite
 * @param genre Genre musical
 * @return Catalogue filtré (à libérer)
 */
Catalog* music_dao_get_by_genre(sqlite3* db, const char* genre);

/**
 * @brief Incrémente le compteur de lectures d'une musique
 * @param db Connexion SQLite
 * @param music_id ID de la musique
 * @return DAO_SUCCESS ou code d'erreur
 */
int music_dao_increment_play_count(sqlite3* db, int music_id);

/**
 * @brief Vérifie si une musique existe par filepath
 * @param db Connexion SQLite
 * @param filepath Chemin du fichier
 * @return true si existe, false sinon
 */
bool music_dao_exists(sqlite3* db, const char* filepath);

/**
 * @brief Obtient le nombre total de musiques
 * @param db Connexion SQLite
 * @return Nombre de musiques, ou -1 en cas d'erreur
 */
int music_dao_count(sqlite3* db);

/**
 * @brief Récupère la liste unique des artistes
 * @param db Connexion SQLite
 * @param count Output: nombre d'artistes
 * @return Tableau de chaînes (à libérer)
 */
char** music_dao_get_artists(sqlite3* db, int* count);

/**
 * @brief Récupère la liste unique des albums
 * @param db Connexion SQLite
 * @param count Output: nombre d'albums
 * @return Tableau de chaînes (à libérer)
 */
char** music_dao_get_albums(sqlite3* db, int* count);

/**
 * @struct ArtistStat
 * @brief Statistiques d'un artiste
 */
typedef struct {
    char* name;
    int track_count;
    int total_duration;
} ArtistStat;

/**
 * @brief Récupère les statistiques pour tous les artistes
 * @param db Connexion SQLite
 * @param count Output: nombre d'artistes
 * @return Tableau de ArtistStat (libérer avec music_dao_free_artist_stats)
 */
ArtistStat* music_dao_get_artist_stats(sqlite3* db, int* count);

/**
 * @brief Libère le tableau de statistiques artistes
 * @param stats Tableau de stats
 * @param count Nombre d'éléments
 */
void music_dao_free_artist_stats(ArtistStat* stats, int count);

/**
 * @struct AlbumStat
 * @brief Statistiques d'un album
 */
typedef struct {
    char* title;
    char* artist;
    int track_count;
    int total_duration;
    int year;
} AlbumStat;

/**
 * @struct GenreStat
 * @brief Statistiques d'un genre
 */
typedef struct {
    char* name;
    int song_count;
    int total_duration;
} GenreStat;

/**
 * @brief Récupère les statistiques pour tous les albums
 * @param db Connexion SQLite
 * @param count Output: nombre d'albums
 * @return Tableau de AlbumStat (libérer avec music_dao_free_album_stats)
 */
AlbumStat* music_dao_get_album_stats(sqlite3* db, int* count);

/**
 * @brief Récupère les statistiques pour tous les genres
 * @param db Connexion SQLite
 * @param count Output: nombre de genres
 * @return Tableau de GenreStat (libérer avec music_dao_free_genre_stats)
 */
GenreStat* music_dao_get_genre_stats(sqlite3* db, int* count);

/**
 * @brief Libère le tableau de statistiques albums
 * @param stats Tableau de stats
 * @param count Nombre d'éléments
 */
void music_dao_free_album_stats(AlbumStat* stats, int count);

/**
 * @brief Libère le tableau de statistiques genres
 * @param stats Tableau de stats
 * @param count Nombre d'éléments
 */
void music_dao_free_genre_stats(GenreStat* stats, int count);

/**
 * @brief Récupère la liste unique des genres
 * @param db Connexion SQLite
 * @param count Output: nombre de genres
 * @return Tableau de chaînes (à libérer)
 */
char** music_dao_get_genres(sqlite3* db, int* count);

/**
 * @brief Convertit un code d'erreur DAO en message lisible
 * @param error_code Code d'erreur
 * @return Message d'erreur
 */
const char* music_dao_error_string(int error_code);

#endif /* MUSIC_DAO_H */
