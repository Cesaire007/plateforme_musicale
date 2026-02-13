
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "view/playlist_view.h"
#include "model/playlist_dao.h"
#include "model/music_dao.h"

typedef struct {
    GtkWidget* main_box;
    GtkWidget* playlist_list_container;
    GtkWidget* playlist_list;
    GtkWidget* songs_container;
    GtkWidget* songs_list;
    GtkWidget* back_button;
    GtkWidget* playlist_header;
    GtkWidget* playlist_info;
    GtkWidget* play_all_button;
    GtkWidget* delete_playlist_button;
    int current_playlist_id;
    char* current_playlist_name;
    AppContext* ctx;
} PlaylistViewData;

static PlaylistViewData* playlist_view_data = NULL;

static void show_playlists_list(PlaylistViewData* data);
static void show_playlist_songs(PlaylistViewData* data, int playlist_id, const char* name);
static void refresh_playlist_songs(PlaylistViewData* data);

static void on_playlist_selected(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    PlaylistViewData* data = (PlaylistViewData*)user_data;
    if (!row) return;
    
    int id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "playlist-id"));
    const char* name = g_object_get_data(G_OBJECT(row), "playlist-name");
    if (id > 0 && name) {
        show_playlist_songs(data, id, name);
    }
}

static void on_back_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    show_playlists_list((PlaylistViewData*)user_data);
}

static void on_song_activated(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    PlaylistViewData* data = (PlaylistViewData*)user_data;
    if (!row) return;
    
    int id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "music-id"));
    if (id > 0 && app_controller_play_music(data->ctx->controller, id)) {
        Music* m = audio_player_get_current_music(data->ctx->controller->player);
        main_window_update_player_info(data->ctx, m);
        main_window_update_play_state(data->ctx, PLAYER_STATE_PLAYING);
        main_window_set_status(data->ctx, "▶ Lecture en cours");
    }
}

static void on_play_all_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    PlaylistViewData* data = (PlaylistViewData*)user_data;
    
    if (data->current_playlist_id <= 0) return;
    
    int count;
    int* ids = playlist_dao_get_music_ids(data->ctx->controller->db, data->current_playlist_id, &count);
    
    if (count > 0 && ids) {
        if (app_controller_play_music(data->ctx->controller, ids[0])) {
            Music* m = audio_player_get_current_music(data->ctx->controller->player);
            main_window_update_player_info(data->ctx, m);
            main_window_update_play_state(data->ctx, PLAYER_STATE_PLAYING);
            main_window_set_status(data->ctx, "▶ Lecture de la playlist");
        }
        free(ids);
    }
}

static void on_delete_playlist_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    PlaylistViewData* data = (PlaylistViewData*)user_data;
    
    if (data->current_playlist_id <= 0) return;
    
    if (app_controller_delete_playlist(data->ctx->controller, data->current_playlist_id)) {
        char msg[256];
        snprintf(msg, sizeof(msg), "🗑️ Playlist '%s' supprimée", 
                 data->current_playlist_name ? data->current_playlist_name : "");
        main_window_set_status(data->ctx, msg);
        show_playlists_list(data);
    }
}

static void on_remove_song_clicked(GtkButton* btn, gpointer user_data) {
    PlaylistViewData* data = (PlaylistViewData*)user_data;
    int music_id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "music-id"));
    
    if (music_id > 0 && data->current_playlist_id > 0) {
        playlist_dao_remove_music(data->ctx->controller->db, data->current_playlist_id, music_id);
        main_window_set_status(data->ctx, "🗑️ Musique retirée de la playlist");
        refresh_playlist_songs(data);
    }
}

static void on_delete_playlist_from_list_clicked(GtkButton* btn, gpointer user_data) {
    PlaylistViewData* data = (PlaylistViewData*)user_data;
    int id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "playlist-id"));
    
    if (id > 0) {
        if (app_controller_delete_playlist(data->ctx->controller, id)) {
            main_window_set_status(data->ctx, "🗑️ Playlist supprimée");
            show_playlists_list(data);
        }
    }
}

