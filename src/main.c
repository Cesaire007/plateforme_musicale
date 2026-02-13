#include <gtk/gtk.h>
#include "controller/app_controller.h"
#include "view/main_window.h"
#include <stdio.h>

// Callback pour mise à jour de la progression
static void on_position_changed(double position, double duration, void* user_data) {
    AppContext* ctx = (AppContext*)user_data;
    if (ctx && !ctx->is_dragging_progress) {
        main_window_update_progress(ctx, position, duration);
    }
}

// Callback pour changement d'état du lecteur
static void on_player_state_changed(PlayerState state, void* user_data) {
    AppContext* ctx = (AppContext*)user_data;
    if (ctx) {
        main_window_update_play_state(ctx, state);
    }
}

static void on_activate(GtkApplication* app, gpointer user_data) {
    (void)user_data;
    
    // Créer le contrôleur
    AppController* controller = app_controller_new("data/musicatalog.db");
    if (!controller) {
        fprintf(stderr, "Erreur: impossible de créer le contrôleur\n");
        return;
    }
    
    // Initialiser
    if (!app_controller_init(controller)) {
        fprintf(stderr, "Erreur: impossible d'initialiser le contrôleur\n");
        app_controller_free(controller);
        return;
    }
    
    // Créer la fenêtre principale
    AppContext* ctx = main_window_create(app, controller);
    if (!ctx) {
        fprintf(stderr, "Erreur: impossible de créer la fenêtre\n");
        app_controller_free(controller);
        return;
    }
    
    // CONNECTER LES CALLBACKS DU PLAYER
    if (controller->player) {
        audio_player_set_position_callback(controller->player, on_position_changed, ctx);
        audio_player_set_state_callback(controller->player, on_player_state_changed, ctx);
    }
    
    // Afficher la fenêtre
    gtk_window_present(GTK_WINDOW(ctx->window));
}

int main(int argc, char** argv) {
    // Initialiser GStreamer (pour le lecteur audio)
    gst_init(&argc, &argv);
    
    // Créer l'application GTK
    GtkApplication* app = gtk_application_new("fr.esiea.musicatalog", G_APPLICATION_DEFAULT_FLAGS);
    
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);
    
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    
    g_object_unref(app);
    
    return status;
}