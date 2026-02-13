#ifndef PLAYLIST_VIEW_H
#define PLAYLIST_VIEW_H

#include "view/main_window.h"

void playlist_view_show(AppContext* ctx);
GtkWidget* playlist_view_create_dialog(AppContext* ctx);
void playlist_view_refresh(AppContext* ctx);
GtkWidget* playlist_view_get_widget(void);

#endif
