#ifndef VISUALIZER_H
#define VISUALIZER_H

#include <gtk/gtk.h>
#include "model/audio_player.h"

GtkWidget* visualizer_new(AudioPlayer* player);
void visualizer_start(GtkWidget* visualizer);
void visualizer_stop(GtkWidget* visualizer);

#endif
