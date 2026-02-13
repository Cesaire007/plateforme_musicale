#ifndef KARAOKE_VIEW_H
#define KARAOKE_VIEW_H

#include "view/main_window.h"

void karaoke_view_show(AppContext* ctx);
void karaoke_view_refresh(AppContext* ctx);
GtkWidget* karaoke_view_get_widget(void);

#endif
