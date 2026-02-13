
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "view/album_view.h"
#include "model/music_dao.h"

typedef struct {
    char* name;
    int album_count;
    int track_count;
    int total_duration;
} ArtistInfo;

typedef struct {
    char* name;
    char* artist;
    int track_count;
    int total_duration;
    int year;
} AlbumInfo;

typedef struct {
    GtkWidget* main_box;
    GtkWidget* artists_list_container;
    GtkWidget* artists_list;
    GtkWidget* albums_list_container;
    GtkWidget* albums_list;
    GtkWidget* songs_container;
    GtkWidget* songs_list;
    GtkWidget* back_button;
    GtkWidget* header_label;
    GtkWidget* info_label;
    char* current_artist;
    char* current_album;
    AppContext* ctx;
} AlbumViewData;

static AlbumViewData* album_data = NULL;

static void show_artists_list(AlbumViewData* data);
static void show_albums_list(AlbumViewData* data, const char* artist_name);
static void show_album_songs(AlbumViewData* data, const char* artist_name, const char* album_name);

/* Callback: retour depuis albums vers artistes */
static void on_back_from_albums(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AlbumViewData* data = (AlbumViewData*)user_data;
    show_artists_list(data);
}

/* Callback: retour depuis musiques vers albums */
static void on_back_from_songs(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AlbumViewData* data = (AlbumViewData*)user_data;
    if (data->current_artist) {
        show_albums_list(data, data->current_artist);
    }
}

/* Callback: clic sur un artiste */
static void on_artist_selected(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    AlbumViewData* data = (AlbumViewData*)user_data;
    if (!row) return;
    
    const char* artist_name = g_object_get_data(G_OBJECT(row), "artist-name");
    if (artist_name) {
        show_albums_list(data, artist_name);
    }
}

/* Callback: clic sur un album */
static void on_album_selected(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    AlbumViewData* data = (AlbumViewData*)user_data;
    if (!row) return;
    
    const char* artist_name = g_object_get_data(G_OBJECT(row), "artist-name");
    const char* album_name = g_object_get_data(G_OBJECT(row), "album-name");
    if (artist_name && album_name) {
        show_album_songs(data, artist_name, album_name);
    }
}

/* Callback: chanson activée */
static void on_album_song_activated(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    AlbumViewData* data = (AlbumViewData*)user_data;
    if (!row) return;
    
    int music_id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "music-id"));
    printf("DEBUG: Album song activated. ID=%d\n", music_id);
    
    if (music_id > 0) {
        /* Charger l'album courant comme contexte de lecture */
        Catalog* album_cat = app_controller_get_musics_by_album(data->ctx->controller, data->current_album);
        bool playing = false;
        
        if (album_cat) {
             playing = app_controller_play_catalog_music(data->ctx->controller, album_cat, music_id);
             /* Note: album_cat est maintenant "possédé" par le player ou copié ? 
                audio_player_load_playlist CLONE le catalogue, donc on doit le libérer ici pour éviter les fuites */
             catalog_free(album_cat); 
        } else {
             /* Fallback */
             playing = app_controller_play_music(data->ctx->controller, music_id);
        }
        
        printf("DEBUG: Play result %d\n", playing);
        
        if (playing) {
            Music* m = audio_player_get_current_music(data->ctx->controller->player);
            main_window_update_player_info(data->ctx, m);
            main_window_update_play_state(data->ctx, PLAYER_STATE_PLAYING);
        }
    }
}

