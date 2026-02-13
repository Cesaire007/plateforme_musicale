#ifndef EDIT_DIALOG_H
#define EDIT_DIALOG_H

#include <gtk/gtk.h>
#include "model/music.h"

/* Callback appelé quand l'édition est validée */
typedef void (*OnEditCallback)(Music* music, void* user_data);

/* Affiche le dialogue d'édition */
void show_edit_music_dialog(GtkWindow* parent, Music* music, OnEditCallback callback, void* user_data);

#endif
