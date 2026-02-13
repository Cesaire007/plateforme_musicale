

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "view/genre_view.h"
#include "model/music_dao.h"

typedef struct {
    char* name;
    int song_count;
    int total_duration;
} GenreInfo;

typedef struct {
    GtkWidget* main_box;
    GtkWidget* genre_list_container;
    GtkWidget* genre_list;
    GtkWidget* songs_container;
    GtkWidget* songs_list;
    GtkWidget* back_button;
    GtkWidget* genre_header;
    GtkWidget* genre_info_label;
    GtkWidget* play_all_button;
    char* current_genre;
    AppContext* ctx;
    
    GenreInfo* genres;
    int genre_count;
} GenreViewData;

static GenreViewData* genre_data = NULL;

static void load_genres(GenreViewData* data);
static void show_genres_list(GenreViewData* data);
static void show_genre_songs(GenreViewData* data, const char* genre_name);
static void free_genres(GenreViewData* data);

/* Icônes pour les genres courants */
static const char* get_genre_icon(const char* genre) {
    if (!genre) return "🎵";
    
    /* Normaliser en minuscules pour la comparaison */
    char lower[64];
    strncpy(lower, genre, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (int i = 0; lower[i]; i++) {
        if (lower[i] >= 'A' && lower[i] <= 'Z') lower[i] += 32;
    }
    
    if (strstr(lower, "rap") || strstr(lower, "hip")) return "🎤";
    if (strstr(lower, "rock")) return "🎸";
    if (strstr(lower, "pop")) return "🎶";
    if (strstr(lower, "jazz")) return "🎷";
    if (strstr(lower, "class")) return "🎻";
    if (strstr(lower, "electro") || strstr(lower, "edm") || strstr(lower, "house")) return "🎧";
    if (strstr(lower, "r&b") || strstr(lower, "rnb") || strstr(lower, "soul")) return "💜";
    if (strstr(lower, "reggae")) return "🌴";
    if (strstr(lower, "metal")) return "🤘";
    if (strstr(lower, "country")) return "🤠";
    if (strstr(lower, "blues")) return "🎹";
    if (strstr(lower, "folk")) return "🪕";
    if (strstr(lower, "latin") || strstr(lower, "salsa")) return "💃";
    if (strstr(lower, "afro") || strstr(lower, "african")) return "🥁";
    
    return "🎵";
}

static int compare_genres(const void* a, const void* b) {
    const GenreInfo* aa = (const GenreInfo*)a;
    const GenreInfo* bb = (const GenreInfo*)b;
    if (!aa->name) return 1;
    if (!bb->name) return -1;
    return strcasecmp(aa->name, bb->name);
}

static void load_genres(GenreViewData* data) {
    free_genres(data);
    
    if (!data->ctx || !data->ctx->controller) return;
    
    int count = 0;
    GenreStat* stats = app_controller_get_genre_stats(data->ctx->controller, &count);
    
    if (!stats) return;
    
    data->genres = malloc(count * sizeof(GenreInfo));
    data->genre_count = count;
    
    for (int i = 0; i < count; i++) {
        data->genres[i].name = strdup(stats[i].name);
        data->genres[i].song_count = stats[i].song_count;
        data->genres[i].total_duration = stats[i].total_duration;
    }
    
    music_dao_free_genre_stats(stats, count);
    
    qsort(data->genres, data->genre_count, sizeof(GenreInfo), compare_genres);
}

static void free_genres(GenreViewData* data) {
    if (data->genres) {
        for (int i = 0; i < data->genre_count; i++) {
            free(data->genres[i].name);
        }
        free(data->genres);
        data->genres = NULL;
        data->genre_count = 0;
    }
}

static void on_genre_selected(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    GenreViewData* data = (GenreViewData*)user_data;
    if (!row) return;
    
    const char* name = g_object_get_data(G_OBJECT(row), "genre-name");
    if (name) {
        show_genre_songs(data, name);
    }
}

static void on_back_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    show_genres_list((GenreViewData*)user_data);
}

static void on_song_activated(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    GenreViewData* data = (GenreViewData*)user_data;
    if (!row) return;
    
    int id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "music-id"));
    if (id > 0 && app_controller_play_music(data->ctx->controller, id)) {
        Music* m = audio_player_get_current_music(data->ctx->controller->player);
        main_window_update_player_info(data->ctx, m);
        main_window_update_play_state(data->ctx, PLAYER_STATE_PLAYING);
    }
}

