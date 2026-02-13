#include "view/edit_dialog.h"
#include <string.h>
#include <stdlib.h>

typedef struct {
    Music* music;
    OnEditCallback callback;
    void* user_data;
    
    GtkWidget* dialog;
    GtkWidget* title_entry;
    GtkWidget* artist_entry;
    GtkWidget* album_entry;
    GtkWidget* genre_entry;
    GtkWidget* year_spin;
} EditDialogData;

static void on_save_clicked(GtkWidget* button, gpointer data) {
    EditDialogData* dlg_data = (EditDialogData*)data;
    
    /* Récupérer les valeurs */
    const char* title = gtk_editable_get_text(GTK_EDITABLE(dlg_data->title_entry));
    const char* artist = gtk_editable_get_text(GTK_EDITABLE(dlg_data->artist_entry));
    const char* album = gtk_editable_get_text(GTK_EDITABLE(dlg_data->album_entry));
    const char* genre = gtk_editable_get_text(GTK_EDITABLE(dlg_data->genre_entry));
    int year = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(dlg_data->year_spin));
    
    /* Mettre à jour l'objet musique - COPIE DES NOUVELLES VALEURS */
    if (dlg_data->music) {
        music_set_title(dlg_data->music, title);
        music_set_artist(dlg_data->music, artist);
        music_set_album(dlg_data->music, album);
        
        if (dlg_data->music->genre) free(dlg_data->music->genre);
        dlg_data->music->genre = (genre && *genre) ? strdup(genre) : NULL;
        
        dlg_data->music->year = year;
        
        /* Appeler le callback */
        if (dlg_data->callback) {
            dlg_data->callback(dlg_data->music, dlg_data->user_data);
        }
    }
    
    gtk_window_destroy(GTK_WINDOW(dlg_data->dialog));
}

static void on_cancel_clicked(GtkWidget* button, gpointer data) {
    EditDialogData* dlg_data = (EditDialogData*)data;
    gtk_window_destroy(GTK_WINDOW(dlg_data->dialog));
}

static void on_dialog_destroy(GtkWidget* widget, gpointer data) {
    EditDialogData* dlg_data = (EditDialogData*)data;
    /* On ne libère pas music ici car elle appartient à l'appelant */
    g_free(dlg_data);
}

void show_edit_music_dialog(GtkWindow* parent, Music* music, OnEditCallback callback, void* user_data) {
    if (!music) return;
    
    EditDialogData* data = g_malloc0(sizeof(EditDialogData));
    data->music = music;
    data->callback = callback;
    data->user_data = user_data;
    
    data->dialog = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(data->dialog), "Modifier la musique");
    gtk_window_set_transient_for(GTK_WINDOW(data->dialog), parent);
    gtk_window_set_modal(GTK_WINDOW(data->dialog), TRUE);
    gtk_window_set_default_size(GTK_WINDOW(data->dialog), 400, 350);
    /* Centrer par rapport au parent si possible, sinon au centre */
    
    GtkWidget* content_area = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_margin_start(content_area, 20);
    gtk_widget_set_margin_end(content_area, 20);
    gtk_widget_set_margin_top(content_area, 20);
    gtk_widget_set_margin_bottom(content_area, 20);
    gtk_window_set_child(GTK_WINDOW(data->dialog), content_area);
    
    /* Grid pour les champs */
    GtkWidget* grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_box_append(GTK_BOX(content_area), grid);
    
    /* Titre */
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Titre :"), 0, 0, 1, 1);
    data->title_entry = gtk_entry_new();
    gtk_editable_set_text(GTK_EDITABLE(data->title_entry), music->title ? music->title : "");
    gtk_widget_set_hexpand(data->title_entry, TRUE);
    gtk_grid_attach(GTK_GRID(grid), data->title_entry, 1, 0, 1, 1);
    
    /* Artiste */
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Artiste :"), 0, 1, 1, 1);
    data->artist_entry = gtk_entry_new();
    gtk_editable_set_text(GTK_EDITABLE(data->artist_entry), music->artist ? music->artist : "");
    gtk_grid_attach(GTK_GRID(grid), data->artist_entry, 1, 1, 1, 1);
    
    /* Album */
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Album :"), 0, 2, 1, 1);
    data->album_entry = gtk_entry_new();
    gtk_editable_set_text(GTK_EDITABLE(data->album_entry), music->album ? music->album : "");
    gtk_grid_attach(GTK_GRID(grid), data->album_entry, 1, 2, 1, 1);
    
    /* Genre */
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Genre :"), 0, 3, 1, 1);
    data->genre_entry = gtk_entry_new();
    gtk_editable_set_text(GTK_EDITABLE(data->genre_entry), music->genre ? music->genre : "");
    gtk_grid_attach(GTK_GRID(grid), data->genre_entry, 1, 3, 1, 1);
    
    /* Année */
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Année :"), 0, 4, 1, 1);
    data->year_spin = gtk_spin_button_new_with_range(1900, 2100, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(data->year_spin), music->year > 0 ? music->year : 2024);
    gtk_grid_attach(GTK_GRID(grid), data->year_spin, 1, 4, 1, 1);
    
    /* Boutons */
    GtkWidget* button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_halign(button_box, GTK_ALIGN_END);
    gtk_widget_set_margin_top(button_box, 20);
    
    GtkWidget* cancel_btn = gtk_button_new_with_label("Annuler");
    g_signal_connect(cancel_btn, "clicked", G_CALLBACK(on_cancel_clicked), data);
    gtk_box_append(GTK_BOX(button_box), cancel_btn);
    
    GtkWidget* save_btn = gtk_button_new_with_label("Enregistrer");
    gtk_widget_add_css_class(save_btn, "suggested-action"); /* Style GTK par défaut pour l'action principale */
    g_signal_connect(save_btn, "clicked", G_CALLBACK(on_save_clicked), data);
    gtk_box_append(GTK_BOX(button_box), save_btn);
    
    gtk_box_append(GTK_BOX(content_area), button_box);
    
    g_signal_connect(data->dialog, "destroy", G_CALLBACK(on_dialog_destroy), data);
    
    gtk_widget_show(data->dialog);
}
