
#ifndef PLAYLIST_DAO_H
#define PLAYLIST_DAO_H

#include "playlist.h"
#include <sqlite3.h>
#include <stdbool.h>

/**
 * @brief Insère une nouvelle playlist dans la base
 * @param db Connexion SQLite
 * @param playlist Playlist à insérer (l'ID sera mis à jour)
 * @return 0 si succès, code d'erreur sinon
 */
int playlist_dao_insert(sqlite3* db, Playlist* playlist);

/**
 * @brief Met à jour une playlist existante
 * @param db Connexion SQLite
 * @param playlist Playlist avec les nouvelles valeurs
 * @return 0 si succès, code d'erreur sinon
 */
int playlist_dao_update(sqlite3* db, const Playlist* playlist);

/**
 * @brief Supprime une playlist par ID
 * @param db Connexion SQLite
 * @param playlist_id ID de la playlist
 * @return 0 si succès, code d'erreur sinon
 */
int playlist_dao_delete(sqlite3* db, int playlist_id);

/**
 * @brief Récupère une playlist par ID
 * @param db Connexion SQLite
 * @param playlist_id ID recherché
 * @return Playlist trouvée (à libérer), ou NULL si non trouvée
 */
Playlist* playlist_dao_get_by_id(sqlite3* db, int playlist_id);

/**
 * @brief Récupère toutes les playlists
 * @param db Connexion SQLite
 * @param count Output: nombre de playlists
 * @return Tableau de playlists (à libérer)
 */
Playlist** playlist_dao_get_all(sqlite3* db, int* count);

/**
 * @brief Ajoute une musique à une playlist
 * @param db Connexion SQLite
 * @param playlist_id ID de la playlist
 * @param music_id ID de la musique
 * @param position Position dans la playlist (-1 pour fin)
 * @return 0 si succès, code d'erreur sinon
 */
int playlist_dao_add_music(sqlite3* db, int playlist_id, int music_id, int position);

/**
 * @brief Supprime une musique d'une playlist
 * @param db Connexion SQLite
 * @param playlist_id ID de la playlist
 * @param music_id ID de la musique
 * @return 0 si succès, code d'erreur sinon
 */
int playlist_dao_remove_music(sqlite3* db, int playlist_id, int music_id);

/**
 * @brief Récupère les musiques d'une playlist
 * @param db Connexion SQLite
 * @param playlist_id ID de la playlist
 * @param count Output: nombre de musiques
 * @return Tableau d'IDs de musiques (à libérer)
 */
int* playlist_dao_get_music_ids(sqlite3* db, int playlist_id, int* count);

/**
 * @brief Vérifie si une playlist existe
 * @param db Connexion SQLite
 * @param playlist_id ID de la playlist
 * @return true si existe, false sinon
 */
bool playlist_dao_exists(sqlite3* db, int playlist_id);

/**
 * @brief Obtient le nombre total de playlists
 * @param db Connexion SQLite
 * @return Nombre de playlists, ou -1 en cas d'erreur
 */
int playlist_dao_count(sqlite3* db);

/**
 * @brief Libère un tableau de playlists
 * @param playlists Tableau à libérer
 * @param count Nombre d'éléments
 */
void playlist_dao_free_array(Playlist** playlists, int count);

#endif /* PLAYLIST_DAO_H */
