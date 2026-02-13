

#include "model/audio_player.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static gboolean position_timer_callback(gpointer data);
static void on_bus_message(GstBus* bus, GstMessage* message, gpointer data);

AudioPlayer* audio_player_new(void) {
    /* Configuration automatique pour WSLg avant gst_init */
    const char* wslg_socket = "/mnt/wslg/PulseServer";
    if (g_file_test(wslg_socket, G_FILE_TEST_EXISTS)) {
        setenv("PULSE_SERVER", "unix:/mnt/wslg/PulseServer", 1);
        printf("🔧 Environnement WSLg configuré via PULSE_SERVER\n");
    }

    if (!gst_is_initialized()) {
        gst_init(NULL, NULL);
    }
    
    AudioPlayer* player = (AudioPlayer*)calloc(1, sizeof(AudioPlayer));
    if (!player) return NULL;
    
    /* Créer le pipeline GStreamer avec playbin3 pour meilleure gestion audio */
    player->pipeline = gst_element_factory_make("playbin3", "player");
    if (!player->pipeline) {
        /* Fallback sur playbin si playbin3 n'existe pas */
        printf("⚠️ playbin3 non disponible, utilisation de playbin\n");
        player->pipeline = gst_element_factory_make("playbin", "player");
        if (!player->pipeline) {
            fprintf(stderr, "Erreur: impossible de créer le pipeline audio\n");
            free(player);
            return NULL;
        }
    }

    /* Configuration du buffer pour éviter les grattements */
    g_object_set(G_OBJECT(player->pipeline),
                 "buffer-size", 20 * 1024 * 1024,  /* 20 MB buffer */
                 "buffer-duration", 10 * GST_SECOND, /* 10 secondes de buffer */
                 NULL);
    
    /* Configuration audio pour WSL - mode diagnostic */
    GstElement* audio_sink = NULL;

    /* Vérifier que PulseAudio est accessible */
    const char* pulse_server = g_getenv("PULSE_SERVER");
    if (!pulse_server) {
        pulse_server = "unix:/mnt/wslg/PulseServer";
        g_setenv("PULSE_SERVER", pulse_server, TRUE);
        printf("🔧 PULSE_SERVER défini: %s\n", pulse_server);
    }

    /* Configuration audio robuste : essayer plusieurs backends automatiquement */

    /* Utiliser autoaudiosink qui gère les fallbacks automatiquement */
    audio_sink = gst_element_factory_make("autoaudiosink", "audio-sink");

    if (audio_sink) {
        printf("🔊 Sink audio configuré (détection automatique)\n");
        g_object_set(G_OBJECT(player->pipeline), "audio-sink", audio_sink, NULL);
    } else {
        fprintf(stderr, "❌ ERREUR: Impossible de créer un sink audio\n");
    }
    
    /* Configuration initiale */
    player->state = PLAYER_STATE_STOPPED;
    player->volume = 0.8;
    player->shuffle = false;
    player->repeat = REPEAT_NONE;
    player->current_index = -1;
    
    /* Appliquer le volume initial */
    g_object_set(G_OBJECT(player->pipeline), "volume", player->volume, NULL);
    
    /* Connecter au bus pour les messages */
    GstBus* bus = gst_element_get_bus(player->pipeline);
    gst_bus_add_signal_watch(bus);
    g_signal_connect(bus, "message", G_CALLBACK(on_bus_message), player);
    gst_object_unref(bus);
    
    printf("✅ Lecteur audio initialisé\n");
    
    return player;
}

void audio_player_free(AudioPlayer* player) {
    if (!player) return;
    
    /* Arrêter le timer */
    if (player->position_timer) {
        g_source_remove(player->position_timer);
        player->position_timer = 0;
    }
    
    /* Arrêter le pipeline */
    if (player->pipeline) {
        gst_element_set_state(player->pipeline, GST_STATE_NULL);
        
        /* Attendre que le changement d'état soit effectif */
        gst_element_get_state(player->pipeline, NULL, NULL, GST_CLOCK_TIME_NONE);
        
        gst_object_unref(player->pipeline);
    }
    
    if (player->current_music) {
        music_free(player->current_music);
    }
    
    if (player->playlist) {
        catalog_free(player->playlist);
    }
    
    free(player);
}