static GtkWidget* create_playlist_row(Playlist* pl, PlaylistViewData* data) {
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_start(box, 15);
    gtk_widget_set_margin_end(box, 15);
    gtk_widget_set_margin_top(box, 12);
    gtk_widget_set_margin_bottom(box, 12);
    
    GtkWidget* icon = gtk_image_new_from_icon_name("view-list");
    gtk_image_set_icon_size(GTK_IMAGE(icon), GTK_ICON_SIZE_LARGE);
    gtk_widget_set_size_request(icon, 48, 48);
    gtk_box_append(GTK_BOX(box), icon);
    
    GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(info_box, TRUE);
    
    GtkWidget* name = gtk_label_new(pl->name);
    gtk_widget_set_halign(name, GTK_ALIGN_START);
    PangoAttrList* name_attrs = pango_attr_list_new();
    pango_attr_list_insert(name_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(name_attrs, pango_attr_scale_new(1.1));
    gtk_label_set_attributes(GTK_LABEL(name), name_attrs);
    pango_attr_list_unref(name_attrs);
    gtk_box_append(GTK_BOX(info_box), name);
    
    char info_str[64];
    snprintf(info_str, sizeof(info_str), "%d titre%s", pl->count, pl->count > 1 ? "s" : "");
    GtkWidget* info = gtk_label_new(info_str);
    gtk_widget_set_halign(info, GTK_ALIGN_START);
    gtk_widget_add_css_class(info, "dim-label");
    gtk_box_append(GTK_BOX(info_box), info);
    
    gtk_box_append(GTK_BOX(box), info_box);
    
    /* Bouton supprimer dans la liste */
    GtkWidget* del_btn = gtk_button_new_from_icon_name("user-trash-symbolic");
    gtk_widget_add_css_class(del_btn, "flat-button");
    gtk_widget_set_tooltip_text(del_btn, "Supprimer la playlist");
    g_object_set_data(G_OBJECT(del_btn), "playlist-id", GINT_TO_POINTER(pl->id));
    g_signal_connect(del_btn, "clicked", G_CALLBACK(on_delete_playlist_from_list_clicked), data);
    gtk_box_append(GTK_BOX(box), del_btn);
    
    GtkWidget* arrow = gtk_image_new_from_icon_name("go-next-symbolic");
    gtk_widget_set_size_request(arrow, 20, 20);
    gtk_widget_add_css_class(arrow, "dim-label");
    gtk_box_append(GTK_BOX(box), arrow);
    
    return box;
}

static void show_playlists_list(PlaylistViewData* data) {
    gtk_widget_set_visible(data->playlist_list_container, TRUE);
    gtk_widget_set_visible(data->songs_container, FALSE);
    
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->playlist_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->playlist_list), child);
    }
    
    int count;
    Playlist** playlists = playlist_dao_get_all(data->ctx->controller->db, &count);
    
    /* Filtrer selon le terme de recherche si présent */
    const char* search_term = data->ctx->controller->search_term;
    int filtered_count = count;
    
    if (count == 0) {
        GtkWidget* empty_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
        gtk_widget_set_margin_top(empty_box, 80);
        gtk_widget_set_halign(empty_box, GTK_ALIGN_CENTER);
        
        GtkWidget* icon = gtk_image_new_from_icon_name("view-list");
        gtk_image_set_icon_size(GTK_IMAGE(icon), GTK_ICON_SIZE_LARGE);
        gtk_box_append(GTK_BOX(empty_box), icon);
        
        GtkWidget* title = gtk_label_new("Aucune playlist");
        PangoAttrList* title_attrs = pango_attr_list_new();
        pango_attr_list_insert(title_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
        pango_attr_list_insert(title_attrs, pango_attr_scale_new(1.3));
        gtk_label_set_attributes(GTK_LABEL(title), title_attrs);
        pango_attr_list_unref(title_attrs);
        gtk_box_append(GTK_BOX(empty_box), title);
        
        GtkWidget* subtitle = gtk_label_new("Créez votre première playlist en cliquant sur\n'➕ Nouvelle Playlist' dans la barre d'outils");
        gtk_widget_add_css_class(subtitle, "dim-label");
        gtk_label_set_justify(GTK_LABEL(subtitle), GTK_JUSTIFY_CENTER);
        gtk_box_append(GTK_BOX(empty_box), subtitle);
        
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), empty_box);
        gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_list_box_append(GTK_LIST_BOX(data->playlist_list), row);
    } else {
        for (int i = 0; i < count; i++) {
            /* Filtrer si recherche active */
            if (search_term && strlen(search_term) > 0) {
                if (playlists[i]->name && strcasestr(playlists[i]->name, search_term) == NULL) {
                    filtered_count--;
                    continue;
                }
            }
            
            GtkWidget* row = gtk_list_box_row_new();
            gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), create_playlist_row(playlists[i], data));
            g_object_set_data(G_OBJECT(row), "playlist-id", GINT_TO_POINTER(playlists[i]->id));
            g_object_set_data_full(G_OBJECT(row), "playlist-name", g_strdup(playlists[i]->name), g_free);
            gtk_list_box_append(GTK_LIST_BOX(data->playlist_list), row);
        }
        playlist_dao_free_array(playlists, count);
    }
    
    char status[128];
    if (search_term && strlen(search_term) > 0) {
        snprintf(status, sizeof(status), "🔍 %d playlist%s trouvée%s pour '%s'", 
                 filtered_count, filtered_count > 1 ? "s" : "",
                 filtered_count > 1 ? "s" : "", search_term);
    } else {
        snprintf(status, sizeof(status), "📝 %d playlist%s", count, count > 1 ? "s" : "");
    }
    main_window_set_status(data->ctx, status);
}