static void on_play_all_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    GenreViewData* data = (GenreViewData*)user_data;
    
    if (!data->current_genre || !data->ctx->controller->catalog) return;
    
    Catalog* catalog = data->ctx->controller->catalog;
    
    for (int i = 0; i < catalog->count; i++) {
        Music* m = catalog->musics[i];
        const char* genre = m->genre ? m->genre : "Genre inconnu";
        
        if (strcasecmp(genre, data->current_genre) == 0) {
            if (app_controller_play_music(data->ctx->controller, m->id)) {
                main_window_update_player_info(data->ctx, m);
                main_window_update_play_state(data->ctx, PLAYER_STATE_PLAYING);
                main_window_set_status(data->ctx, "▶ Lecture du genre");
            }
            break;
        }
    }
}

static GtkWidget* create_genre_row(GenreInfo* genre) {
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_start(box, 15);
    gtk_widget_set_margin_end(box, 15);
    gtk_widget_set_margin_top(box, 10);
    gtk_widget_set_margin_bottom(box, 10);
    
    /* Icône dossier pour le genre */
    GtkWidget* icon = gtk_image_new_from_icon_name("folder-music");
    gtk_image_set_icon_size(GTK_IMAGE(icon), GTK_ICON_SIZE_LARGE);
    gtk_widget_set_size_request(icon, 48, 48);
    gtk_box_append(GTK_BOX(box), icon);
    
    /* Info */
    GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(info_box, TRUE);
    
    GtkWidget* name = gtk_label_new(genre->name);
    gtk_widget_set_halign(name, GTK_ALIGN_START);
    PangoAttrList* name_attrs = pango_attr_list_new();
    pango_attr_list_insert(name_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(name_attrs, pango_attr_scale_new(1.1));
    gtk_label_set_attributes(GTK_LABEL(name), name_attrs);
    pango_attr_list_unref(name_attrs);
    gtk_box_append(GTK_BOX(info_box), name);
    
    char info_str[64];
    int mins = genre->total_duration / 60;
    snprintf(info_str, sizeof(info_str), "%d titre%s • %d min",
             genre->song_count, genre->song_count > 1 ? "s" : "", mins);
    GtkWidget* info = gtk_label_new(info_str);
    gtk_widget_set_halign(info, GTK_ALIGN_START);
    gtk_widget_add_css_class(info, "dim-label");
    gtk_box_append(GTK_BOX(info_box), info);
    
    gtk_box_append(GTK_BOX(box), info_box);
    
    GtkWidget* arrow = gtk_image_new_from_icon_name("go-next-symbolic");
    gtk_widget_set_size_request(arrow, 20, 20);
    gtk_widget_add_css_class(arrow, "dim-label");
    gtk_box_append(GTK_BOX(box), arrow);
    
    return box;
}

static void show_genres_list(GenreViewData* data) {
    gtk_widget_set_visible(data->genre_list_container, TRUE);
    gtk_widget_set_visible(data->songs_container, FALSE);
    
    load_genres(data);
    
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->genre_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->genre_list), child);
    }
    
    /* Filtrer selon le terme de recherche si présent */
    const char* search_term = data->ctx->controller->search_term;
    int filtered_count = data->genre_count;
    
    if (data->genre_count == 0) {
        GtkWidget* empty = gtk_label_new("Aucun genre dans le catalogue.\nImportez des musiques pour voir vos genres.");
        gtk_widget_set_margin_top(empty, 50);
        gtk_widget_add_css_class(empty, "dim-label");
        gtk_label_set_justify(GTK_LABEL(empty), GTK_JUSTIFY_CENTER);
        
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), empty);
        gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_list_box_append(GTK_LIST_BOX(data->genre_list), row);
    } else {
        for (int i = 0; i < data->genre_count; i++) {
            /* Filtrer si recherche active */
            if (search_term && strlen(search_term) > 0) {
                if (data->genres[i].name && strcasestr(data->genres[i].name, search_term) == NULL) {
                    filtered_count--;
                    continue;
                }
            }
            
            GtkWidget* row = gtk_list_box_row_new();
            gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), create_genre_row(&data->genres[i]));
            g_object_set_data_full(G_OBJECT(row), "genre-name", 
                                   g_strdup(data->genres[i].name), g_free);
            gtk_list_box_append(GTK_LIST_BOX(data->genre_list), row);
        }
    }
    
    char status[128];
    if (search_term && strlen(search_term) > 0) {
        snprintf(status, sizeof(status), "🔍 %d genre%s trouvé%s pour '%s'", 
                 filtered_count, filtered_count > 1 ? "s" : "",
                 filtered_count > 1 ? "s" : "", search_term);
    } else {
        snprintf(status, sizeof(status), "🎵 %d genre%s", 
                 data->genre_count, data->genre_count > 1 ? "s" : "");
    }
    main_window_set_status(data->ctx, status);
}

