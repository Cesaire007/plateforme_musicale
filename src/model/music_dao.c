#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <stdlib.h>   // pour malloc/free
#include "model/music_dao.h"
#include "model/music.h"

#define CREATE_TABLE_SQL \
    "CREATE TABLE IF NOT EXISTS musics (" \
    "id INTEGER PRIMARY KEY AUTOINCREMENT," \
    "title TEXT NOT NULL," \
    "artist TEXT," \
    "album TEXT," \
    "year INTEGER," \
    "genre TEXT," \
    "duration INTEGER," \
    "filepath TEXT UNIQUE NOT NULL," \
    "format TEXT," \
    "filesize INTEGER," \
    "cover_path TEXT," \
    "play_count INTEGER DEFAULT 0," \
    "has_lyrics INTEGER DEFAULT 0," \
    "created_at DATETIME DEFAULT CURRENT_TIMESTAMP" \
    ")"

#define CREATE_PLAYLISTS_TABLE \
    "CREATE TABLE IF NOT EXISTS playlists (" \
    "id INTEGER PRIMARY KEY AUTOINCREMENT," \
    "name TEXT NOT NULL," \
    "description TEXT," \
    "created_at DATETIME DEFAULT CURRENT_TIMESTAMP," \
    "modified_at DATETIME DEFAULT CURRENT_TIMESTAMP" \
    ")"

#define CREATE_PLAYLIST_MUSICS_TABLE \
    "CREATE TABLE IF NOT EXISTS playlist_musics (" \
    "playlist_id INTEGER," \
    "music_id INTEGER," \
    "position INTEGER," \
    "FOREIGN KEY(playlist_id) REFERENCES playlists(id) ON DELETE CASCADE," \
    "FOREIGN KEY(music_id) REFERENCES musics(id) ON DELETE CASCADE," \
    "PRIMARY KEY(playlist_id, music_id)" \
    ")"

#define CREATE_ARTISTS_TABLE \
    "CREATE TABLE IF NOT EXISTS artists (" \
    "id INTEGER PRIMARY KEY AUTOINCREMENT," \
    "name TEXT UNIQUE NOT NULL" \
    ")"

#define CREATE_ALBUMS_TABLE \
    "CREATE TABLE IF NOT EXISTS albums (" \
    "id INTEGER PRIMARY KEY AUTOINCREMENT," \
    "title TEXT NOT NULL," \
    "artist_id INTEGER," \
    "year INTEGER," \
    "cover_path TEXT," \
    "FOREIGN KEY(artist_id) REFERENCES artists(id)," \
    "UNIQUE(title, artist_id)" \
    ")"

#define CREATE_GENRES_TABLE \
    "CREATE TABLE IF NOT EXISTS genres (" \
    "id INTEGER PRIMARY KEY AUTOINCREMENT," \
    "name TEXT UNIQUE NOT NULL" \
    ")"

#define CREATE_LYRICS_TABLE \
    "CREATE TABLE IF NOT EXISTS lyrics (" \
    "id INTEGER PRIMARY KEY AUTOINCREMENT," \
    "music_id INTEGER UNIQUE," \
    "content TEXT," \
    "language TEXT," \
    "FOREIGN KEY(music_id) REFERENCES musics(id) ON DELETE CASCADE" \
    ")"

/* Prototypes internes */
static Music* music_from_stmt(sqlite3_stmt* stmt);
void music_dao_sync_entities(sqlite3* db);

