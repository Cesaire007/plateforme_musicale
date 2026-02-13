
#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <gtk/gtk.h>
#include "controller/app_controller.h"

/**
 * @struct AppContext
 * @brief Context global de l'application
 */
typedef struct {
    GtkApplication* app;
    GtkWidget* window;
    AppController* controller;
    
    /* Widgets principaux */
    GtkWidget* sidebar;
    GtkWidget* sidebar_list;          /**< ListBox de navigation */
    GtkWidget* content_area;
    GtkWidget* content_stack;         /**< Stack pour les différentes vues */
    GtkWidget* statusbar;
    GtkWidget* search_entry;
    
    /* Liste des musiques */
    GtkWidget* music_tree_view;
    GtkListStore* music_list_store;
    
    /* Player controls */
    GtkWidget* play_button;
    GtkWidget* pause_button;
    GtkWidget* stop_button;
    GtkWidget* prev_button;
    GtkWidget* next_button;
    GtkWidget* volume_scale;
    GtkWidget* progress_scale;
    GtkWidget* time_label;
    GtkWidget* player_info_label;
    GtkWidget* album_art;             /**< Image de l'album */
    
    /* Boutons toolbar */
    GtkWidget* import_button;
    GtkWidget* playlist_button;
    GtkWidget* add_to_playlist_button; /**< Bouton ajouter à playlist */
    GtkWidget* edit_button;           /**< Bouton modifier musique */
    GtkWidget* delete_button;         /**< Bouton supprimer musique */
    GtkWidget* shuffle_button;
    GtkWidget* repeat_button;
    GtkWidget* karaoke_button;        /**< Bouton karaoké */
    GtkWidget* theme_button;          /**< Bouton basculer thème clair/sombre */
    
    /* États UI */
    bool is_dragging_progress;
    guint progress_update_id;         /**< ID du timer de mise à jour */
    
    /* Karaoké */
    GtkWidget* karaoke_lyrics_label;  /**< Label des paroles */
    guint karaoke_timer_id;           /**< Timer karaoké */
} AppContext;

/**
 * @brief Crée la fenêtre principale
 * @param app Application GTK
 * @param controller Contrôleur de l'application
 * @return Contexte de l'application
 */
AppContext* main_window_create(GtkApplication* app, AppController* controller);

/**
 * @brief Libère le contexte de la fenêtre
 * @param ctx Contexte à libérer
 */
void main_window_free(AppContext* ctx);

/**
 * @brief Rafraîchit la liste des musiques
 * @param ctx Contexte de l'application
 */
void main_window_refresh_music_list(AppContext* ctx);

/**
 * @brief Met à jour la barre d'état
 * @param ctx Contexte de l'application
 * @param message Message à afficher
 */
void main_window_set_status(AppContext* ctx, const char* message);

/**
 * @brief Met à jour les informations du lecteur
 * @param ctx Contexte de l'application
 * @param music Musique en cours de lecture (ou NULL)
 */
void main_window_update_player_info(AppContext* ctx, Music* music);

/**
 * @brief Met à jour la barre de progression
 * @param ctx Contexte de l'application
 * @param position Position actuelle (secondes)
 * @param duration Durée totale (secondes)
 */
void main_window_update_progress(AppContext* ctx, double position, double duration);

/**
 * @brief Met à jour l'état des boutons de lecture
 * @param ctx Contexte de l'application
 * @param state État du lecteur
 */
void main_window_update_play_state(AppContext* ctx, PlayerState state);

/**
 * @brief Affiche une vue spécifique
 * @param ctx Contexte de l'application
 * @param view_name Nom de la vue
 */
void main_window_show_view(AppContext* ctx, const char* view_name);

/**
 * @brief Sélectionne une ligne dans la sidebar
 * @param ctx Contexte de l'application
 * @param index Index de la ligne (0-4)
 */
void main_window_select_sidebar_row(AppContext* ctx, int index);

#endif /* MAIN_WINDOW_H */
