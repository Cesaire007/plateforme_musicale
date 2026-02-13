
#ifndef ALBUM_VIEW_H
#define ALBUM_VIEW_H

#include <gtk/gtk.h>
#include "view/main_window.h"

void album_view_show(AppContext* ctx);
void album_view_refresh(AppContext* ctx);
GtkWidget* album_view_get_widget(void);

#endif /* ALBUM_VIEW_H */
