#include <gtk/gtk.h>
#include "gdk/gdk.h"
#include "glib-object.h"
#include "gtk/gtkcssprovider.h"
#include "gtk/helpers.c"
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <stdlib.h>
#include <canberra.h>

static uint64_t rng_state;

static void rng_seed_init(void) {
    uint64_t t = (uint64_t)time(NULL);
    rng_state = t ? t : 1ULL;
    for (int i = 0; i < 8; ++i) {
        uint64_t x = rng_state;
        x ^= x >> 12;
        x ^= x << 25;
        x ^= x >> 27;
        rng_state = x * 2685821657736338717ULL;
    }
}

static uint64_t xorshift64star(void) {
    uint64_t x = rng_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng_state = x;
    return x * 2685821657736338717ULL;
}

static uint64_t rng_range(uint64_t low, uint64_t high) {
    if (high < low) { uint64_t t = low; low = high; high = t; }
    uint64_t range = high - low + 1;
    if (range == 0) return xorshift64star();
    uint64_t limit = UINT64_MAX - (UINT64_MAX % range);
    uint64_t r;
    do { r = xorshift64star(); } while (r >= limit);
    return low + (r % range);
}

static gboolean validate_nonneg_int(const char *s) {
    if (!s || s[0] == '\0') return FALSE;
    for (const char *p = s; *p; ++p)
        if (!g_ascii_isdigit(*p)) return FALSE;
    return TRUE;
}

typedef struct {
    GtkEntry    *entry_lower;
    GtkEntry    *entry_upper;
    GtkEntry    *entry_amount;
    GtkTextView *text_view;
    GtkWindow   *main_window;
} AppWidgets;

static gchar *entry_get(GtkEntry *e) {
    gchar *s = NULL;
    g_object_get(G_OBJECT(e), "text", &s, NULL);
    return s ? s : g_strdup("");
}

static void entry_clear(GtkEntry *e) {
    g_object_set(G_OBJECT(e), "text", "", NULL);
}

void play_sound(const char *filename) {
    static ca_context *ctx = NULL;
    if (!ctx) {
        ca_context_create(&ctx);
    }
    ca_context_play(ctx, 0,
        CA_PROP_MEDIA_FILENAME, filename, NULL);
}

static void on_app_startup(GApplication *app, gpointer user_data) {
    (void)app; (void)user_data;
    play_sound("gtk/starting-theme.wav");
}

static void on_app_shutdown(GApplication *app, gpointer user_data) {
    (void)app; (void)user_data;
    play_sound("gtk/hasta-la-vista.wav");
    g_usleep(2500000);
}

static void show_error_image(GtkWindow *parent, const char *resource_path)
{   GtkWidget *dialog = gtk_window_new();
    gtk_window_set_transient_for(GTK_WINDOW(dialog), parent);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_title(GTK_WINDOW(dialog), "Error");
    gtk_window_set_default_size(GTK_WINDOW(dialog), 480, 360);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(vbox, 12);
    gtk_widget_set_margin_end(vbox, 12);
    gtk_widget_set_margin_top(vbox, 12);
    gtk_widget_set_margin_bottom(vbox, 12);
    gtk_window_set_child(GTK_WINDOW(dialog), vbox);

    GtkWidget *picture = gtk_picture_new_for_resource(resource_path);
    gtk_widget_set_hexpand(picture, TRUE);
    gtk_widget_set_vexpand(picture, TRUE);
    gtk_box_append(GTK_BOX(vbox), picture);

    GtkWidget *close_btn = gtk_button_new_with_label("Close");
    g_signal_connect_swapped(close_btn, "clicked", G_CALLBACK(gtk_window_destroy), dialog);
    gtk_box_append(GTK_BOX(vbox), close_btn);

    gtk_window_present(GTK_WINDOW(dialog));
}


