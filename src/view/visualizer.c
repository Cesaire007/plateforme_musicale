#include "view/visualizer.h"
GtkWidget* visualizer_new(AudioPlayer* player) { (void)player; return gtk_label_new("Visualizer"); }
void visualizer_start(GtkWidget* visualizer) { (void)visualizer; }
void visualizer_stop(GtkWidget* visualizer) { (void)visualizer; }