/* Créer une ligne artiste style dossier */
static GtkWidget* create_artist_row(const char* name, int album_count, int track_count) {
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_start(box, 15);
    gtk_widget_set_margin_end(box, 15);
    gtk_widget_set_margin_top(box, 10);
    gtk_widget_set_margin_bottom(box, 10);
    
    /* Icône dossier */
    GtkWidget* folder_icon = gtk_image_new_from_icon_name("folder-music");
    gtk_image_set_icon_size(GTK_IMAGE(folder_icon), GTK_ICON_SIZE_LARGE);
    gtk_widget_set_size_request(folder_icon, 48, 48);
    gtk_box_append(GTK_BOX(box), folder_icon);
    
    /* Info box */
    GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(info_box, TRUE);
    gtk_widget_set_halign(info_box, GTK_ALIGN_START);
    gtk_widget_set_valign(info_box, GTK_ALIGN_CENTER);
    
    /* Nom de l'artiste */
    GtkWidget* name_label = gtk_label_new(name ? name : "Inconnu");
    gtk_widget_set_halign(name_label, GTK_ALIGN_START);
    gtk_label_set_ellipsize(GTK_LABEL(name_label), PANGO_ELLIPSIZE_END);
    PangoAttrList* name_attrs = pango_attr_list_new();
    pango_attr_list_insert(name_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(name_attrs, pango_attr_scale_new(1.1));
    gtk_label_set_attributes(GTK_LABEL(name_label), name_attrs);
    pango_attr_list_unref(name_attrs);
    gtk_box_append(GTK_BOX(info_box), name_label);
    
    /* Info: nombre d'albums et titres */
    char info_str[64];
    snprintf(info_str, sizeof(info_str), "%d album%s • %d titre%s", 
             album_count, album_count > 1 ? "s" : "",
             track_count, track_count > 1 ? "s" : "");
    GtkWidget* info_label = gtk_label_new(info_str);
    gtk_widget_add_css_class(info_label, "dim-label");
    gtk_widget_set_halign(info_label, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(info_box), info_label);
    
    gtk_box_append(GTK_BOX(box), info_box);
    
    /* Flèche */
    GtkWidget* arrow = gtk_image_new_from_icon_name("go-next-symbolic");
    gtk_widget_set_size_request(arrow, 20, 20);
    gtk_widget_add_css_class(arrow, "dim-label");
    gtk_box_append(GTK_BOX(box), arrow);
    
    return box;
}

/* Créer une ligne album style dossier */
static GtkWidget* create_album_row(const char* name, const char* artist, int track_count, int year) {
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_start(box, 15);
    gtk_widget_set_margin_end(box, 15);
    gtk_widget_set_margin_top(box, 10);
    gtk_widget_set_margin_bottom(box, 10);
    
    /* Icône album */
    GtkWidget* album_icon = gtk_image_new_from_icon_name("media-optical");
    gtk_image_set_icon_size(GTK_IMAGE(album_icon), GTK_ICON_SIZE_LARGE);
    gtk_widget_set_size_request(album_icon, 48, 48);
    gtk_box_append(GTK_BOX(box), album_icon);
    
    /* Info box */
    GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(info_box, TRUE);
    gtk_widget_set_halign(info_box, GTK_ALIGN_START);
    gtk_widget_set_valign(info_box, GTK_ALIGN_CENTER);
    
    /* Nom de l'album */
    GtkWidget* name_label = gtk_label_new(name ? name : "Album inconnu");
    gtk_widget_set_halign(name_label, GTK_ALIGN_START);
    gtk_label_set_ellipsize(GTK_LABEL(name_label), PANGO_ELLIPSIZE_END);
    PangoAttrList* name_attrs = pango_attr_list_new();
    pango_attr_list_insert(name_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(name_attrs, pango_attr_scale_new(1.1));
    gtk_label_set_attributes(GTK_LABEL(name_label), name_attrs);
    pango_attr_list_unref(name_attrs);
    gtk_box_append(GTK_BOX(info_box), name_label);
    
    /* Info: année et nombre de titres */
    char info_str[64];
    if (year > 0) {
        snprintf(info_str, sizeof(info_str), "%d • %d titre%s", 
                 year, track_count, track_count > 1 ? "s" : "");
    } else {
        snprintf(info_str, sizeof(info_str), "%d titre%s", 
                 track_count, track_count > 1 ? "s" : "");
    }
    GtkWidget* info_label = gtk_label_new(info_str);
    gtk_widget_add_css_class(info_label, "dim-label");
    gtk_widget_set_halign(info_label, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(info_box), info_label);
    
    gtk_box_append(GTK_BOX(box), info_box);
    
    /* Flèche */
    GtkWidget* arrow = gtk_image_new_from_icon_name("go-next-symbolic");
    gtk_widget_set_size_request(arrow, 20, 20);
    gtk_widget_add_css_class(arrow, "dim-label");
    gtk_box_append(GTK_BOX(box), arrow);
    
    return box;
}

/* Récupérer les artistes avec leurs albums */
static ArtistInfo* get_artists_with_albums(AppContext* ctx, int* count) {
    if (!ctx || !ctx->controller) {
        *count = 0;
        return NULL;
    }
    
    /* Récupérer tous les albums */
    int album_count = 0;
    AlbumStat* album_stats = app_controller_get_album_stats(ctx->controller, &album_count);
    if (!album_stats || album_count == 0) {
        *count = 0;
        return NULL;
    }
    
    /* Compter les artistes uniques */
    int artist_count = 0;
    char** artist_names = NULL;
    
    for (int i = 0; i < album_count; i++) {
        if (!album_stats[i].artist) continue;
        
        /* Chercher si l'artiste existe déjà */
        int found = 0;
        for (int j = 0; j < artist_count; j++) {
            if (strcmp(artist_names[j], album_stats[i].artist) == 0) {
                found = 1;
                break;
            }
        }
        
        if (!found) {
            artist_names = realloc(artist_names, (artist_count + 1) * sizeof(char*));
            artist_names[artist_count] = strdup(album_stats[i].artist);
            artist_count++;
        }
    }
    
    /* Créer les infos artistes */
    ArtistInfo* artists = malloc(artist_count * sizeof(ArtistInfo));
    for (int i = 0; i < artist_count; i++) {
        artists[i].name = strdup(artist_names[i]);
        artists[i].album_count = 0;
        artists[i].track_count = 0;
        artists[i].total_duration = 0;
        
        /* Compter les albums et titres de cet artiste */
        for (int j = 0; j < album_count; j++) {
            if (album_stats[j].artist && strcmp(album_stats[j].artist, artist_names[i]) == 0) {
                artists[i].album_count++;
                artists[i].track_count += album_stats[j].track_count;
                artists[i].total_duration += album_stats[j].total_duration;
            }
        }
    }
    
    /* Libérer */
    for (int i = 0; i < artist_count; i++) {
        free(artist_names[i]);
    }
    free(artist_names);
    music_dao_free_album_stats(album_stats, album_count);
    
    *count = artist_count;
    return artists;
}

static void free_artists_info(ArtistInfo* artists, int count) {
    for (int i = 0; i < count; i++) {
        free(artists[i].name);
    }
    free(artists);
}

/* Afficher la liste des artistes */
static void show_artists_list(AlbumViewData* data) {
    gtk_widget_set_visible(data->artists_list_container, TRUE);
    gtk_widget_set_visible(data->albums_list_container, FALSE);
    gtk_widget_set_visible(data->songs_container, FALSE);
    
    if (data->current_artist) {
        g_free(data->current_artist);
        data->current_artist = NULL;
    }
    if (data->current_album) {
        g_free(data->current_album);
        data->current_album = NULL;
    }
    
    /* Vider la liste */
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->artists_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->artists_list), child);
    }
    
    /* Récupérer les artistes */
    int count;
    ArtistInfo* artists = get_artists_with_albums(data->ctx, &count);
    
    /* Filtrer selon le terme de recherche si présent */
    const char* search_term = data->ctx->controller->search_term;
    int filtered_count = count;
    
    if (count == 0) {
        GtkWidget* empty = gtk_label_new("Aucun artiste avec albums trouvé.\nImportez des musiques pour voir vos albums.");
        gtk_widget_set_margin_top(empty, 50);
        gtk_widget_add_css_class(empty, "dim-label");
        gtk_label_set_justify(GTK_LABEL(empty), GTK_JUSTIFY_CENTER);
        
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), empty);
        gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_list_box_append(GTK_LIST_BOX(data->artists_list), row);
    } else {
        for (int i = 0; i < count; i++) {
            /* Filtrer si recherche active */
            if (search_term && strlen(search_term) > 0) {
                if (artists[i].name && strcasestr(artists[i].name, search_term) == NULL) {
                    filtered_count--;
                    continue;
                }
            }
            
            GtkWidget* row = gtk_list_box_row_new();
            gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), 
                                      create_artist_row(artists[i].name, 
                                                       artists[i].album_count,
                                                       artists[i].track_count));
            g_object_set_data_full(G_OBJECT(row), "artist-name", 
                                  g_strdup(artists[i].name), g_free);
            gtk_list_box_append(GTK_LIST_BOX(data->artists_list), row);
        }
        free_artists_info(artists, count);
    }
    
    gtk_label_set_text(GTK_LABEL(data->header_label), "Albums");
    char status[128];
    if (search_term && strlen(search_term) > 0) {
        snprintf(status, sizeof(status), "🔍 %d artiste%s trouvé%s pour '%s'", 
                 filtered_count, filtered_count > 1 ? "s" : "",
                 filtered_count > 1 ? "s" : "", search_term);
    } else {
        snprintf(status, sizeof(status), "💿 %d artiste%s avec albums", count, count > 1 ? "s" : "");
    }
    main_window_set_status(data->ctx, status);
}

