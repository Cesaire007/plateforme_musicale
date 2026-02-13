#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "view/artist_view.h"
#include "model/music_dao.h"

typedef struct {
    char* name;
    int track_count;
    int total_duration;
} ArtistInfo;

typedef struct {
    GtkWidget* main_box;
    GtkWidget* artists_grid;
    GtkWidget* songs_container;
    GtkWidget* songs_list;
    GtkWidget* back_button;
    GtkWidget* artist_header;
    GtkWidget* artist_info;
    char* current_artist;
    AppContext* ctx;
} ArtistViewData;

static ArtistViewData* artist_data = NULL;

static void show_artists_grid(ArtistViewData* data);
static void show_artist_songs(ArtistViewData* data, const char* artist_name);

//Callback: clic sur une carte artiste 
static void on_artist_card_clicked(GtkGestureClick* gesture, int n_press, double x, double y, gpointer user_data) {
    (void)gesture; (void)n_press; (void)x; (void)y;
    const char* artist_name = (const char*)user_data;
    if (artist_data && artist_name) {
        show_artist_songs(artist_data, artist_name);
    }
}

//Callback: retour à la grille 
static void on_artist_back_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    ArtistViewData* data = (ArtistViewData*)user_data;
    show_artists_grid(data);
}

//Callback: double-clic sur une chanson 
static void on_artist_song_activated(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    ArtistViewData* data = (ArtistViewData*)user_data;
    if (!row) return;
    
    int music_id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "music-id"));
    if (music_id > 0 && app_controller_play_music(data->ctx->controller, music_id)) {
        Music* m = audio_player_get_current_music(data->ctx->controller->player);
        main_window_update_player_info(data->ctx, m);
        main_window_update_play_state(data->ctx, PLAYER_STATE_PLAYING);
    }
}