static void on_generate_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppWidgets *w = (AppWidgets *)user_data;
    gchar *s_lower  = entry_get(w->entry_lower);
    gchar *s_upper  = entry_get(w->entry_upper);
    gchar *s_amount = entry_get(w->entry_amount);

    /* Validate */
    if (!validate_nonneg_int(s_lower)) {
        play_sound("gtk/wrongsound.wav");
        show_error_image(GTK_WINDOW(w->main_window), "/oleksii/potuzhnyi/rngen/gtk/arnoldSTOP.png");
        goto cleanup;
    }
    if (!validate_nonneg_int(s_upper)) {
        play_sound("gtk/wrongsound.wav");
        show_error_image(GTK_WINDOW(w->main_window), "/oleksii/potuzhnyi/rngen/gtk/arnoldSTOP.png");
        goto cleanup;
    }
    if (!validate_nonneg_int(s_amount)) {
        play_sound("gtk/wrongsound.wav");
        show_error_image(GTK_WINDOW(w->main_window), "/oleksii/potuzhnyi/rngen/gtk/arnoldSTOP.png");
        goto cleanup;
    }

    errno = 0;
    uint64_t lower  = strtoull(s_lower,  NULL, 10);
    uint64_t upper  = strtoull(s_upper,  NULL, 10);
    uint64_t amount = strtoull(s_amount, NULL, 10);

    if (errno != 0) {
        rn_show_error_dialog(w->main_window, "Failed to parse numeric input.");
        goto cleanup;
    }

    if (lower > upper) {
        show_error_image(GTK_WINDOW(w->main_window), "/oleksii/potuzhnyi/rngen/gtk/arnoldSTOP.png");
        goto cleanup;
    }

    {
        const uint64_t ABS_MAX = 1000000ULL;
        if (lower > ABS_MAX || upper > ABS_MAX) {
            rn_show_error_dialog(w->main_window,
                "Limits must be between 0 and 1,000,000.");
            goto cleanup;
        }
        if (amount == 0) {
            rn_show_error_dialog(w->main_window, "Amount must be at least 1.");
            goto cleanup;
        }
        if (amount > 1000000ULL) {
            rn_show_error_dialog(w->main_window,
                "Amount too large. Choose amount <= 1,000,000.");
            goto cleanup;
        }
        if (lower > upper) { uint64_t t = lower; lower = upper; upper = t; }
    }

    {
        GtkTextBuffer *buf = gtk_text_view_get_buffer(w->text_view);
        GtkTextIter    end;
        gtk_text_buffer_get_end_iter(buf, &end);

        GString *out = g_string_sized_new(amount * 8);
        for (uint64_t i = 0; i < amount; ++i) {
            g_string_append_printf(out, "%llu", (unsigned long long)rng_range(lower, upper));
            if (i + 1 < amount)        g_string_append_c(out, ' ');
            if ((i + 1) % 10 == 0)     g_string_append_c(out, '\n');
        }
        gtk_text_buffer_insert(buf, &end, out->str, -1);
        g_string_free(out, TRUE);
    }

    play_sound("gtk/tada-meme.wav");

cleanup:
    g_free(s_lower);
    g_free(s_upper);
    g_free(s_amount);
}

static void on_clear_inputs_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppWidgets *w = (AppWidgets *)user_data;
    entry_clear(w->entry_lower);
    entry_clear(w->entry_upper);
    entry_clear(w->entry_amount);
    play_sound("gtk/you-are-terminated-louder.wav");
}

static void on_clear_output_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(user_data));
    gtk_text_buffer_set_text(buf, "", -1);
    play_sound("gtk/you-are-terminated-louder.wav");
}

static void on_clear_all_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppWidgets *w = (AppWidgets *)user_data;
    entry_clear(w->entry_lower);
    entry_clear(w->entry_upper);
    entry_clear(w->entry_amount);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(w->text_view), "", -1);
    play_sound("gtk/you-are-terminated-louder.wav");
}

static void on_copy_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(user_data));
    GtkTextIter start, end;
    gtk_text_buffer_get_start_iter(buf, &start);
    gtk_text_buffer_get_end_iter(buf,  &end);
    gchar *text = gtk_text_buffer_get_text(buf, &start, &end, FALSE);
    if (!text || text[0] == '\0') { g_free(text); return; }
    GdkDisplay   *display   = gdk_display_get_default();
    GdkClipboard *clipboard = display ? gdk_display_get_clipboard(display) : NULL;
    if (clipboard) gdk_clipboard_set_text(clipboard, text);
    g_free(text);
    play_sound("gtk/clipboard.wav");
}

static void on_entry_insert_text(GtkEditable *editable,
                                  const char *text, int length,
                                  int *position, gpointer user_data) {
    (void)position; (void)user_data;
    for (int i = 0; i < length; ++i) {
        if (!g_ascii_isdigit(text[i])) {
            g_signal_stop_emission_by_name(editable, "insert-text");
            return;
        }
    }
}