/* Afficher la liste des albums d'un artiste */
static void show_albums_list(AlbumViewData* data, const char* artist_name) {
    char* new_artist = g_strdup(artist_name);
    if (data->current_artist) g_free(data->current_artist);
    data->current_artist = new_artist;
    
    gtk_widget_set_visible(data->artists_list_container, FALSE);
    gtk_widget_set_visible(data->albums_list_container, TRUE);
    gtk_widget_set_visible(data->songs_container, FALSE);
    
    /* Vider la liste */
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->albums_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->albums_list), child);
    }
    
    /* Récupérer les albums de cet artiste */
    int total_count = 0;
    AlbumStat* stats = app_controller_get_album_stats(data->ctx->controller, &total_count);
    if (!stats || total_count == 0) {
        show_artists_list(data);
        return;
    }
    
    int count = 0;
    AlbumInfo* albums = NULL;
    
    /* Compter les albums de cet artiste */
    int album_count = 0;
    for (int i = 0; i < total_count; i++) {
        if (stats[i].artist && strcmp(stats[i].artist, data->current_artist) == 0) {
            album_count++;
        }
    }
    
    if (album_count > 0) {
        albums = malloc(album_count * sizeof(AlbumInfo));
        int idx = 0;
        for (int i = 0; i < total_count; i++) {
            if (stats[i].artist && strcmp(stats[i].artist, data->current_artist) == 0) {
                albums[idx].name = strdup(stats[i].title);
                albums[idx].artist = strdup(stats[i].artist);
                albums[idx].track_count = stats[i].track_count;
                albums[idx].total_duration = stats[i].total_duration;
                albums[idx].year = stats[i].year;
                idx++;
            }
        }
        count = idx;
    }
    
    music_dao_free_album_stats(stats, total_count);
    
    if (count == 0) {
        GtkWidget* empty = gtk_label_new("Aucun album trouvé pour cet artiste.");
        gtk_widget_set_margin_top(empty, 50);
        gtk_widget_add_css_class(empty, "dim-label");
        
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), empty);
        gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_list_box_append(GTK_LIST_BOX(data->albums_list), row);
    } else {
        for (int i = 0; i < count; i++) {
            GtkWidget* row = gtk_list_box_row_new();
            gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), 
                                      create_album_row(albums[i].name, albums[i].artist,
                                                       albums[i].track_count, albums[i].year));
            g_object_set_data_full(G_OBJECT(row), "artist-name", g_strdup(data->current_artist), g_free);
            g_object_set_data_full(G_OBJECT(row), "album-name", g_strdup(albums[i].name), g_free);
            gtk_list_box_append(GTK_LIST_BOX(data->albums_list), row);
        }
        
        for (int i = 0; i < count; i++) {
            free(albums[i].name);
            free(albums[i].artist);
        }
        free(albums);
    }
    
    char header[256];
    snprintf(header, sizeof(header), "%s", data->current_artist);
    gtk_label_set_text(GTK_LABEL(data->header_label), header);
    
    char status[64];
    snprintf(status, sizeof(status), "💿 %d album%s", count, count > 1 ? "s" : "");
    main_window_set_status(data->ctx, status);
}