static void refresh_playlist_songs(PlaylistViewData* data) {
    if (data->current_playlist_id > 0 && data->current_playlist_name) {
        show_playlist_songs(data, data->current_playlist_id, data->current_playlist_name);
    }
}

static void show_playlist_songs(PlaylistViewData* data, int playlist_id, const char* name) {
    data->current_playlist_id = playlist_id;
    
    char* new_name = g_strdup(name);
    if (data->current_playlist_name) g_free(data->current_playlist_name);
    data->current_playlist_name = new_name;
    
    gtk_widget_set_visible(data->playlist_list_container, FALSE);
    gtk_widget_set_visible(data->songs_container, TRUE);
    
    char header[256];
    snprintf(header, sizeof(header), "📝 %s", new_name);
    gtk_label_set_text(GTK_LABEL(data->playlist_header), header);
    
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->songs_list)) != NULL) {
        gtk_list_box_remove(GTK_LIST_BOX(data->songs_list), child);
    }
    
    int count;
    int* ids = playlist_dao_get_music_ids(data->ctx->controller->db, playlist_id, &count);
    char info[128];
    int total_duration = 0;
    
    if (count == 0) {
        GtkWidget* empty_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
        gtk_widget_set_margin_top(empty_box, 60);
        gtk_widget_set_halign(empty_box, GTK_ALIGN_CENTER);
        
        GtkWidget* msg = gtk_label_new("Cette playlist est vide.\nSélectionnez une musique puis cliquez sur '📝 Ajouter à Playlist'");
        gtk_widget_add_css_class(msg, "dim-label");
        gtk_label_set_justify(GTK_LABEL(msg), GTK_JUSTIFY_CENTER);
        gtk_box_append(GTK_BOX(empty_box), msg);
        
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), empty_box);
        gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_list_box_append(GTK_LIST_BOX(data->songs_list), row);
        snprintf(info, sizeof(info), "0 titre");
    } else {
        for (int i = 0; i < count; i++) {
            Music* m = music_dao_get_by_id(data->ctx->controller->db, ids[i]);
            if (!m) continue;
            
            total_duration += m->duration;
            
            GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
            gtk_widget_set_margin_start(box, 15);
            gtk_widget_set_margin_end(box, 10);
            gtk_widget_set_margin_top(box, 10);
            gtk_widget_set_margin_bottom(box, 10);
            
            char num[8]; snprintf(num, sizeof(num), "%d", i + 1);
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
            gtk_box_append(GTK_BOX(song_info), title);
            
            GtkWidget* artist = gtk_label_new(m->artist ? m->artist : "Artiste inconnu");
            gtk_widget_set_halign(artist, GTK_ALIGN_START);
            gtk_widget_add_css_class(artist, "dim-label");
            gtk_box_append(GTK_BOX(song_info), artist);
            
            gtk_box_append(GTK_BOX(box), song_info);
            
            char dur_str[16]; music_format_duration(m->duration, dur_str, sizeof(dur_str));
            GtkWidget* duration = gtk_label_new(dur_str);
            gtk_widget_add_css_class(duration, "dim-label");
            gtk_box_append(GTK_BOX(box), duration);
            
            GtkWidget* remove_btn = gtk_button_new_with_label("✕");
            gtk_widget_add_css_class(remove_btn, "icon-button");
            g_object_set_data(G_OBJECT(remove_btn), "music-id", GINT_TO_POINTER(m->id));
            g_signal_connect(remove_btn, "clicked", G_CALLBACK(on_remove_song_clicked), data);
            gtk_box_append(GTK_BOX(box), remove_btn);
            
            GtkWidget* row = gtk_list_box_row_new();
            gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);
            g_object_set_data(G_OBJECT(row), "music-id", GINT_TO_POINTER(m->id));
            gtk_list_box_append(GTK_LIST_BOX(data->songs_list), row);
            
            music_free(m);
        }
        free(ids);
        
        int mins = total_duration / 60;
        snprintf(info, sizeof(info), "%d titre%s • %d min", count, count > 1 ? "s" : "", mins);
    }
    
    gtk_label_set_text(GTK_LABEL(data->playlist_info), info);
}