sqlite3* music_dao_init(const char* db_path) {
    if (!db_path) return NULL;
    
    sqlite3* db = NULL;
    int rc = sqlite3_open(db_path, &db);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur ouverture DB: %s\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return NULL;
    }
    
    /* Debug path */
    char *abs_path = realpath(db_path, NULL);
    if (abs_path) {
        printf("📂 Base de données : %s\n", abs_path);
        free(abs_path);
    } else {
        printf("⚠️  Base de données (path relatif) : %s\n", db_path);
    }

    /* Activer les foreign keys */
    sqlite3_exec(db, "PRAGMA foreign_keys = ON;", NULL, NULL, NULL);
    
    char* err_msg = NULL;
    
    /* Créer table musics */
    rc = sqlite3_exec(db, CREATE_TABLE_SQL, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur création table musics: %s\n", err_msg);
        sqlite3_free(err_msg);
        sqlite3_close(db);
        return NULL;
    }
    
    /* Créer table playlists */
    rc = sqlite3_exec(db, CREATE_PLAYLISTS_TABLE, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur création table playlists: %s\n", err_msg);
        sqlite3_free(err_msg);
        /* Continue quand même */
    }
    
    /* Créer table playlist_musics */
    rc = sqlite3_exec(db, CREATE_PLAYLIST_MUSICS_TABLE, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur création table playlist_musics: %s\n", err_msg);
        sqlite3_free(err_msg);
        /* Continue quand même */
    }

    /* Créer table artists */
    rc = sqlite3_exec(db, CREATE_ARTISTS_TABLE, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur création table artists: %s\n", err_msg);
        sqlite3_free(err_msg);
    }

    /* Créer table albums */
    rc = sqlite3_exec(db, CREATE_ALBUMS_TABLE, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur création table albums: %s\n", err_msg);
        sqlite3_free(err_msg);
    }

    /* Créer table genres */
    rc = sqlite3_exec(db, CREATE_GENRES_TABLE, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur création table genres: %s\n", err_msg);
        sqlite3_free(err_msg);
    }

    /* Créer table lyrics */
    rc = sqlite3_exec(db, CREATE_LYRICS_TABLE, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erreur création table lyrics: %s\n", err_msg);
        sqlite3_free(err_msg);
    }

    /* Sync entities */
    music_dao_sync_entities(db);
    
    printf("✅ Base de données initialisée\n");
    
    return db;
}

void music_dao_sync_entities(sqlite3* db) {
    if (!db) return;
    
    char* err_msg = NULL;
    
    /* Sync Artists */
    const char* sql_artists = "INSERT OR IGNORE INTO artists (name) SELECT DISTINCT artist FROM musics WHERE artist IS NOT NULL AND artist != ''";
    if (sqlite3_exec(db, sql_artists, NULL, NULL, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "Erreur sync artists: %s\n", err_msg);
        sqlite3_free(err_msg);
    }
    
    /* Sync Genres */
    const char* sql_genres = "INSERT OR IGNORE INTO genres (name) SELECT DISTINCT genre FROM musics WHERE genre IS NOT NULL AND genre != ''";
    if (sqlite3_exec(db, sql_genres, NULL, NULL, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "Erreur sync genres: %s\n", err_msg);
        sqlite3_free(err_msg);
    }
    
    /* Sync Albums - Un peu plus complexe car il faut lier à l'artiste */
    /* On insère d'abord les albums */
    /* Note: Dans une vraie implémentation, il faudrait gérer correctement l'artist_id. 
       Ici on fait une approximation simple pour le MVP */
    const char* sql_albums = "INSERT OR IGNORE INTO albums (title, artist_id, year, cover_path) "
                             "SELECT DISTINCT m.album, a.id, m.year, m.cover_path "
                             "FROM musics m "
                             "LEFT JOIN artists a ON m.artist = a.name "
                             "WHERE m.album IS NOT NULL AND m.album != ''";
                             
    if (sqlite3_exec(db, sql_albums, NULL, NULL, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "Erreur sync albums: %s\n", err_msg);
        sqlite3_free(err_msg);
    }
    
    printf("🔄 Entités synchronisées depuis la table musics\n");
}

void music_dao_close(sqlite3* db) {
    if (db) sqlite3_close(db);
}

int music_dao_insert(sqlite3* db, Music* music) {
    if (!db || !music) return DAO_ERROR_NULL_POINTER;
    
    if (music_dao_exists(db, music->filepath)) {
        return DAO_ERROR_DUPLICATE;
    }
    
    const char* sql = "INSERT INTO musics (title, artist, album, year, genre, duration, "
                     "filepath, format, filesize, cover_path, has_lyrics) "
                     "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) return DAO_ERROR_DB_EXEC;
    
    sqlite3_bind_text(stmt, 1, music->title ? music->title : "Unknown", -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, music->artist, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, music->album, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, music->year);
    sqlite3_bind_text(stmt, 5, music->genre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 6, music->duration);
    sqlite3_bind_text(stmt, 7, music->filepath, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, music->format, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 9, music->filesize);
    sqlite3_bind_text(stmt, 10, music->cover_path, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 11, music->has_lyrics ? 1 : 0);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) return DAO_ERROR_DB_EXEC;
    
    music->id = (int)sqlite3_last_insert_rowid(db);
    
    /* Synchroniser les entités après insertion pour mettre à jour artists, albums, genres */
    music_dao_sync_entities(db);
    
    return DAO_SUCCESS;
}