/* Afficher les chansons d'un album */
static void show_album_songs(AlbumViewData* data, const char* artist_name, const char* album_name) {
    char* new_album = g_strdup(album_name);
    if (data->current_album) g_free(data->current_album);
    data->current_album = new_album;
    
    gtk_widget_set_visible(data->artists_list_container, FALSE);
    gtk_widget_set_visible(data->albums_list_container, FALSE);
    gtk_widget_set_visible(data->songs_container, TRUE);
    
    /* Récupérer les labels depuis le container */
    GtkWidget* songs_header_label = g_object_get_data(G_OBJECT(data->songs_container), "header-label");
    GtkWidget* songs_info_label = g_object_get_data(G_OBJECT(data->songs_container), "info-label");
    
    char header[256];
    snprintf(header, sizeof(header), "%s", data->current_album);
    if (songs_header_label) {
        gtk_label_set_text(GTK_LABEL(songs_header_label), header);
    }
    
    /* Vider la liste */
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->songs_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->songs_list), child);
    }
    
    Catalog* cat = app_controller_get_musics_by_album(data->ctx->controller, data->current_album);
    
    if (cat) {
        int count = 0;
        int total_duration = 0;
        
        for (int i = 0; i < cat->count; i++) {
            Music* m = cat->musics[i];
            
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
            
            GtkWidget* artist = gtk_label_new(m->artist ? m->artist : "Artiste inconnu");
            gtk_widget_set_halign(artist, GTK_ALIGN_START);
            gtk_widget_add_css_class(artist, "dim-label");
            gtk_box_append(GTK_BOX(info_box), artist);
            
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
        
        char info[128];
        int mins = total_duration / 60;
        snprintf(info, sizeof(info), "%s • %d titre%s • %d min", 
                 data->current_artist ? data->current_artist : "Artiste inconnu",
                 count, count > 1 ? "s" : "", mins);
        if (songs_info_label) {
            gtk_label_set_text(GTK_LABEL(songs_info_label), info);
        }
        
        catalog_free(cat);
    } else {
        if (songs_info_label) {
            gtk_label_set_text(GTK_LABEL(songs_info_label), "0 titre");
        }
    }
}