static void activate(GtkApplication *app, gpointer user_data) {
    (void)user_data;
    rng_seed_init();

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "RNGen - Random Number Generator");
    gtk_window_set_default_size(GTK_WINDOW(window), 700, 520);
    gtk_widget_set_name(GTK_WIDGET(window), "main-window");

    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_name(GTK_WIDGET(main_box), "main-content");

    GtkCssProvider *css_provider = gtk_css_provider_new();
    const char *css_path = "/oleksii/potuzhnyi/rngen/gtk/style.css";
    gtk_css_provider_load_from_resource(css_provider, css_path);
    GdkDisplay *display = gdk_display_get_default();
    if (display && css_provider) {
        gtk_style_context_add_provider_for_display(display,
            GTK_STYLE_PROVIDER(css_provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }
    g_object_unref(css_provider);

    gtk_widget_set_margin_start(main_box,  12);
    gtk_widget_set_margin_end(main_box,    12);
    gtk_widget_set_margin_top(main_box,    12);
    gtk_widget_set_margin_bottom(main_box, 12);
    gtk_window_set_child(GTK_WINDOW(window), main_box);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid),    6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_box_append(GTK_BOX(main_box), grid);

    GtkWidget *lbl_lower = gtk_label_new("Lower (>= 0):");
    gtk_widget_set_halign(lbl_lower, GTK_ALIGN_END);
    GtkWidget *entry_lower = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_lower), "0");
    gtk_grid_attach(GTK_GRID(grid), lbl_lower,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_lower, 1, 0, 1, 1);

    GtkWidget *lbl_upper = gtk_label_new("Upper (<= 1,000,000):");
    gtk_widget_set_halign(lbl_upper, GTK_ALIGN_END);
    GtkWidget *entry_upper = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_upper), "1000000");
    gtk_grid_attach(GTK_GRID(grid), lbl_upper,   2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_upper, 3, 0, 1, 1);

    GtkWidget *lbl_amount = gtk_label_new("Amount:");
    gtk_widget_set_halign(lbl_amount, GTK_ALIGN_END);
    GtkWidget *entry_amount = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_amount), "10");
    gtk_grid_attach(GTK_GRID(grid), lbl_amount,   0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_amount, 1, 1, 1, 1);

    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(main_box), btn_box);

    GtkWidget *btn_generate     = gtk_button_new_with_label("Generate Sequence");
    GtkWidget *btn_copy         = gtk_button_new_with_label("Copy to Clipboard");
    GtkWidget *btn_clear_inputs = gtk_button_new_with_label("Clear Inputs");
    GtkWidget *btn_clear_output = gtk_button_new_with_label("Clear Output");
    GtkWidget *btn_clear_all    = gtk_button_new_with_label("Clear All");
    GtkWidget *btn_copyright    = gtk_button_new_with_label("Copyright");

    gtk_box_append(GTK_BOX(btn_box), btn_generate);
    gtk_box_append(GTK_BOX(btn_box), btn_copy);
    gtk_box_append(GTK_BOX(btn_box), btn_clear_inputs);
    gtk_box_append(GTK_BOX(btn_box), btn_clear_output);
    gtk_box_append(GTK_BOX(btn_box), btn_clear_all);
    gtk_box_append(GTK_BOX(btn_box), btn_copyright);

    GtkWidget *frame = gtk_frame_new("Output");
    gtk_widget_set_vexpand(frame, TRUE);
    gtk_box_append(GTK_BOX(main_box), frame);
    gtk_widget_set_name(GTK_WIDGET(frame), "frame-view");

    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scrolled), 220);
    gtk_frame_set_child(GTK_FRAME(frame), scrolled);

    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_widget_set_name(GTK_WIDGET(text_view), "output-view");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), text_view);

    AppWidgets *w = g_new0(AppWidgets, 1);
    w->entry_lower  = GTK_ENTRY(entry_lower);
    w->entry_upper  = GTK_ENTRY(entry_upper);
    w->entry_amount = GTK_ENTRY(entry_amount);
    w->text_view    = GTK_TEXT_VIEW(text_view);
    w->main_window  = GTK_WINDOW(window);

    g_signal_connect(btn_generate,     "clicked", G_CALLBACK(on_generate_clicked),     w);
    g_signal_connect(btn_copy,         "clicked", G_CALLBACK(on_copy_clicked),         text_view);
    g_signal_connect(btn_clear_inputs, "clicked", G_CALLBACK(on_clear_inputs_clicked), w);
    g_signal_connect(btn_clear_output, "clicked", G_CALLBACK(on_clear_output_clicked), text_view);
    g_signal_connect(btn_clear_all,    "clicked", G_CALLBACK(on_clear_all_clicked),    w);
    g_signal_connect_swapped(btn_copyright, "clicked", G_CALLBACK(rn_show_about),      window);

    g_signal_connect(entry_lower,  "insert-text", G_CALLBACK(on_entry_insert_text), NULL);
    g_signal_connect(entry_upper,  "insert-text", G_CALLBACK(on_entry_insert_text), NULL);
    g_signal_connect(entry_amount, "insert-text", G_CALLBACK(on_entry_insert_text), NULL);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("sigma.kosenko.rngen",
                                              G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "startup", G_CALLBACK(on_app_startup), NULL);
    g_signal_connect(app, "activate",  G_CALLBACK(activate),        NULL);
    g_signal_connect(app, "shutdown",  G_CALLBACK(on_app_shutdown), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