static Music* music_from_stmt(sqlite3_stmt* stmt) {
    Music* music = music_new();
    if (!music) return NULL;
    
    music->id = sqlite3_column_int(stmt, 0);
    music_set_title(music, (const char*)sqlite3_column_text(stmt, 1));
    music_set_artist(music, (const char*)sqlite3_column_text(stmt, 2));
    music_set_album(music, (const char*)sqlite3_column_text(stmt, 3));
    music->year = sqlite3_column_int(stmt, 4);
    music->genre = sqlite3_column_text(stmt, 5) ? 
                   strdup((const char*)sqlite3_column_text(stmt, 5)) : NULL;
    music->duration = sqlite3_column_int(stmt, 6);
    music_set_filepath(music, (const char*)sqlite3_column_text(stmt, 7));
    music->format = sqlite3_column_text(stmt, 8) ? 
                    strdup((const char*)sqlite3_column_text(stmt, 8)) : NULL;
    music->filesize = sqlite3_column_int64(stmt, 9);
    music->cover_path = sqlite3_column_text(stmt, 10) ? 
                        strdup((const char*)sqlite3_column_text(stmt, 10)) : NULL;
    music->play_count = sqlite3_column_int(stmt, 11);
    music->has_lyrics = sqlite3_column_int(stmt, 12) != 0;
    
    return music;
}

Catalog* music_dao_get_all(sqlite3* db) {
    if (!db) return NULL;
    
    Catalog* catalog = catalog_new(0);
    if (!catalog) return NULL;
    
    const char* sql = "SELECT id, title, artist, album, year, genre, duration, "
                     "filepath, format, filesize, cover_path, play_count, has_lyrics "
                     "FROM musics ORDER BY title";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        catalog_free(catalog);
        return NULL;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Music* music = music_from_stmt(stmt);
        if (music) {
            catalog_add_music(catalog, music);
            music_free(music);
        }
    }
    
    sqlite3_finalize(stmt);
    return catalog;
}

Music* music_dao_get_by_id(sqlite3* db, int music_id) {
    if (!db) return NULL;
    
    const char* sql = "SELECT id, title, artist, album, year, genre, duration, "
                     "filepath, format, filesize, cover_path, play_count, has_lyrics "
                     "FROM musics WHERE id = ?";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    
    sqlite3_bind_int(stmt, 1, music_id);
    
    Music* music = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        music = music_from_stmt(stmt);
    }
    
    sqlite3_finalize(stmt);
    return music;
}

bool music_dao_exists(sqlite3* db, const char* filepath) {
    if (!db || !filepath) return false;
    
    const char* sql = "SELECT COUNT(*) FROM musics WHERE filepath = ?";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    
    sqlite3_bind_text(stmt, 1, filepath, -1, SQLITE_TRANSIENT);
    
    bool exists = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        exists = sqlite3_column_int(stmt, 0) > 0;
    }
    
    sqlite3_finalize(stmt);
    return exists;
}

int music_dao_delete(sqlite3* db, int music_id) {
    if (!db) return DAO_ERROR_NULL_POINTER;
    
    const char* sql = "DELETE FROM musics WHERE id = ?";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return DAO_ERROR_DB_EXEC;
    }
    
    sqlite3_bind_int(stmt, 1, music_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    return (rc == SQLITE_DONE) ? DAO_SUCCESS : DAO_ERROR_DB_EXEC;
}