void album_view_show(AppContext* ctx) {
    if (album_data && album_data->main_box) {
        album_data->ctx = ctx;
        show_artists_list(album_data);
        return;
    }
    
    album_data = g_malloc0(sizeof(AlbumViewData));
    album_data->ctx = ctx;
    album_data->main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    
    /* ===== LISTE DES ARTISTES ===== */
    album_data->artists_list_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(album_data->artists_list_container, TRUE);
    
    GtkWidget* header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(header, 20);
    gtk_widget_set_margin_end(header, 20);
    gtk_widget_set_margin_top(header, 20);
    gtk_widget_set_margin_bottom(header, 15);
    
    GtkWidget* title_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget* title_icon = gtk_image_new_from_icon_name("media-optical");
    gtk_image_set_icon_size(GTK_IMAGE(title_icon), GTK_ICON_SIZE_LARGE);
    gtk_box_append(GTK_BOX(title_box), title_icon);
    
    GtkWidget* title = gtk_label_new("Albums");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    PangoAttrList* title_attrs = pango_attr_list_new();
    pango_attr_list_insert(title_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(title_attrs, pango_attr_scale_new(1.8));
    gtk_label_set_attributes(GTK_LABEL(title), title_attrs);
    pango_attr_list_unref(title_attrs);
    gtk_box_append(GTK_BOX(title_box), title);
    gtk_box_append(GTK_BOX(header), title_box);
    
    gtk_box_append(GTK_BOX(album_data->artists_list_container), header);
    gtk_box_append(GTK_BOX(album_data->artists_list_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    
    album_data->artists_list = gtk_list_box_new();
    gtk_widget_set_margin_start(album_data->artists_list, 15);
    gtk_widget_set_margin_end(album_data->artists_list, 15);
    gtk_widget_set_margin_top(album_data->artists_list, 15);
    g_signal_connect(album_data->artists_list, "row-activated", G_CALLBACK(on_artist_selected), album_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), album_data->artists_list);
    gtk_box_append(GTK_BOX(album_data->artists_list_container), scrolled);
    gtk_box_append(GTK_BOX(album_data->main_box), album_data->artists_list_container);
    
    /* ===== LISTE DES ALBUMS ===== */
    album_data->albums_list_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_visible(album_data->albums_list_container, FALSE);
    gtk_widget_set_vexpand(album_data->albums_list_container, TRUE);
    
    GtkWidget* albums_header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_start(albums_header, 20);
    gtk_widget_set_margin_end(albums_header, 20);
    gtk_widget_set_margin_top(albums_header, 15);
    gtk_widget_set_margin_bottom(albums_header, 15);
    
    album_data->back_button = gtk_button_new_with_label("← Retour");
    gtk_widget_add_css_class(album_data->back_button, "secondary-button");
    g_signal_connect(album_data->back_button, "clicked", G_CALLBACK(on_back_from_albums), album_data);
    gtk_box_append(GTK_BOX(albums_header), album_data->back_button);
    
    GtkWidget* header_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(header_info, TRUE);
    
    album_data->header_label = gtk_label_new("");
    gtk_widget_set_halign(album_data->header_label, GTK_ALIGN_START);
    PangoAttrList* h_attrs = pango_attr_list_new();
    pango_attr_list_insert(h_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(h_attrs, pango_attr_scale_new(1.4));
    gtk_label_set_attributes(GTK_LABEL(album_data->header_label), h_attrs);
    pango_attr_list_unref(h_attrs);
    gtk_box_append(GTK_BOX(header_info), album_data->header_label);
    
    album_data->info_label = gtk_label_new("");
    gtk_widget_set_halign(album_data->info_label, GTK_ALIGN_START);
    gtk_widget_add_css_class(album_data->info_label, "dim-label");
    gtk_box_append(GTK_BOX(header_info), album_data->info_label);
    
    gtk_box_append(GTK_BOX(albums_header), header_info);
    gtk_box_append(GTK_BOX(album_data->albums_list_container), albums_header);
    gtk_box_append(GTK_BOX(album_data->albums_list_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* albums_scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(albums_scrolled, TRUE);
    
    album_data->albums_list = gtk_list_box_new();
    gtk_widget_set_margin_start(album_data->albums_list, 15);
    gtk_widget_set_margin_end(album_data->albums_list, 15);
    gtk_widget_set_margin_top(album_data->albums_list, 15);
    g_signal_connect(album_data->albums_list, "row-activated", G_CALLBACK(on_album_selected), album_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(albums_scrolled), album_data->albums_list);
    gtk_box_append(GTK_BOX(album_data->albums_list_container), albums_scrolled);
    gtk_box_append(GTK_BOX(album_data->main_box), album_data->albums_list_container);
    
    /* ===== CONTAINER CHANSONS ===== */
    album_data->songs_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_visible(album_data->songs_container, FALSE);
    gtk_widget_set_vexpand(album_data->songs_container, TRUE);
    
    GtkWidget* songs_header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_start(songs_header, 20);
    gtk_widget_set_margin_end(songs_header, 20);
    gtk_widget_set_margin_top(songs_header, 15);
    gtk_widget_set_margin_bottom(songs_header, 15);
    
    GtkWidget* back_songs = gtk_button_new_with_label("← Retour");
    gtk_widget_add_css_class(back_songs, "secondary-button");
    g_signal_connect(back_songs, "clicked", G_CALLBACK(on_back_from_songs), album_data);
    gtk_box_append(GTK_BOX(songs_header), back_songs);
    
    GtkWidget* songs_header_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(songs_header_info, TRUE);
    
    /* Réutiliser header_label et info_label pour les chansons */
    GtkWidget* songs_header_label = gtk_label_new("");
    gtk_widget_set_halign(songs_header_label, GTK_ALIGN_START);
    PangoAttrList* sh_attrs = pango_attr_list_new();
    pango_attr_list_insert(sh_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(sh_attrs, pango_attr_scale_new(1.4));
    gtk_label_set_attributes(GTK_LABEL(songs_header_label), sh_attrs);
    pango_attr_list_unref(sh_attrs);
    gtk_box_append(GTK_BOX(songs_header_info), songs_header_label);
    
    GtkWidget* songs_info_label = gtk_label_new("");
    gtk_widget_set_halign(songs_info_label, GTK_ALIGN_START);
    gtk_widget_add_css_class(songs_info_label, "dim-label");
    gtk_box_append(GTK_BOX(songs_header_info), songs_info_label);
    
    gtk_box_append(GTK_BOX(songs_header), songs_header_info);
    
    /* Stocker les références pour les utiliser dans show_album_songs */
    g_object_set_data(G_OBJECT(album_data->songs_container), "header-label", songs_header_label);
    g_object_set_data(G_OBJECT(album_data->songs_container), "info-label", songs_info_label);
    gtk_box_append(GTK_BOX(album_data->songs_container), songs_header);
    gtk_box_append(GTK_BOX(album_data->songs_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* songs_scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(songs_scrolled, TRUE);
    
    album_data->songs_list = gtk_list_box_new();
    gtk_list_box_set_activate_on_single_click(GTK_LIST_BOX(album_data->songs_list), TRUE);
    g_signal_connect(album_data->songs_list, "row-activated", G_CALLBACK(on_album_song_activated), album_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(songs_scrolled), album_data->songs_list);
    gtk_box_append(GTK_BOX(album_data->songs_container), songs_scrolled);
    gtk_box_append(GTK_BOX(album_data->main_box), album_data->songs_container);
    
    show_artists_list(album_data);
}

void album_view_refresh(AppContext* ctx) {
    if (album_data) {
        album_data->ctx = ctx;
        if (gtk_widget_get_visible(album_data->artists_list_container)) {
            show_artists_list(album_data);
        } else if (gtk_widget_get_visible(album_data->albums_list_container) && album_data->current_artist) {
            show_albums_list(album_data, album_data->current_artist);
        }
    }
}

GtkWidget* album_view_get_widget(void) {
    return album_data ? album_data->main_box : NULL;
}