//Créer une carte artiste style dossier 
static GtkWidget* create_artist_card(const char* name, int track_count, int duration) {
    GtkWidget* card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_add_css_class(card, "artist-card");
    gtk_widget_set_margin_start(card, 8);
    gtk_widget_set_margin_end(card, 8);
    gtk_widget_set_margin_top(card, 4);
    gtk_widget_set_margin_bottom(card, 4);
    gtk_widget_set_size_request(card, -1, 60);
    
    // Icône dossier
    GtkWidget* folder_icon = gtk_image_new_from_icon_name("folder-music");
    gtk_image_set_icon_size(GTK_IMAGE(folder_icon), GTK_ICON_SIZE_LARGE);
    gtk_widget_set_size_request(folder_icon, 48, 48);
    gtk_box_append(GTK_BOX(card), folder_icon);
    
    // Info box
    GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(info_box, TRUE);
    gtk_widget_set_halign(info_box, GTK_ALIGN_START);
    gtk_widget_set_valign(info_box, GTK_ALIGN_CENTER);
    
    // Nom de l'artiste
    GtkWidget* name_label = gtk_label_new(name ? name : "Inconnu");
    gtk_widget_set_halign(name_label, GTK_ALIGN_START);
    gtk_label_set_ellipsize(GTK_LABEL(name_label), PANGO_ELLIPSIZE_END);
    PangoAttrList* name_attrs = pango_attr_list_new();
    pango_attr_list_insert(name_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(name_attrs, pango_attr_scale_new(1.1));
    gtk_label_set_attributes(GTK_LABEL(name_label), name_attrs);
    pango_attr_list_unref(name_attrs);
    gtk_box_append(GTK_BOX(info_box), name_label);
    
    // Info: nombre de titres
    char info_str[64];
    int mins = duration / 60;
    snprintf(info_str, sizeof(info_str), "%d titre%s • %d min", 
             track_count, track_count > 1 ? "s" : "", mins);
    GtkWidget* info_label = gtk_label_new(info_str);
    gtk_widget_add_css_class(info_label, "dim-label");
    gtk_widget_set_halign(info_label, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(info_box), info_label);
    
    gtk_box_append(GTK_BOX(card), info_box);
    
    // Flèche
    GtkWidget* arrow = gtk_image_new_from_icon_name("go-next-symbolic");
    gtk_widget_set_size_request(arrow, 20, 20);
    gtk_widget_add_css_class(arrow, "dim-label");
    gtk_box_append(GTK_BOX(card), arrow);
    
    // Geste de clic
    GtkGesture* click = gtk_gesture_click_new();
    g_signal_connect(click, "pressed", G_CALLBACK(on_artist_card_clicked), (gpointer)g_strdup(name));
    gtk_widget_add_controller(card, GTK_EVENT_CONTROLLER(click));
    
    return card;
}

// Récupérer la liste des artistes uniques
static ArtistInfo* get_artists_from_catalog(AppContext* ctx, int* count) {
    if (!ctx || !ctx->controller) {
        *count = 0;
        return NULL;
    }
    
    
    ArtistStat* stats = app_controller_get_artist_stats(ctx->controller, count);
    
    if (!stats) return NULL;
    
    ArtistInfo* artists = malloc(sizeof(ArtistInfo) * (*count));
    for (int i = 0; i < *count; i++) {
        artists[i].name = strdup(stats[i].name);
        artists[i].track_count = stats[i].track_count;
        artists[i].total_duration = stats[i].total_duration;
    }
    
    music_dao_free_artist_stats(stats, *count);
    
    return artists;
}

static void free_artists_info(ArtistInfo* artists, int count) {
    for (int i = 0; i < count; i++) {
        free(artists[i].name);
    }
    free(artists);
}

// Afficher la liste des artistes
static void show_artists_grid(ArtistViewData* data) {
    gtk_widget_set_visible(data->artists_grid, TRUE);
    gtk_widget_set_visible(data->songs_container, FALSE);
    
    // Obtenir le listbox
    GtkWidget* listbox = g_object_get_data(G_OBJECT(data->artists_grid), "listbox");
    if (!listbox || !GTK_IS_LIST_BOX(listbox)) {
        // Chercher dans les enfants
        GtkWidget* scrolled = gtk_widget_get_first_child(data->artists_grid);
        while (scrolled && !GTK_IS_SCROLLED_WINDOW(scrolled)) {
            scrolled = gtk_widget_get_next_sibling(scrolled);
        }
        if (scrolled) {
            listbox = gtk_scrolled_window_get_child(GTK_SCROLLED_WINDOW(scrolled));
        }
    }
    
    if (!listbox || !GTK_IS_LIST_BOX(listbox)) return;
    
    // Vider le listbox
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(listbox)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(listbox), child);
    }
    
    // Récupérer les artistes
    int count;
    ArtistInfo* artists = get_artists_from_catalog(data->ctx, &count);
    
    // Filtrer selon le terme de recherche si présent
    const char* search_term = data->ctx->controller->search_term;
    int filtered_count = count;
    
    if (search_term && strlen(search_term) > 0) {
        // Filtrer les artistes
        for (int i = 0; i < count; i++) {
            if (artists[i].name && strcasestr(artists[i].name, search_term) == NULL) {
                // Masquer cet artiste
                free(artists[i].name);
                artists[i].name = NULL;
                filtered_count--;
            }
        }
    }
    
    if (filtered_count == 0) {
        GtkWidget* empty = gtk_label_new(search_term ? 
            "Aucun artiste ne correspond à votre recherche." :
            "Aucun artiste trouvé.\nImportez des musiques pour voir vos artistes.");
        gtk_widget_set_margin_top(empty, 50);
        gtk_widget_add_css_class(empty, "dim-label");
        gtk_label_set_justify(GTK_LABEL(empty), GTK_JUSTIFY_CENTER);
        
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), empty);
        gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_list_box_append(GTK_LIST_BOX(listbox), row);
    } else {
        for (int i = 0; i < count; i++) {
            if (artists[i].name) {  // Ignorer les artistes filtrés
                GtkWidget* card = create_artist_card(artists[i].name, 
                                                      artists[i].track_count,
                                                      artists[i].total_duration);
                GtkWidget* row = gtk_list_box_row_new();
                gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), card);
                g_object_set_data_full(G_OBJECT(row), "artist-name", 
                                      g_strdup(artists[i].name), g_free);
                gtk_list_box_append(GTK_LIST_BOX(listbox), row);
            }
        }
        free_artists_info(artists, count);
    }
    
    char status[128];
    if (search_term) {
        snprintf(status, sizeof(status), "🔍 %d artiste%s trouvé%s pour '%s'", 
                 filtered_count, filtered_count > 1 ? "s" : "",
                 filtered_count > 1 ? "s" : "", search_term);
    } else {
        snprintf(status, sizeof(status), "👤 %d artiste%s", count, count > 1 ? "s" : "");
    }
    main_window_set_status(data->ctx, status);
}