Catalog* music_dao_search(sqlite3* db, const char* search_term) {
    if (!db || !search_term) return catalog_new(0);
    
    Catalog* catalog = catalog_new(0);
    char pattern[512];
    snprintf(pattern, sizeof(pattern), "%%%s%%", search_term);
    
    const char* sql = "SELECT id, title, artist, album, year, genre, duration, "
                     "filepath, format, filesize, cover_path, play_count, has_lyrics "
                     "FROM musics WHERE title LIKE ? OR artist LIKE ? OR album LIKE ?";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        catalog_free(catalog);
        return NULL;
    }
    
    sqlite3_bind_text(stmt, 1, pattern, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, pattern, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, pattern, -1, SQLITE_TRANSIENT);
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Music* music = music_from_stmt(stmt);
        if (music) {
            catalog_add_music(catalog, music);
            music_free(music);
        }
    }
    
    sqlite3_finalize(stmt);
    return catalog;
}

int music_dao_increment_play_count(sqlite3* db, int music_id) {
    if (!db) return DAO_ERROR_NULL_POINTER;
    
    const char* sql = "UPDATE musics SET play_count = play_count + 1 WHERE id = ?";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return DAO_ERROR_DB_EXEC;
    }
    
    sqlite3_bind_int(stmt, 1, music_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    return (rc == SQLITE_DONE) ? DAO_SUCCESS : DAO_ERROR_DB_EXEC;
}

char** music_dao_get_artists(sqlite3* db, int* count) {
    if (!db || !count) return NULL;
    
    /* Use the artists table instead of scanning musics */
    const char* sql = "SELECT name FROM artists ORDER BY name";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        /* Fallback if table empty or error: older method */
        return NULL;
    }
    
    char** artists = NULL;
    *count = 0;
    int capacity = 50;
    artists = (char**)malloc(capacity * sizeof(char*));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            artists = (char**)realloc(artists, capacity * sizeof(char*));
        }
        const char* artist = (const char*)sqlite3_column_text(stmt, 0);
        artists[(*count)++] = strdup(artist);
    }
    
    sqlite3_finalize(stmt);
    
    /* Fallback if empty (maybe sync failed or not run yet?) */
    if (*count == 0) {
        free(artists);
        /* Old method fallback */
         const char* sql_old = "SELECT DISTINCT artist FROM musics WHERE artist IS NOT NULL AND artist != '' ORDER BY artist";
         if (sqlite3_prepare_v2(db, sql_old, -1, &stmt, NULL) != SQLITE_OK) {
            *count = 0;
            return NULL;
        }
        
        artists = (char**)malloc(capacity * sizeof(char*));
        *count = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
             if (*count >= capacity) {
                capacity *= 2;
                artists = (char**)realloc(artists, capacity * sizeof(char*));
            }
            const char* artist = (const char*)sqlite3_column_text(stmt, 0);
            artists[(*count)++] = strdup(artist);
        }
        sqlite3_finalize(stmt);
    }
    
    return artists;
}

const char* music_dao_error_string(int error_code) {
    switch (error_code) {
        case DAO_SUCCESS: return "Success";
        case DAO_ERROR_NULL_POINTER: return "Null pointer";
        case DAO_ERROR_DB_OPEN: return "Database open error";
        case DAO_ERROR_DB_EXEC: return "Database execution error";
        case DAO_ERROR_NOT_FOUND: return "Not found";
        case DAO_ERROR_DUPLICATE: return "Duplicate entry";
        default: return "Unknown error";
    }
}

Catalog* music_dao_get_by_artist(sqlite3* db, const char* artist) {
    if (!db || !artist) return NULL;
    
    Catalog* catalog = catalog_new(0);
    const char* sql = "SELECT id, title, artist, album, year, genre, duration, "
                      "filepath, format, filesize, cover_path, play_count, has_lyrics "
                      "FROM musics WHERE artist = ? ORDER BY title";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        catalog_free(catalog);
        return NULL;
    }
    
    sqlite3_bind_text(stmt, 1, artist, -1, SQLITE_TRANSIENT);
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Music* music = music_from_stmt(stmt);
        if (music) {
            catalog_add_music(catalog, music);
            music_free(music);
        }
    }
    
    sqlite3_finalize(stmt);
    return catalog;
}