bool audio_player_load(AudioPlayer* player, Music* music) {
    if (!player || !music || !music->filepath) return false;
    
    /* Arrêter la lecture actuelle proprement */
    if (player->state != PLAYER_STATE_STOPPED) {
        gst_element_set_state(player->pipeline, GST_STATE_NULL);
        gst_element_get_state(player->pipeline, NULL, NULL, 2 * GST_SECOND);
    }
    
    /* Préparer l'URI */
    gchar* uri = NULL;
    if (g_str_has_prefix(music->filepath, "file://")) {
        uri = g_strdup(music->filepath);
    } else {
        uri = g_filename_to_uri(music->filepath, NULL, NULL);
    }
    
    if (!uri) {
        fprintf(stderr, "Erreur: impossible de créer l'URI pour %s\n", music->filepath);
        return false;
    }
    
    printf("🎵 Chargement: %s\n", uri);
    
    /* Définir l'URI */
    g_object_set(G_OBJECT(player->pipeline), "uri", uri, NULL);
    g_free(uri);
    
    /* Sauvegarder la musique actuelle */
    if (player->current_music) {
        music_free(player->current_music);
    }
    player->current_music = music_copy(music);
    
    /* Mettre en état READY puis PAUSED pour précharger */
    GstStateChangeReturn ret = gst_element_set_state(player->pipeline, GST_STATE_READY);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        fprintf(stderr, "Erreur: impossible de mettre en état READY\n");
        return false;
    }
    
    ret = gst_element_get_state(player->pipeline, NULL, NULL, 2 * GST_SECOND);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        fprintf(stderr, "Erreur: timeout lors du passage en READY\n");
        return false;
    }
    
    /* Passer en PAUSED pour précharger */
    ret = gst_element_set_state(player->pipeline, GST_STATE_PAUSED);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        fprintf(stderr, "Erreur: impossible de préparer la lecture\n");
        return false;
    }
    
    /* Attendre que le préchargement soit terminé */
    ret = gst_element_get_state(player->pipeline, NULL, NULL, 5 * GST_SECOND);
    
    if (ret == GST_STATE_CHANGE_FAILURE) {
        fprintf(stderr, "Erreur: timeout lors du préchargement\n");
        return false;
    }
    
    player->state = PLAYER_STATE_PAUSED;
    
    return true;
}

bool audio_player_load_playlist(AudioPlayer* player, Catalog* catalog, int start_index) {
    if (!player || !catalog || start_index < 0 || start_index >= catalog->count) {
        return false;
    }
    
    /* Libérer l'ancienne playlist */
    if (player->playlist) {
        catalog_free(player->playlist);
    }
    
    /* Copier le catalogue */
    player->playlist = catalog_new(catalog->count);
    for (int i = 0; i < catalog->count; i++) {
        catalog_add_music(player->playlist, catalog->musics[i]);
    }
    
    player->current_index = start_index;
    
    /* Charger la première musique */
    return audio_player_load(player, catalog->musics[start_index]);
}

bool audio_player_play(AudioPlayer* player) {
    if (!player || !player->pipeline) return false;
    
    /* Si arrêté mais avec une musique chargée, recharger */
    if (player->state == PLAYER_STATE_STOPPED && player->current_music) {
        if (!audio_player_load(player, player->current_music)) {
            return false;
        }
    }
    
    GstStateChangeReturn ret = gst_element_set_state(player->pipeline, GST_STATE_PLAYING);
    
    if (ret == GST_STATE_CHANGE_FAILURE) {
        fprintf(stderr, "Erreur: impossible de démarrer la lecture\n");
        return false;
    }
    
    player->state = PLAYER_STATE_PLAYING;
    
    /* Démarrer le timer de position si pas déjà actif */
    if (player->position_timer == 0) {
        player->position_timer = g_timeout_add(200, position_timer_callback, player);
    }
    
    if (player->state_callback) {
        player->state_callback(PLAYER_STATE_PLAYING, player->callback_data);
    }
    
    printf("▶ Lecture démarrée\n");
    
    return true;
}

bool audio_player_pause(AudioPlayer* player) {
    if (!player || !player->pipeline) return false;
    
    /* Si déjà en pause, reprendre la lecture */
    if (player->state == PLAYER_STATE_PAUSED) {
        return audio_player_play(player);
    }
    
    gst_element_set_state(player->pipeline, GST_STATE_PAUSED);
    player->state = PLAYER_STATE_PAUSED;
    
    if (player->state_callback) {
        player->state_callback(PLAYER_STATE_PAUSED, player->callback_data);
    }
    
    printf("⏸ Pause\n");
    
    return true;
}

bool audio_player_stop(AudioPlayer* player) {
    if (!player || !player->pipeline) return false;
    
    gst_element_set_state(player->pipeline, GST_STATE_NULL);
    player->state = PLAYER_STATE_STOPPED;
    
    /* Arrêter le timer */
    if (player->position_timer) {
        g_source_remove(player->position_timer);
        player->position_timer = 0;
    }
    
    if (player->state_callback) {
        player->state_callback(PLAYER_STATE_STOPPED, player->callback_data);
    }
    
    printf("⏹ Arrêt\n");
    
    return true;
}