void playlist_view_show(AppContext* ctx) {
    if (playlist_view_data && playlist_view_data->main_box) {
        playlist_view_data->ctx = ctx;
        show_playlists_list(playlist_view_data);
        return;
    }
    
    playlist_view_data = g_malloc0(sizeof(PlaylistViewData));
    playlist_view_data->ctx = ctx;
    playlist_view_data->main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    
    /* Liste des playlists */
    playlist_view_data->playlist_list_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(playlist_view_data->playlist_list_container, TRUE);
    
    GtkWidget* header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(header, 20);
    gtk_widget_set_margin_end(header, 20);
    gtk_widget_set_margin_top(header, 20);
    gtk_widget_set_margin_bottom(header, 15);
    
    GtkWidget* title_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget* title_icon = gtk_image_new_from_icon_name("view-list");
    gtk_image_set_icon_size(GTK_IMAGE(title_icon), GTK_ICON_SIZE_LARGE);
    gtk_box_append(GTK_BOX(title_box), title_icon);
    
    GtkWidget* title = gtk_label_new("Mes Playlists");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    PangoAttrList* title_attrs = pango_attr_list_new();
    pango_attr_list_insert(title_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(title_attrs, pango_attr_scale_new(1.8));
    gtk_label_set_attributes(GTK_LABEL(title), title_attrs);
    pango_attr_list_unref(title_attrs);
    gtk_box_append(GTK_BOX(title_box), title);
    gtk_box_append(GTK_BOX(header), title_box);
    
    gtk_box_append(GTK_BOX(playlist_view_data->playlist_list_container), header);
    gtk_box_append(GTK_BOX(playlist_view_data->playlist_list_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled, TRUE);
    
    playlist_view_data->playlist_list = gtk_list_box_new();
    g_signal_connect(playlist_view_data->playlist_list, "row-activated", G_CALLBACK(on_playlist_selected), playlist_view_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), playlist_view_data->playlist_list);
    gtk_box_append(GTK_BOX(playlist_view_data->playlist_list_container), scrolled);
    gtk_box_append(GTK_BOX(playlist_view_data->main_box), playlist_view_data->playlist_list_container);
    
    /* Vue chansons */
    playlist_view_data->songs_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_visible(playlist_view_data->songs_container, FALSE);
    gtk_widget_set_vexpand(playlist_view_data->songs_container, TRUE);
    
    GtkWidget* songs_header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_start(songs_header, 20);
    gtk_widget_set_margin_end(songs_header, 20);
    gtk_widget_set_margin_top(songs_header, 15);
    gtk_widget_set_margin_bottom(songs_header, 15);
    
    playlist_view_data->back_button = gtk_button_new_with_label("⬅ Retour");
    gtk_widget_add_css_class(playlist_view_data->back_button, "secondary-button");
    g_signal_connect(playlist_view_data->back_button, "clicked", G_CALLBACK(on_back_clicked), playlist_view_data);
    gtk_box_append(GTK_BOX(songs_header), playlist_view_data->back_button);
    
    GtkWidget* header_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(header_info, TRUE);
    
    playlist_view_data->playlist_header = gtk_label_new("");
    gtk_widget_set_halign(playlist_view_data->playlist_header, GTK_ALIGN_START);
    PangoAttrList* h_attrs = pango_attr_list_new();
    pango_attr_list_insert(h_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(h_attrs, pango_attr_scale_new(1.4));
    gtk_label_set_attributes(GTK_LABEL(playlist_view_data->playlist_header), h_attrs);
    pango_attr_list_unref(h_attrs);
    gtk_box_append(GTK_BOX(header_info), playlist_view_data->playlist_header);
    
    playlist_view_data->playlist_info = gtk_label_new("");
    gtk_widget_set_halign(playlist_view_data->playlist_info, GTK_ALIGN_START);
    gtk_widget_add_css_class(playlist_view_data->playlist_info, "dim-label");
    gtk_box_append(GTK_BOX(header_info), playlist_view_data->playlist_info);
    
    gtk_box_append(GTK_BOX(songs_header), header_info);
    
    playlist_view_data->play_all_button = gtk_button_new_with_label("▶ Tout lire");
    gtk_widget_add_css_class(playlist_view_data->play_all_button, "spotify-button");
    g_signal_connect(playlist_view_data->play_all_button, "clicked", G_CALLBACK(on_play_all_clicked), playlist_view_data);
    gtk_box_append(GTK_BOX(songs_header), playlist_view_data->play_all_button);
    
    playlist_view_data->delete_playlist_button = gtk_button_new_with_label("🗑️");
    gtk_widget_add_css_class(playlist_view_data->delete_playlist_button, "icon-button");
    g_signal_connect(playlist_view_data->delete_playlist_button, "clicked", G_CALLBACK(on_delete_playlist_clicked), playlist_view_data);
    gtk_box_append(GTK_BOX(songs_header), playlist_view_data->delete_playlist_button);
    
    gtk_box_append(GTK_BOX(playlist_view_data->songs_container), songs_header);
    gtk_box_append(GTK_BOX(playlist_view_data->songs_container), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    GtkWidget* songs_scrolled = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(songs_scrolled, TRUE);
    
    playlist_view_data->songs_list = gtk_list_box_new();
    g_signal_connect(playlist_view_data->songs_list, "row-activated", G_CALLBACK(on_song_activated), playlist_view_data);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(songs_scrolled), playlist_view_data->songs_list);
    gtk_box_append(GTK_BOX(playlist_view_data->songs_container), songs_scrolled);
    gtk_box_append(GTK_BOX(playlist_view_data->main_box), playlist_view_data->songs_container);
    
    show_playlists_list(playlist_view_data);
}

GtkWidget* playlist_view_create_dialog(AppContext* ctx) { (void)ctx; return NULL; }

void playlist_view_refresh(AppContext* ctx) {
    if (playlist_view_data) {
        playlist_view_data->ctx = ctx;
        if (gtk_widget_get_visible(playlist_view_data->playlist_list_container)) {
            show_playlists_list(playlist_view_data);
        } else {
            refresh_playlist_songs(playlist_view_data);
        }
    }
}

GtkWidget* playlist_view_get_widget(void) {
    return playlist_view_data ? playlist_view_data->main_box : NULL;
}
