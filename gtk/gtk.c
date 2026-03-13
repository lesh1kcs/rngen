#include <gtk/gtk.h>
#include "gtk/gtkshortcut.h"
#include "helpers.c"
#include <string.h>
#include <stdlib.h>

static char rn_about_name[128]    = "Name: Oleksii";
static char rn_about_surname[128] = "Surname: Kosenko";
static char rn_about_group[128]   = "Group: BSD-21";
static char rn_about_year[32]     = "Year: 2026";

static void
rn_safe_copy(char *dst, size_t dst_size, const char *src)
{
    if (!dst || dst_size == 0)
        return;
    if (src) {
        strncpy(dst, src, dst_size - 1);
        dst[dst_size - 1] = '\0';
    } else {
        dst[0] = '\0';
    }
}

void
rn_set_about_info(const char *name, const char *surname, const char *group, const char *year)
{
    if (name)    rn_safe_copy(rn_about_name,    sizeof(rn_about_name),    name);
    if (surname) rn_safe_copy(rn_about_surname, sizeof(rn_about_surname), surname);
    if (group)   rn_safe_copy(rn_about_group,   sizeof(rn_about_group),   group);
    if (year)    rn_safe_copy(rn_about_year,    sizeof(rn_about_year),    year);
}

void
rn_show_error_dialog(GtkWindow *parent, const char *message)
{
    GtkWidget *dialog;
    GtkWidget *vbox;
    GtkWidget *label;
    GtkWidget *btn;

    dialog = gtk_window_new();
    if (parent)
        gtk_window_set_transient_for(GTK_WINDOW(dialog), parent);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_title(GTK_WINDOW(dialog), "Error");
    gtk_window_set_default_size(GTK_WINDOW(dialog), 360, 120);

    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start(vbox, 12);
    gtk_widget_set_margin_end(vbox, 12);
    gtk_widget_set_margin_top(vbox, 12);
    gtk_widget_set_margin_bottom(vbox, 12);
    gtk_window_set_child(GTK_WINDOW(dialog), vbox);

    label = gtk_label_new(message ? message : "An error occurred.");
    gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
    gtk_label_set_wrap(GTK_LABEL(label), TRUE);
    gtk_box_append(GTK_BOX(vbox), label);

    btn = gtk_button_new_with_label("OK");
    g_signal_connect_swapped(btn, "clicked", G_CALLBACK(gtk_window_destroy), dialog);
    gtk_box_append(GTK_BOX(vbox), btn);

    gtk_window_present(GTK_WINDOW(dialog));
}

void
rn_show_about(GtkWindow *parent)
{
    GtkWidget *dialog;
    GtkWidget *hbox;
    GtkWidget *vbox;
    GtkWidget *picture;
    GtkWidget *lbl_name, *lbl_surname, *lbl_group, *lbl_year;
    GtkWidget *btn_close;
    const char *img_path = "gtk/potuzhnyiarni.jpg";

    play_sound("gtk/copyright-sound.wav");

    dialog = gtk_window_new();
    if (parent)
        gtk_window_set_transient_for(GTK_WINDOW(dialog), parent);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_title(GTK_WINDOW(dialog), "About / Copyright");
    gtk_window_set_default_size(GTK_WINDOW(dialog), 420, 220);

    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_start(hbox, 12);
    gtk_widget_set_margin_end(hbox, 12);
    gtk_widget_set_margin_top(hbox, 12);
    gtk_widget_set_margin_bottom(hbox, 12);
    gtk_window_set_child(GTK_WINDOW(dialog), hbox);

    if (g_file_test(img_path, G_FILE_TEST_EXISTS)) {
        picture = gtk_picture_new_for_filename(img_path);
        gtk_widget_set_hexpand(picture, FALSE);
        gtk_widget_set_vexpand(picture, FALSE);
        gtk_widget_set_size_request(picture, 160, 160);
    } else {
        picture = gtk_label_new("No image");
        gtk_widget_set_size_request(picture, 160, 160);
        gtk_widget_set_halign(picture, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(picture, GTK_ALIGN_CENTER);
    }
    gtk_box_append(GTK_BOX(hbox), picture);


    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_set_homogeneous(GTK_BOX(hbox), FALSE);
    gtk_box_append(GTK_BOX(hbox), vbox);

    lbl_name    = gtk_label_new(rn_about_name);
    lbl_surname = gtk_label_new(rn_about_surname);
    lbl_group   = gtk_label_new(rn_about_group);
    lbl_year    = gtk_label_new(rn_about_year);

    gtk_widget_set_halign(lbl_name, GTK_ALIGN_START);
    gtk_widget_set_halign(lbl_surname, GTK_ALIGN_START);
    gtk_widget_set_halign(lbl_group, GTK_ALIGN_START);
    gtk_widget_set_halign(lbl_year, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(vbox), lbl_name);
    gtk_box_append(GTK_BOX(vbox), lbl_surname);
    gtk_box_append(GTK_BOX(vbox), lbl_group);
    gtk_box_append(GTK_BOX(vbox), lbl_year);

    btn_close = gtk_button_new_with_label("Close");
    g_signal_connect_swapped(btn_close, "clicked", G_CALLBACK(gtk_window_destroy), dialog);
    gtk_box_append(GTK_BOX(vbox), btn_close);

    gtk_window_present(GTK_WINDOW(dialog));
}