static void show_genre_songs(GenreViewData* data, const char* genre_name) {
    if (data->current_genre) g_free(data->current_genre);
    data->current_genre = g_strdup(genre_name);
    
    gtk_widget_set_visible(data->genre_list_container, FALSE);
    gtk_widget_set_visible(data->songs_container, TRUE);
    
    char header[256];
    snprintf(header, sizeof(header), "%s", genre_name);
    gtk_label_set_text(GTK_LABEL(data->genre_header), header);
    
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->songs_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->songs_list), child);
    }
    
    Catalog* catalog = app_controller_get_musics_by_genre(data->ctx->controller, genre_name);
    
    if (catalog) {
        int count = 0;
        int total_duration = 0;
        
        for (int i = 0; i < catalog->count; i++) {
            Music* m = catalog->musics[i];
            
            count++;
            total_duration += m->duration;
            
            GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
            gtk_widget_set_margin_start(box, 15);
            gtk_widget_set_margin_end(box, 15);
            gtk_widget_set_margin_top(box, 10);
            gtk_widget_set_margin_bottom(box, 10);
            
            char num[8];
            snprintf(num, sizeof(num), "%d", count);
            GtkWidget* num_label = gtk_label_new(num);
            gtk_widget_set_size_request(num_label, 30, -1);
            gtk_widget_add_css_class(num_label, "dim-label");
            gtk_box_append(GTK_BOX(box), num_label);
            
            GtkWidget* icon = gtk_image_new_from_icon_name("audio-x-generic");
            gtk_widget_set_size_request(icon, 20, 20);
            gtk_box_append(GTK_BOX(box), icon);
            
            GtkWidget* song_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
            gtk_widget_set_hexpand(song_info, TRUE);
            
            GtkWidget* title = gtk_label_new(m->title ? m->title : "Sans titre");
            gtk_widget_set_halign(title, GTK_ALIGN_START);
            gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
            PangoAttrList* t_attrs = pango_attr_list_new();
            pango_attr_list_insert(t_attrs, pango_attr_weight_new(PANGO_WEIGHT_MEDIUM));
            gtk_label_set_attributes(GTK_LABEL(title), t_attrs);
            pango_attr_list_unref(t_attrs);
            gtk_box_append(GTK_BOX(song_info), title);
            
            char artist_album[128];
            snprintf(artist_album, sizeof(artist_album), "%s • %s",
                     m->artist ? m->artist : "Artiste inconnu",
                     m->album ? m->album : "Album inconnu");
            GtkWidget* sub = gtk_label_new(artist_album);
            gtk_widget_set_halign(sub, GTK_ALIGN_START);
            gtk_widget_add_css_class(sub, "dim-label");
            gtk_label_set_ellipsize(GTK_LABEL(sub), PANGO_ELLIPSIZE_END);
            gtk_box_append(GTK_BOX(song_info), sub);
            
            gtk_box_append(GTK_BOX(box), song_info);
            
            char dur[16];
            music_format_duration(m->duration, dur, sizeof(dur));
            GtkWidget* duration = gtk_label_new(dur);
            gtk_widget_add_css_class(duration, "dim-label");
            gtk_box_append(GTK_BOX(box), duration);
            
            GtkWidget* row = gtk_list_box_row_new();
            gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);
            g_object_set_data(G_OBJECT(row), "music-id", GINT_TO_POINTER(m->id));
            gtk_list_box_append(GTK_LIST_BOX(data->songs_list), row);
        }
        
        char info[128];
        int mins = total_duration / 60;
        snprintf(info, sizeof(info), "%d titre%s • %d min", count, count > 1 ? "s" : "", mins);
        gtk_label_set_text(GTK_LABEL(data->genre_info_label), info);
        
        catalog_free(catalog);
    } else {
        gtk_label_set_text(GTK_LABEL(data->genre_info_label), "0 titre");
    }
}

