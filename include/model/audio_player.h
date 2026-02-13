
#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#include "music.h"
#include "catalog.h"
#include <gst/gst.h>
#include <stdbool.h>

/**
 * @enum PlayerState
 * @brief États possibles du lecteur
 */
typedef enum {
    PLAYER_STATE_STOPPED,    /**< Arrêté */
    PLAYER_STATE_PLAYING,    /**< En lecture */
    PLAYER_STATE_PAUSED      /**< En pause */
} PlayerState;

/**
 * @enum RepeatMode
 * @brief Modes de répétition
 */
typedef enum {
    REPEAT_NONE,             /**< Pas de répétition */
    REPEAT_ONE,              /**< Répéter la piste actuelle */
    REPEAT_ALL               /**< Répéter toute la liste */
} RepeatMode;

/**
 * @typedef PositionCallback
 * @brief Callback appelé périodiquement pour mettre à jour la position
 * @param position Position actuelle en secondes
 * @param duration Durée totale en secondes
 * @param user_data Données utilisateur
 */
typedef void (*PositionCallback)(double position, double duration, void* user_data);

/**
 * @typedef StateCallback
 * @brief Callback appelé lors d'un changement d'état
 * @param state Nouvel état
 * @param user_data Données utilisateur
 */
typedef void (*StateCallback)(PlayerState state, void* user_data);

/**
 * @typedef TrackChangeCallback
 * @brief Callback appelé lors d'un changement de piste
 * @param music Nouvelle musique en cours de lecture
 * @param user_data Données utilisateur
 */
typedef void (*TrackChangeCallback)(Music* music, void* user_data);

/**
 * @struct AudioPlayer
 * @brief Structure principale du lecteur audio
 */
typedef struct AudioPlayer {
    /* Pipeline GStreamer */
    GstElement* pipeline;
    GstElement* source;
    GstElement* decoder;
    GstElement* converter;
    GstElement* volume_element;
    GstElement* sink;
    
    /* État */
    PlayerState state;
    Music* current_music;
    Catalog* playlist;
    int current_index;
    
    /* Configuration */
    double volume;              /**< Volume (0.0 à 1.0) */
    bool shuffle;               /**< Mode aléatoire */
    RepeatMode repeat;          /**< Mode de répétition */
    
    /* Callbacks */
    PositionCallback position_callback;
    StateCallback state_callback;
    TrackChangeCallback track_callback;
    void* callback_data;
    
    /* Timers */
    guint position_timer;       /**< Timer pour mise à jour position */
} AudioPlayer;

/**
 * @brief Crée un nouveau lecteur audio
 * @return Pointeur vers le lecteur, ou NULL en cas d'erreur
 */
AudioPlayer* audio_player_new(void);

/**
 * @brief Libère le lecteur audio
 * @param player Lecteur à libérer
 */
void audio_player_free(AudioPlayer* player);

/**
 * @brief Charge une musique pour la lecture
 * @param player Lecteur audio
 * @param music Musique à charger
 * @return true si succès, false sinon
 */
bool audio_player_load(AudioPlayer* player, Music* music);

/**
 * @brief Charge un catalogue comme playlist
 * @param player Lecteur audio
 * @param catalog Catalogue à charger
 * @param start_index Index de départ (0-based)
 * @return true si succès, false sinon
 */
bool audio_player_load_playlist(AudioPlayer* player, Catalog* catalog, int start_index);

/**
 * @brief Démarre la lecture
 * @param player Lecteur audio
 * @return true si succès, false sinon
 */
bool audio_player_play(AudioPlayer* player);

/**
 * @brief Met en pause la lecture
 * @param player Lecteur audio
 * @return true si succès, false sinon
 */
bool audio_player_pause(AudioPlayer* player);

/**
 * @brief Arrête la lecture
 * @param player Lecteur audio
 * @return true si succès, false sinon
 */
bool audio_player_stop(AudioPlayer* player);

/**
 * @brief Passe à la piste suivante
 * @param player Lecteur audio
 * @return true si succès, false si fin de playlist
 */
bool audio_player_next(AudioPlayer* player);

/**
 * @brief Revient à la piste précédente
 * @param player Lecteur audio
 * @return true si succès, false si début de playlist
 */
bool audio_player_previous(AudioPlayer* player);

/**
 * @brief Définit le volume
 * @param player Lecteur audio
 * @param volume Volume (0.0 à 1.0)
 */
void audio_player_set_volume(AudioPlayer* player, double volume);

/**
 * @brief Obtient le volume actuel
 * @param player Lecteur audio
 * @return Volume (0.0 à 1.0)
 */
double audio_player_get_volume(AudioPlayer* player);

/**
 * @brief Se déplace à une position spécifique
 * @param player Lecteur audio
 * @param position Position en secondes
 * @return true si succès, false sinon
 */
bool audio_player_seek(AudioPlayer* player, double position);

/**
 * @brief Obtient la position actuelle de lecture
 * @param player Lecteur audio
 * @return Position en secondes, ou -1 en cas d'erreur
 */
double audio_player_get_position(AudioPlayer* player);

/**
 * @brief Obtient la durée totale
 * @param player Lecteur audio
 * @return Durée en secondes, ou -1 en cas d'erreur
 */
double audio_player_get_duration(AudioPlayer* player);

/**
 * @brief Obtient l'état actuel du lecteur
 * @param player Lecteur audio
 * @return État actuel
 */
PlayerState audio_player_get_state(AudioPlayer* player);

/**
 * @brief Active/désactive le mode aléatoire
 * @param player Lecteur audio
 * @param shuffle true pour activer, false pour désactiver
 */
void audio_player_set_shuffle(AudioPlayer* player, bool shuffle);

/**
 * @brief Définit le mode de répétition
 * @param player Lecteur audio
 * @param repeat Mode de répétition
 */
void audio_player_set_repeat(AudioPlayer* player, RepeatMode repeat);

/**
 * @brief Définit le callback de position
 * @param player Lecteur audio
 * @param callback Fonction callback
 * @param user_data Données utilisateur
 */
void audio_player_set_position_callback(AudioPlayer* player, 
                                        PositionCallback callback, 
                                        void* user_data);

/**
 * @brief Définit le callback d'état
 * @param player Lecteur audio
 * @param callback Fonction callback
 * @param user_data Données utilisateur
 */
void audio_player_set_state_callback(AudioPlayer* player, 
                                     StateCallback callback, 
                                     void* user_data);

/**
 * @brief Définit le callback de changement de piste
 * @param player Lecteur audio
 * @param callback Fonction callback
 * @param user_data Données utilisateur
 */
void audio_player_set_track_callback(AudioPlayer* player, 
                                     TrackChangeCallback callback, 
                                     void* user_data);

/**
 * @brief Obtient la musique actuellement en lecture
 * @param player Lecteur audio
 * @return Musique actuelle, ou NULL si aucune
 */
Music* audio_player_get_current_music(AudioPlayer* player);

/**
 * @brief Vérifie si le lecteur est en lecture
 * @param player Lecteur audio
 * @return true si en lecture, false sinon
 */
bool audio_player_is_playing(AudioPlayer* player);

/**
 * @brief Vérifie si le lecteur est en pause
 * @param player Lecteur audio
 * @return true si en pause, false sinon
 */
bool audio_player_is_paused(AudioPlayer* player);

#endif /* AUDIO_PLAYER_H */
