
#ifndef ARTIST_VIEW_H
#define ARTIST_VIEW_H

#include <gtk/gtk.h>
#include "view/main_window.h"

void artist_view_show(AppContext* ctx);
void artist_view_refresh(AppContext* ctx);
GtkWidget* artist_view_get_widget(void);

#endif 