Catalog* music_dao_get_by_album(sqlite3* db, const char* album) {
    if (!db || !album) return NULL;
    
    Catalog* catalog = catalog_new(0);
    const char* sql = "SELECT id, title, artist, album, year, genre, duration, "
                      "filepath, format, filesize, cover_path, play_count, has_lyrics "
                      "FROM musics WHERE album = ? ORDER BY title";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        catalog_free(catalog);
        return NULL;
    }
    
    sqlite3_bind_text(stmt, 1, album, -1, SQLITE_TRANSIENT);
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Music* music = music_from_stmt(stmt);
        if (music) {
            catalog_add_music(catalog, music);
            music_free(music);
        }
    }
    
    sqlite3_finalize(stmt);
    return catalog;
}

Catalog* music_dao_get_by_genre(sqlite3* db, const char* genre) {
    if (!db || !genre) return NULL;
    
    Catalog* catalog = catalog_new(0);
    const char* sql = "SELECT id, title, artist, album, year, genre, duration, "
                      "filepath, format, filesize, cover_path, play_count, has_lyrics "
                      "FROM musics WHERE genre = ? ORDER BY title";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        catalog_free(catalog);
        return NULL;
    }
    
    sqlite3_bind_text(stmt, 1, genre, -1, SQLITE_TRANSIENT);
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Music* music = music_from_stmt(stmt);
        if (music) {
            catalog_add_music(catalog, music);
            music_free(music);
        }
    }
    
    sqlite3_finalize(stmt);
    return catalog;
}

int music_dao_count(sqlite3* db) {
    if (!db) return -1;
    const char* sql = "SELECT COUNT(*) FROM musics";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) count = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return count;
}

Music* music_dao_get_by_filepath(sqlite3* db, const char* filepath) {
    (void)db; (void)filepath;
    return NULL; // TODO
}

int music_dao_update(sqlite3* db, const Music* music) {
    if (!db || !music) return DAO_ERROR_NULL_POINTER;
    
    const char* sql = "UPDATE musics SET title=?, artist=?, album=?, genre=?, year=? WHERE id=?";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return DAO_ERROR_DB_EXEC;
    }
    
    sqlite3_bind_text(stmt, 1, music->title ? music->title : "Unknown", -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, music->artist, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, music->album, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, music->genre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, music->year);
    sqlite3_bind_int(stmt, 6, music->id);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) return DAO_ERROR_DB_EXEC;
    
    /* Synchroniser les entités pour mettre à jour artists, albums, genres si besoin */
    music_dao_sync_entities(db);
    
    return DAO_SUCCESS;
}

char** music_dao_get_albums(sqlite3* db, int* count) {
    if (!db || !count) return NULL;
    
    // Sélectionne les albums non-null et non-vides
    const char* sql = "SELECT DISTINCT album FROM musics WHERE album IS NOT NULL AND album != '' ORDER BY album";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *count = 0;
        return NULL;
    }
    
    char** albums = NULL;
    *count = 0;
    int capacity = 50;
    albums = (char**)malloc(capacity * sizeof(char*));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            albums = (char**)realloc(albums, capacity * sizeof(char*));
        }
        const char* album = (const char*)sqlite3_column_text(stmt, 0);
        albums[(*count)++] = strdup(album ? album : "Inconnu");
    }
    
    sqlite3_finalize(stmt);
    return albums;
}

ArtistStat* music_dao_get_artist_stats(sqlite3* db, int* count) {
    if (!db || !count) return NULL;
    
    /* Query to get name, count, duration duration from musics joined with artists */
    /* Note: Since we synced, we can rely on artists table. But for stats, grouping musics is easier */
    /* We select from artists table to ensure we get all valid artists, then join musics */
    const char* sql = "SELECT a.name, COUNT(m.id), SUM(m.duration) "
                      "FROM artists a "
                      "LEFT JOIN musics m ON a.name = m.artist "
                      "GROUP BY a.name "
                      "ORDER BY a.name";
                      
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *count = 0;
        return NULL;
    }
    
    ArtistStat* stats = NULL;
    *count = 0;
    int capacity = 50;
    stats = (ArtistStat*)malloc(capacity * sizeof(ArtistStat));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            stats = (ArtistStat*)realloc(stats, capacity * sizeof(ArtistStat));
        }
        
        const char* name = (const char*)sqlite3_column_text(stmt, 0);
        stats[*count].name = strdup(name ? name : "Inconnu");
        stats[*count].track_count = sqlite3_column_int(stmt, 1);
        stats[*count].total_duration = sqlite3_column_int(stmt, 2);
        (*count)++;
    }
    
    sqlite3_finalize(stmt);
    return stats;
}