// Afficher les chansons d'un artiste
static void show_artist_songs(ArtistViewData* data, const char* artist_name) {
    if (data->current_artist) g_free(data->current_artist);
    data->current_artist = g_strdup(artist_name);
    
    gtk_widget_set_visible(data->artists_grid, FALSE);
    gtk_widget_set_visible(data->songs_container, TRUE);
    
    // Mettre à jour le header
    char header[256];
    snprintf(header, sizeof(header), "👤 %s", artist_name);
    gtk_label_set_text(GTK_LABEL(data->artist_header), header);
    
    // Vider la liste
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->songs_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->songs_list), child);
    }
    
    // Récupérer les chansons de cet artiste depuis la DB
    Catalog* cat = app_controller_get_musics_by_artist(data->ctx->controller, artist_name);
    
    if (cat) {
        int count = 0;
        int total_duration = 0;
        
        for (int i = 0; i < cat->count; i++) {
            Music* m = cat->musics[i];
            
            count++;
            total_duration += m->duration;
            
            GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
            // ... (Code creation widget comme avant, mais un peu optimisé pour ne pas dupliquer) ...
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
            
            GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
            gtk_widget_set_hexpand(info_box, TRUE);
            
            GtkWidget* title = gtk_label_new(m->title ? m->title : "Sans titre");
            gtk_widget_set_halign(title, GTK_ALIGN_START);
            gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
            PangoAttrList* title_attrs = pango_attr_list_new();
            pango_attr_list_insert(title_attrs, pango_attr_weight_new(PANGO_WEIGHT_MEDIUM));
            gtk_label_set_attributes(GTK_LABEL(title), title_attrs);
            pango_attr_list_unref(title_attrs);
            gtk_box_append(GTK_BOX(info_box), title);
            
            GtkWidget* album = gtk_label_new(m->album ? m->album : "Album inconnu");
            gtk_widget_set_halign(album, GTK_ALIGN_START);
            gtk_widget_add_css_class(album, "dim-label");
            gtk_box_append(GTK_BOX(info_box), album);
            
            gtk_box_append(GTK_BOX(box), info_box);
            
            char dur_str[16];
            music_format_duration(m->duration, dur_str, sizeof(dur_str));
            GtkWidget* duration = gtk_label_new(dur_str);
            gtk_widget_add_css_class(duration, "dim-label");
            gtk_box_append(GTK_BOX(box), duration);
            
            GtkWidget* row = gtk_list_box_row_new();
            gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);
            g_object_set_data(G_OBJECT(row), "music-id", GINT_TO_POINTER(m->id));
            gtk_list_box_append(GTK_LIST_BOX(data->songs_list), row);
        }
        
        // Mettre à jour l'info
        char info[128];
        int mins = total_duration / 60;
        snprintf(info, sizeof(info), "%d titre%s • %d min", count, count > 1 ? "s" : "", mins);
        gtk_label_set_text(GTK_LABEL(data->artist_info), info);
        
        // Libérer le catalogue temporaire
        catalog_free(cat);
    } else {
        gtk_label_set_text(GTK_LABEL(data->artist_info), "0 titre");
    }
}

