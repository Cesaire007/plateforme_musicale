
#ifndef GENRE_VIEW_H
#define GENRE_VIEW_H

#include <gtk/gtk.h>
#include "view/main_window.h"

void genre_view_show(AppContext* ctx);
void genre_view_refresh(AppContext* ctx);
GtkWidget* genre_view_get_widget(void);

#endif /* GENRE_VIEW_H */