void genre_view_show(AppContext* ctx) {
    if (genre_data && genre_data->main_box) {
        genre_data->ctx = ctx;
        show_genres_list(genre_data);
        return;
    }
    
    genre_data = g_malloc0(sizeof(GenreViewData));
    genre_data->ctx = ctx;
    genre_data->main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    
    /* Liste des genres */
    genre_data->genre_list_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(genre_data->genre_list_container, TRUE);
    
    GtkWidget* header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(header, 20);
    gtk_widget_set_margin_end(header, 20);
    gtk_widget_set_margin_top(header, 20);
    gtk_widget_set_margin_bottom(header, 15);
    
    GtkWidget* title_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget* title_icon = gtk_image_new_from_icon_name("emblem-music-symbolic");
    gtk_image_set_icon_size(GTK_IMAGE(title_icon), GTK_ICON_SIZE_LARGE);
    gtk_box_append(GTK_BOX(title_box), title_icon);
    
    GtkWidget* title = gtk_label_new("Genres");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    PangoAttrList* attrs = pango_attr_list_new();
    pango_attr_list_insert(attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(attrs, pango_attr_scale_new(1.8));
    gtk_label_set_attributes(GTK_LABEL(title), attrs);
    pango_attr_list_unref(attrs);
    gtk_box_append(GTK_BOX(title_box), title);
    gtk_box_append(GTK_BOX(header), title_box);
    
    GtkWidget* subtitle = gtk_label_new("Parcourez votre musique par genre");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);
    gtk_widget_add_css_class(subtitle, "dim-label");
    gtk_box_append(GTK_BOX(header), subtitle);
    
    gtk_box_append(GTK_BOX(genre_data->genre_list_container), header);
    gtk_box_append(GTK_BOX(genre_data->genre_list_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    
    genre_data->genre_list = gtk_list_box_new();
    g_signal_connect(genre_data->genre_list, "row-activated", G_CALLBACK(on_genre_selected), genre_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), genre_data->genre_list);
    gtk_box_append(GTK_BOX(genre_data->genre_list_container), scrolled);
    gtk_box_append(GTK_BOX(genre_data->main_box), genre_data->genre_list_container);
    
    /* Vue chansons */
    genre_data->songs_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_visible(genre_data->songs_container, FALSE);
    gtk_widget_set_vexpand(genre_data->songs_container, TRUE);
    
    GtkWidget* songs_header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_start(songs_header, 20);
    gtk_widget_set_margin_end(songs_header, 20);
    gtk_widget_set_margin_top(songs_header, 15);
    gtk_widget_set_margin_bottom(songs_header, 15);
    
    genre_data->back_button = gtk_button_new_with_label("⬅ Retour");
    gtk_widget_add_css_class(genre_data->back_button, "secondary-button");
    g_signal_connect(genre_data->back_button, "clicked", G_CALLBACK(on_back_clicked), genre_data);
    gtk_box_append(GTK_BOX(songs_header), genre_data->back_button);
    
    GtkWidget* header_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(header_info, TRUE);
    
    genre_data->genre_header = gtk_label_new("");
    gtk_widget_set_halign(genre_data->genre_header, GTK_ALIGN_START);
    PangoAttrList* h_attrs = pango_attr_list_new();
    pango_attr_list_insert(h_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(h_attrs, pango_attr_scale_new(1.4));
    gtk_label_set_attributes(GTK_LABEL(genre_data->genre_header), h_attrs);
    pango_attr_list_unref(h_attrs);
    gtk_box_append(GTK_BOX(header_info), genre_data->genre_header);
    
    genre_data->genre_info_label = gtk_label_new("");
    gtk_widget_set_halign(genre_data->genre_info_label, GTK_ALIGN_START);
    gtk_widget_add_css_class(genre_data->genre_info_label, "dim-label");
    gtk_box_append(GTK_BOX(header_info), genre_data->genre_info_label);
    
    gtk_box_append(GTK_BOX(songs_header), header_info);
    
    genre_data->play_all_button = gtk_button_new_with_label("▶ Tout lire");
    gtk_widget_add_css_class(genre_data->play_all_button, "spotify-button");
    g_signal_connect(genre_data->play_all_button, "clicked", G_CALLBACK(on_play_all_clicked), genre_data);
    gtk_box_append(GTK_BOX(songs_header), genre_data->play_all_button);
    
    gtk_box_append(GTK_BOX(genre_data->songs_container), songs_header);
    gtk_box_append(GTK_BOX(genre_data->songs_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* songs_scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(songs_scrolled, TRUE);
    
    genre_data->songs_list = gtk_list_box_new();
    g_signal_connect(genre_data->songs_list, "row-activated", G_CALLBACK(on_song_activated), genre_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(songs_scrolled), genre_data->songs_list);
    gtk_box_append(GTK_BOX(genre_data->songs_container), songs_scrolled);
    gtk_box_append(GTK_BOX(genre_data->main_box), genre_data->songs_container);
    
    show_genres_list(genre_data);
}

void genre_view_refresh(AppContext* ctx) {
    if (genre_data) {
        genre_data->ctx = ctx;
        if (gtk_widget_get_visible(genre_data->genre_list_container)) {
            show_genres_list(genre_data);
        }
    }
}

GtkWidget* genre_view_get_widget(void) {
    return genre_data ? genre_data->main_box : NULL;
}