void artist_view_show(AppContext* ctx) {
    if (artist_data && artist_data->main_box) {
        artist_data->ctx = ctx;
        show_artists_grid(artist_data);
        return;
    }
    
    artist_data = g_malloc0(sizeof(ArtistViewData));
    artist_data->ctx = ctx;
    artist_data->main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    
    // ===== GRILLE DES ARTISTES =====
    artist_data->artists_grid = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(artist_data->artists_grid, TRUE);
    
    // Header
    GtkWidget* header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(header, 20);
    gtk_widget_set_margin_end(header, 20);
    gtk_widget_set_margin_top(header, 20);
    gtk_widget_set_margin_bottom(header, 15);
    
    GtkWidget* title_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget* title_icon = gtk_image_new_from_icon_name("system-users");
    gtk_image_set_icon_size(GTK_IMAGE(title_icon), GTK_ICON_SIZE_LARGE);
    gtk_box_append(GTK_BOX(title_box), title_icon);
    
    GtkWidget* title = gtk_label_new("Artistes");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    PangoAttrList* title_attrs = pango_attr_list_new();
    pango_attr_list_insert(title_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(title_attrs, pango_attr_scale_new(1.8));
    gtk_label_set_attributes(GTK_LABEL(title), title_attrs);
    pango_attr_list_unref(title_attrs);
    gtk_box_append(GTK_BOX(title_box), title);
    gtk_box_append(GTK_BOX(header), title_box);
    
    gtk_box_append(GTK_BOX(artist_data->artists_grid), header);
    gtk_box_append(GTK_BOX(artist_data->artists_grid), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    // ListBox pour les artistes style dossiers
    GtkWidget* scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    
    GtkWidget* listbox = gtk_list_box_new();
    gtk_widget_set_margin_start(listbox, 15);
    gtk_widget_set_margin_end(listbox, 15);
    gtk_widget_set_margin_top(listbox, 15);
    gtk_widget_set_margin_bottom(listbox, 15);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), listbox);
    gtk_box_append(GTK_BOX(artist_data->artists_grid), scrolled);
    
    // Stocker la référence au listbox
    g_object_set_data(G_OBJECT(artist_data->artists_grid), "listbox", listbox);
    
    gtk_box_append(GTK_BOX(artist_data->main_box), artist_data->artists_grid);
    
    // ===== CONTAINER CHANSONS =====
    artist_data->songs_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_visible(artist_data->songs_container, FALSE);
    gtk_widget_set_vexpand(artist_data->songs_container, TRUE);
    
    GtkWidget* songs_header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_start(songs_header, 20);
    gtk_widget_set_margin_end(songs_header, 20);
    gtk_widget_set_margin_top(songs_header, 15);
    gtk_widget_set_margin_bottom(songs_header, 15);
    
    artist_data->back_button = gtk_button_new_with_label("← Retour");
    gtk_widget_add_css_class(artist_data->back_button, "secondary-button");
    g_signal_connect(artist_data->back_button, "clicked", G_CALLBACK(on_artist_back_clicked), artist_data);
    gtk_box_append(GTK_BOX(songs_header), artist_data->back_button);
    
    GtkWidget* header_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(header_info, TRUE);
    
    artist_data->artist_header = gtk_label_new("");
    gtk_widget_set_halign(artist_data->artist_header, GTK_ALIGN_START);
    PangoAttrList* h_attrs = pango_attr_list_new();
    pango_attr_list_insert(h_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(h_attrs, pango_attr_scale_new(1.4));
    gtk_label_set_attributes(GTK_LABEL(artist_data->artist_header), h_attrs);
    pango_attr_list_unref(h_attrs);
    gtk_box_append(GTK_BOX(header_info), artist_data->artist_header);
    
    artist_data->artist_info = gtk_label_new("");
    gtk_widget_set_halign(artist_data->artist_info, GTK_ALIGN_START);
    gtk_widget_add_css_class(artist_data->artist_info, "dim-label");
    gtk_box_append(GTK_BOX(header_info), artist_data->artist_info);
    
    gtk_box_append(GTK_BOX(songs_header), header_info);
    
    gtk_box_append(GTK_BOX(artist_data->songs_container), songs_header);
    gtk_box_append(GTK_BOX(artist_data->songs_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* songs_scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(songs_scrolled, TRUE);
    
    artist_data->songs_list = gtk_list_box_new();
    g_signal_connect(artist_data->songs_list, "row-activated", G_CALLBACK(on_artist_song_activated), artist_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(songs_scrolled), artist_data->songs_list);
    gtk_box_append(GTK_BOX(artist_data->songs_container), songs_scrolled);
    
    gtk_box_append(GTK_BOX(artist_data->main_box), artist_data->songs_container);
    
    show_artists_grid(artist_data);
}

void artist_view_refresh(AppContext* ctx) {
    if (artist_data) {
        artist_data->ctx = ctx;
        if (gtk_widget_get_visible(artist_data->artists_grid)) {
            show_artists_grid(artist_data);
        }
    }
}

GtkWidget* artist_view_get_widget(void) {
    return artist_data ? artist_data->main_box : NULL;
}
