#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <stdlib.h>   // pour malloc/free
#include "model/playlist_dao.h"

#define CREATE_PLAYLISTS_TABLE \
    "CREATE TABLE IF NOT EXISTS playlists (" \
    "id INTEGER PRIMARY KEY AUTOINCREMENT," \
    "name TEXT NOT NULL," \
    "description TEXT," \
    "created_at DATETIME DEFAULT CURRENT_TIMESTAMP," \
    "modified_at DATETIME DEFAULT CURRENT_TIMESTAMP" \
    ")"

#define CREATE_PLAYLIST_MUSIC_TABLE \
    "CREATE TABLE IF NOT EXISTS playlist_musics (" \
    "playlist_id INTEGER," \
    "music_id INTEGER," \
    "position INTEGER," \
    "FOREIGN KEY(playlist_id) REFERENCES playlists(id)," \
    "FOREIGN KEY(music_id) REFERENCES musics(id)," \
    "PRIMARY KEY(playlist_id, music_id)" \
    ")"

int playlist_dao_insert(sqlite3* db, Playlist* playlist) {
    if (!db || !playlist) return -1;
    
    const char* sql = "INSERT INTO playlists (name, description) VALUES (?, ?)";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    
    sqlite3_bind_text(stmt, 1, playlist->name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, playlist->description, -1, SQLITE_TRANSIENT);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) return -1;
    
    playlist->id = (int)sqlite3_last_insert_rowid(db);
    
    // Insérer les musiques
    for (int i = 0; i < playlist->count; i++) {
        playlist_dao_add_music(db, playlist->id, playlist->music_ids[i], i);
    }
    
    return 0;
}

Playlist** playlist_dao_get_all(sqlite3* db, int* count) {
    if (!db || !count) return NULL;
    
    const char* sql = "SELECT id, name, description FROM playlists ORDER BY name";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *count = 0;
        return NULL;
    }
    
    Playlist** playlists = NULL;
    *count = 0;
    int capacity = 20;
    playlists = (Playlist**)malloc(capacity * sizeof(Playlist*));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            playlists = (Playlist**)realloc(playlists, capacity * sizeof(Playlist*));
        }
        
        Playlist* playlist = playlist_new((const char*)sqlite3_column_text(stmt, 1));
        playlist->id = sqlite3_column_int(stmt, 0);
        
        const char* desc = (const char*)sqlite3_column_text(stmt, 2);
        if (desc) playlist->description = strdup(desc);
        
        // Charger les musiques
        int music_count;
        int* music_ids = playlist_dao_get_music_ids(db, playlist->id, &music_count);
        for (int i = 0; i < music_count; i++) {
            playlist_add_music(playlist, music_ids[i]);
        }
        free(music_ids);
        
        playlists[(*count)++] = playlist;
    }
    
    sqlite3_finalize(stmt);
    return playlists;
}

int playlist_dao_add_music(sqlite3* db, int playlist_id, int music_id, int position) {
    if (!db) return -1;
    
    const char* sql = "INSERT OR REPLACE INTO playlist_musics (playlist_id, music_id, position) VALUES (?, ?, ?)";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    
    sqlite3_bind_int(stmt, 1, playlist_id);
    sqlite3_bind_int(stmt, 2, music_id);
    sqlite3_bind_int(stmt, 3, position);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    return (rc == SQLITE_DONE) ? 0 : -1;
}

int* playlist_dao_get_music_ids(sqlite3* db, int playlist_id, int* count) {
    if (!db || !count) return NULL;
    
    const char* sql = "SELECT music_id FROM playlist_musics WHERE playlist_id = ? ORDER BY position";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        *count = 0;
        return NULL;
    }
    
    sqlite3_bind_int(stmt, 1, playlist_id);
    
    int* music_ids = NULL;
    *count = 0;
    int capacity = 50;
    music_ids = (int*)malloc(capacity * sizeof(int));
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (*count >= capacity) {
            capacity *= 2;
            music_ids = (int*)realloc(music_ids, capacity * sizeof(int));
        }
        music_ids[(*count)++] = sqlite3_column_int(stmt, 0);
    }
    
    sqlite3_finalize(stmt);
    return music_ids;
}

void playlist_dao_free_array(Playlist** playlists, int count) {
    if (!playlists) return;
    for (int i = 0; i < count; i++) {
        playlist_free(playlists[i]);
    }
    free(playlists);
}

int playlist_dao_delete(sqlite3* db, int playlist_id) {
    if (!db) return -1;
    
    // Supprimer les liens playlist_musics
    const char* sql_links = "DELETE FROM playlist_musics WHERE playlist_id = ?";
    sqlite3_stmt* stmt_links;
    if (sqlite3_prepare_v2(db, sql_links, -1, &stmt_links, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt_links, 1, playlist_id);
        sqlite3_step(stmt_links);
        sqlite3_finalize(stmt_links);
    }
    
    // Supprimer la playlist
    const char* sql = "DELETE FROM playlists WHERE id = ?";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, playlist_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    return (rc == SQLITE_DONE) ? 0 : -1;
}

Playlist* playlist_dao_get_by_id(sqlite3* db, int playlist_id) {
    (void)db; (void)playlist_id;
    return NULL; // TODO
}

int playlist_dao_update(sqlite3* db, const Playlist* playlist) {
    (void)db; (void)playlist;
    return 0; // TODO
}

int playlist_dao_remove_music(sqlite3* db, int playlist_id, int music_id) {
    if (!db) return -1;
    
    const char* sql = "DELETE FROM playlist_musics WHERE playlist_id = ? AND music_id = ?";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    
    sqlite3_bind_int(stmt, 1, playlist_id);
    sqlite3_bind_int(stmt, 2, music_id);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    return (rc == SQLITE_DONE) ? 0 : -1;
}

bool playlist_dao_exists(sqlite3* db, int playlist_id) {
    (void)db; (void)playlist_id;
    return false; // TODO
}

int playlist_dao_count(sqlite3* db) {
    (void)db;
    return 0; // TODO
}