bool audio_player_next(AudioPlayer* player) {
    if (!player || !player->playlist || player->current_index < 0) return false;
    
    int next_index;
    
    if (player->shuffle) {
        /* Mode aléatoire */
        next_index = rand() % player->playlist->count;
    } else {
        next_index = player->current_index + 1;
    }
    
    if (next_index >= player->playlist->count) {
        if (player->repeat == REPEAT_ALL) {
            next_index = 0;
        } else {
            audio_player_stop(player);
            return false;
        }
    }
    
    player->current_index = next_index;
    
    if (audio_player_load(player, player->playlist->musics[next_index])) {
        if (player->track_callback) {
            player->track_callback(player->current_music, player->callback_data);
        }
        return audio_player_play(player);
    }
    
    return false;
}

bool audio_player_previous(AudioPlayer* player) {
    if (!player || !player->playlist || player->current_index < 0) return false;
    
    /* Si on est au-delà de 3 secondes, revenir au début de la piste */
    double pos = audio_player_get_position(player);
    if (pos > 3.0) {
        return audio_player_seek(player, 0.0);
    }
    
    int prev_index = player->current_index - 1;
    
    if (prev_index < 0) {
        if (player->repeat == REPEAT_ALL) {
            prev_index = player->playlist->count - 1;
        } else {
            /* Revenir au début de la première piste */
            return audio_player_seek(player, 0.0);
        }
    }
    
    player->current_index = prev_index;
    
    if (audio_player_load(player, player->playlist->musics[prev_index])) {
        if (player->track_callback) {
            player->track_callback(player->current_music, player->callback_data);
        }
        return audio_player_play(player);
    }
    
    return false;
}

void audio_player_set_volume(AudioPlayer* player, double volume) {
    if (!player || !player->pipeline) return;
    
    if (volume < 0.0) volume = 0.0;
    if (volume > 1.0) volume = 1.0;
    
    player->volume = volume;
    g_object_set(G_OBJECT(player->pipeline), "volume", volume, NULL);
}

double audio_player_get_volume(AudioPlayer* player) {
    if (!player) return 0.0;
    return player->volume;
}

bool audio_player_seek(AudioPlayer* player, double position) {
    if (!player || !player->pipeline) return false;
    
    if (player->state == PLAYER_STATE_STOPPED) return false;
    
    gint64 pos_ns = (gint64)(position * GST_SECOND);
    
    /* Utiliser un seek précis avec flush */
    gboolean result = gst_element_seek(player->pipeline,
                                        1.0,  /* rate */
                                        GST_FORMAT_TIME,
                                        GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_ACCURATE,
                                        GST_SEEK_TYPE_SET,
                                        pos_ns,
                                        GST_SEEK_TYPE_NONE,
                                        GST_CLOCK_TIME_NONE);
    
    if (result) {
        printf("⏩ Seek à %.1f secondes\n", position);
    } else {
        fprintf(stderr, "Erreur: seek échoué\n");
    }
    
    return result;
}

double audio_player_get_position(AudioPlayer* player) {
    if (!player || !player->pipeline) return -1.0;
    
    if (player->state == PLAYER_STATE_STOPPED) return 0.0;
    
    gint64 pos;
    if (gst_element_query_position(player->pipeline, GST_FORMAT_TIME, &pos)) {
        return (double)pos / GST_SECOND;
    }
    
    return -1.0;
}

double audio_player_get_duration(AudioPlayer* player) {
    if (!player || !player->pipeline) return -1.0;
    
    gint64 dur;
    if (gst_element_query_duration(player->pipeline, GST_FORMAT_TIME, &dur)) {
        return (double)dur / GST_SECOND;
    }
    
    /* Fallback sur la durée stockée dans les métadonnées */
    if (player->current_music && player->current_music->duration > 0) {
        return (double)player->current_music->duration;
    }
    
    return -1.0;
}

PlayerState audio_player_get_state(AudioPlayer* player) {
    return player ? player->state : PLAYER_STATE_STOPPED;
}

void audio_player_set_shuffle(AudioPlayer* player, bool shuffle) {
    if (player) {
        player->shuffle = shuffle;
        printf("🔀 Shuffle: %s\n", shuffle ? "activé" : "désactivé");
    }
}