void music_dao_free_artist_stats(ArtistStat* stats, int count) {
    if (!stats) return;
    for (int i = 0; i < count; i++) {
        free(stats[i].name);
    }
    free(stats);
}

AlbumStat* music_dao_get_album_stats(sqlite3* db, int* count) {
    if (!db || !count) return NULL;
    
    /* Query to get album stats */
    /* Select from albums table, join artists for name, join musics for aggregation */
    /* Note: if musics are linked to albums by name, we join on name */
    const char* sql = "SELECT al.title, ar.name, COUNT(m.id), SUM(m.duration), al.year "
                      "FROM albums al "
                      "LEFT JOIN artists ar ON al.artist_id = ar.id "
                      "LEFT JOIN musics m ON al.title = m.album AND (m.artist = ar.name OR (m.artist IS NULL AND ar.name IS NULL)) "
                      "GROUP BY al.title, ar.name "
                      "ORDER BY al.title";

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *count = 0;
        return NULL;
    }
    
    AlbumStat* stats = NULL;
    *count = 0;
    int capacity = 50;
    stats = (AlbumStat*)malloc(capacity * sizeof(AlbumStat));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            stats = (AlbumStat*)realloc(stats, capacity * sizeof(AlbumStat));
        }
        
        const char* title = (const char*)sqlite3_column_text(stmt, 0);
        const char* artist = (const char*)sqlite3_column_text(stmt, 1);
        
        stats[*count].title = strdup(title ? title : "Album inconnu");
        stats[*count].artist = strdup(artist ? artist : "Artiste inconnu");
        stats[*count].track_count = sqlite3_column_int(stmt, 2);
        stats[*count].total_duration = sqlite3_column_int(stmt, 3);
        stats[*count].year = sqlite3_column_int(stmt, 4);
        (*count)++;
    }
    
    sqlite3_finalize(stmt);
    return stats;
}

void music_dao_free_album_stats(AlbumStat* stats, int count) {
    if (!stats) return;
    for (int i = 0; i < count; i++) {
        free(stats[i].title);
        free(stats[i].artist);
    }
    free(stats);
}

GenreStat* music_dao_get_genre_stats(sqlite3* db, int* count) {
     if (!db || !count) return NULL;
    
    const char* sql = "SELECT g.name, COUNT(m.id), SUM(m.duration) "
                      "FROM genres g "
                      "LEFT JOIN musics m ON g.name = m.genre "
                      "GROUP BY g.name "
                      "ORDER BY g.name";

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *count = 0;
        return NULL;
    }
    
    GenreStat* stats = NULL;
    *count = 0;
    int capacity = 50;
    stats = (GenreStat*)malloc(capacity * sizeof(GenreStat));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            stats = (GenreStat*)realloc(stats, capacity * sizeof(GenreStat));
        }
        
        const char* name = (const char*)sqlite3_column_text(stmt, 0);
        stats[*count].name = strdup(name ? name : "Inconnu");
        stats[*count].song_count = sqlite3_column_int(stmt, 1);
        stats[*count].total_duration = sqlite3_column_int(stmt, 2);
        (*count)++;
    }
    
    sqlite3_finalize(stmt);
    return stats;
}

void music_dao_free_genre_stats(GenreStat* stats, int count) {
    if (!stats) return;
    for (int i = 0; i < count; i++) {
        free(stats[i].name);
    }
    free(stats);
}

char** music_dao_get_genres(sqlite3* db, int* count) {
    if (!db || !count) return NULL;
    
    const char* sql = "SELECT DISTINCT genre FROM musics WHERE genre IS NOT NULL AND genre != '' ORDER BY genre";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *count = 0;
        return NULL;
    }
    
    char** genres = NULL;
    *count = 0;
    int capacity = 50;
    genres = (char**)malloc(capacity * sizeof(char*));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            genres = (char**)realloc(genres, capacity * sizeof(char*));
        }
        const char* genre = (const char*)sqlite3_column_text(stmt, 0);
        genres[(*count)++] = strdup(genre ? genre : "Inconnu");
    }
    
    sqlite3_finalize(stmt);
    return genres;
}
