
#ifndef VIEW_CALLBACKS_H
#define VIEW_CALLBACKS_H

#include <gtk/gtk.h>
#include "view/main_window.h"

/* Import */
void on_import_clicked(GtkButton* button, gpointer user_data);

/* Playlists */
void on_playlist_clicked(GtkButton* button, gpointer user_data);
void on_add_to_playlist_clicked(GtkButton* button, gpointer user_data);

/* Contrôles lecteur */
void on_play_clicked(GtkButton* button, gpointer user_data);
void on_pause_clicked(GtkButton* button, gpointer user_data);
void on_stop_clicked(GtkButton* button, gpointer user_data);
void on_prev_clicked(GtkButton* button, gpointer user_data);
void on_next_clicked(GtkButton* button, gpointer user_data);
void on_volume_changed(GtkRange* range, gpointer user_data);
void on_progress_changed(GtkRange* range, gpointer user_data);
void on_progress_press(GtkGestureClick* gesture, int n_press, double x, double y, gpointer user_data);
void on_progress_release(GtkGestureClick* gesture, int n_press, double x, double y, gpointer user_data);

/* Liste musiques */
void on_music_double_clicked(GtkTreeView* tree_view, GtkTreePath* path, GtkTreeViewColumn* column, gpointer user_data);
void on_music_selected(GtkTreeSelection* selection, gpointer user_data);

/* Navigation */
void on_sidebar_row_activated(GtkListBox* listbox, GtkListBoxRow* row, gpointer user_data);
void on_search_changed(GtkSearchEntry* entry, gpointer user_data);
void on_shuffle_toggled(GtkToggleButton* button, gpointer user_data);
void on_repeat_clicked(GtkButton* button, gpointer user_data);
void on_delete_music(GtkButton* button, gpointer user_data);
void on_edit_music_clicked(GtkButton* button, gpointer user_data);
void on_theme_toggled(GtkButton* button, gpointer user_data);

#endif /* VIEW_CALLBACKS_H */
