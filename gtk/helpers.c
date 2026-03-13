#include <gtk/gtk.h>

void rn_show_error_dialog(GtkWindow *parent, const char *message);
void rn_show_about(GtkWindow *parent);
void rn_set_about_info(const char *name, const char *surname, const char *group, const char *year);
void play_sound(const char *filename);