void audio_player_set_repeat(AudioPlayer* player, RepeatMode repeat) {
    if (player) {
        player->repeat = repeat;
        const char* modes[] = {"Aucune", "Une piste", "Toutes"};
        printf("🔁 Répétition: %s\n", modes[repeat]);
    }
}

void audio_player_set_position_callback(AudioPlayer* player, PositionCallback callback, void* user_data) {
    if (!player) return;
    player->position_callback = callback;
    player->callback_data = user_data;
}

void audio_player_set_state_callback(AudioPlayer* player, StateCallback callback, void* user_data) {
    if (!player) return;
    player->state_callback = callback;
    player->callback_data = user_data;
}

void audio_player_set_track_callback(AudioPlayer* player, TrackChangeCallback callback, void* user_data) {
    if (!player) return;
    player->track_callback = callback;
    player->callback_data = user_data;
}

Music* audio_player_get_current_music(AudioPlayer* player) {
    return player ? player->current_music : NULL;
}

bool audio_player_is_playing(AudioPlayer* player) {
    return player && player->state == PLAYER_STATE_PLAYING;
}

bool audio_player_is_paused(AudioPlayer* player) {
    return player && player->state == PLAYER_STATE_PAUSED;
}

/* ========== CALLBACKS INTERNES ========== */

static gboolean position_timer_callback(gpointer data) {
    AudioPlayer* player = (AudioPlayer*)data;
    
    if (!player || player->state != PLAYER_STATE_PLAYING) {
        return G_SOURCE_CONTINUE;
    }
    
    if (player->position_callback) {
        double position = audio_player_get_position(player);
        double duration = audio_player_get_duration(player);
        
        if (position >= 0 && duration > 0) {
            player->position_callback(position, duration, player->callback_data);
        }
    }
    
    return G_SOURCE_CONTINUE;
}

static void on_bus_message(GstBus* bus, GstMessage* message, gpointer data) {
    (void)bus;
    AudioPlayer* player = (AudioPlayer*)data;
    
    switch (GST_MESSAGE_TYPE(message)) {
        case GST_MESSAGE_EOS:
            /* Fin de la piste */
            printf("📍 Fin de piste\n");
            if (player->repeat == REPEAT_ONE) {
                audio_player_seek(player, 0.0);
                audio_player_play(player);
            } else {
                if (!audio_player_next(player)) {
                    audio_player_stop(player);
                }
            }
            break;
            
        case GST_MESSAGE_ERROR: {
            GError* err = NULL;
            gchar* debug_info = NULL;
            gst_message_parse_error(message, &err, &debug_info);
            fprintf(stderr, "❌ Erreur GStreamer: %s\n", err->message);
            if (debug_info) {
                fprintf(stderr, "   Debug: %s\n", debug_info);
            }
            g_clear_error(&err);
            g_free(debug_info);
            audio_player_stop(player);
            break;
        }
        
        case GST_MESSAGE_WARNING: {
            GError* err = NULL;
            gchar* debug_info = NULL;
            gst_message_parse_warning(message, &err, &debug_info);
            fprintf(stderr, "⚠️ Avertissement GStreamer: %s\n", err->message);
            g_clear_error(&err);
            g_free(debug_info);
            break;
        }
        
        case GST_MESSAGE_BUFFERING: {
            gint percent = 0;
            gst_message_parse_buffering(message, &percent);
            printf("📊 Buffering: %d%%\n", percent);
            
            if (percent < 100) {
                /* Mettre en pause pendant le buffering pour éviter le grattement */
                if (player->state == PLAYER_STATE_PLAYING) {
                    printf("⏸ Pause pour buffering...\n");
                    gst_element_set_state(player->pipeline, GST_STATE_PAUSED);
                }
            } else {
                /* Reprendre après buffering complet */
                if (player->state == PLAYER_STATE_PLAYING) {
                    printf("▶ Buffering terminé, reprise de la lecture\n");
                    gst_element_set_state(player->pipeline, GST_STATE_PLAYING);
                }
            }
            break;
        }
        
        case GST_MESSAGE_ASYNC_DONE: {
            /* Le pipeline est prêt, on peut démarrer la lecture */
            printf("✅ Pipeline prêt\n");
            break;
        }
        
        case GST_MESSAGE_STATE_CHANGED: {
            if (GST_MESSAGE_SRC(message) == GST_OBJECT(player->pipeline)) {
                GstState old_state, new_state, pending_state;
                gst_message_parse_state_changed(message, &old_state, &new_state, &pending_state);
                /* Debug optionnel */
                /* printf("État: %s -> %s\n", 
                       gst_element_state_get_name(old_state),
                       gst_element_state_get_name(new_state)); */
            }
            break;
        }
        
        default:
            break;
    }
}
