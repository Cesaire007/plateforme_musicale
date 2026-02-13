
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "view/karaoke_view.h"
#include "model/music_dao.h"

/* Structure pour une ligne de paroles */
typedef struct {
    double timestamp;   /* Temps en secondes */
    char* text;         /* Texte de la ligne */
} LyricLine;

/* Structure pour les paroles complètes */
typedef struct {
    LyricLine* lines;
    int count;
    int capacity;
    char* title;
    char* artist;
} Lyrics;

/* Données de la vue karaoké */
typedef struct {
    GtkWidget* main_box;
    GtkWidget* song_list;
    GtkWidget* lyrics_view;
    GtkWidget* current_line_label;
    GtkWidget* next_line_label;
    GtkWidget* prev_line_label;
    GtkWidget* progress_label;
    GtkWidget* song_title_label;
    GtkWidget* play_button;
    GtkWidget* back_button;
    
    AppContext* ctx;
    Lyrics* current_lyrics;
    int current_line_index;
    guint update_timer;
    int current_music_id;
    bool is_playing;
} KaraokeViewData;

static KaraokeViewData* karaoke_data = NULL;

/* Prototypes */
static void show_song_list(KaraokeViewData* data);
static void show_lyrics_view(KaraokeViewData* data, int music_id);
static Lyrics* load_lyrics(const char* filepath);
static void free_lyrics(Lyrics* lyrics);
static gboolean update_lyrics_display(gpointer user_data);
static char* find_lyrics_file(const char* music_filepath);

/* Charger un fichier LRC */
static Lyrics* load_lyrics(const char* filepath) {
    if (!filepath) return NULL;
    
    FILE* file = fopen(filepath, "r");
    if (!file) return NULL;
    
    Lyrics* lyrics = (Lyrics*)calloc(1, sizeof(Lyrics));
    lyrics->capacity = 100;
    lyrics->lines = (LyricLine*)calloc(lyrics->capacity, sizeof(LyricLine));
    lyrics->count = 0;
    
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        /* Supprimer le retour à la ligne */
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') line[len-1] = '\0';
        if (len > 1 && line[len-2] == '\r') line[len-2] = '\0';
        
        /* Parser les métadonnées */
        if (strncmp(line, "[ti:", 4) == 0) {
            char* end = strchr(line + 4, ']');
            if (end) {
                *end = '\0';
                lyrics->title = strdup(line + 4);
            }
            continue;
        }
        if (strncmp(line, "[ar:", 4) == 0) {
            char* end = strchr(line + 4, ']');
            if (end) {
                *end = '\0';
                lyrics->artist = strdup(line + 4);
            }
            continue;
        }
        
        /* Parser les lignes de paroles [mm:ss.xx]texte ou [mm:ss:xx]texte */
        if (line[0] == '[' && strlen(line) > 10) {
            int min = 0, sec = 0, centisec = 0;
            char text[1024] = "";
            double timestamp = 0.0;
            
            /* Format [mm:ss.xx] ou [mm:ss:xx] */
            if (sscanf(line, "[%d:%d.%d]%[^\n]", &min, &sec, &centisec, text) >= 3) {
                timestamp = min * 60.0 + sec + centisec / 100.0;
            } else if (sscanf(line, "[%d:%d:%d]%[^\n]", &min, &sec, &centisec, text) >= 3) {
                /* Format avec deux-points pour les centièmes */
                timestamp = min * 60.0 + sec + centisec / 100.0;
            } else if (sscanf(line, "[%d:%d]%[^\n]", &min, &sec, text) >= 2) {
                /* Format simple [mm:ss] */
                timestamp = min * 60.0 + sec;
            } else {
                /* Essayer de trouver le texte après le dernier ] */
                char* text_start = strrchr(line, ']');
                if (text_start && text_start[1]) {
                    strncpy(text, text_start + 1, sizeof(text) - 1);
                    text[sizeof(text) - 1] = '\0';
                    /* Essayer de parser le timestamp */
                    if (sscanf(line, "[%d:%d.%d]", &min, &sec, &centisec) >= 2) {
                        timestamp = min * 60.0 + sec + (centisec / 100.0);
                    }
                }
            }
            
            if (timestamp >= 0 && text[0] != '\0') {
                if (lyrics->count >= lyrics->capacity) {
                    lyrics->capacity *= 2;
                    lyrics->lines = (LyricLine*)realloc(lyrics->lines, 
                                                         lyrics->capacity * sizeof(LyricLine));
                }
                
                lyrics->lines[lyrics->count].timestamp = timestamp;
                lyrics->lines[lyrics->count].text = strdup(text);
                lyrics->count++;
            }
        }
    }
    
    fclose(file);
    
    printf("🎤 Chargé %d lignes de paroles depuis %s\n", lyrics->count, filepath);
    
    return lyrics;
}

static void free_lyrics(Lyrics* lyrics) {
    if (!lyrics) return;
    
    for (int i = 0; i < lyrics->count; i++) {
        free(lyrics->lines[i].text);
    }
    free(lyrics->lines);
    free(lyrics->title);
    free(lyrics->artist);
    free(lyrics);
}

/* Trouver le fichier LRC correspondant à une musique */
static char* find_lyrics_file(const char* music_filepath) {
    if (!music_filepath) return NULL;
    
    /* Essayer plusieurs chemins */
    char lrc_path[1024];
    
    /* 1. Même dossier que la musique avec extension .lrc */
    strncpy(lrc_path, music_filepath, sizeof(lrc_path) - 1);
    char* ext = strrchr(lrc_path, '.');
    if (ext) {
        strcpy(ext, ".lrc");
        if (access(lrc_path, F_OK) == 0) {
            return strdup(lrc_path);
        }
    }
    
    /* 2. Dossier lyrics/ avec le même nom */
    const char* filename = strrchr(music_filepath, '/');
    if (filename) filename++; else filename = music_filepath;
    
    snprintf(lrc_path, sizeof(lrc_path), "lyrics/%s", filename);
    ext = strrchr(lrc_path, '.');
    if (ext) {
        strcpy(ext, ".lrc");
        if (access(lrc_path, F_OK) == 0) {
            return strdup(lrc_path);
        }
    }
    
    /* 3. Dossier lyrics/ de l'application */
    snprintf(lrc_path, sizeof(lrc_path), "lyrics/exemple.lrc");
    if (access(lrc_path, F_OK) == 0) {
        return strdup(lrc_path);
    }
    
    return NULL;
}

/* Mise à jour de l'affichage des paroles */
static gboolean update_lyrics_display(gpointer user_data) {
    KaraokeViewData* data = (KaraokeViewData*)user_data;
    
    if (!data || !data->ctx || !data->ctx->controller || !data->ctx->controller->player) {
        return G_SOURCE_CONTINUE;
    }
    
    AudioPlayer* player = data->ctx->controller->player;
    
    /* Continuer même en pause pour afficher les paroles */
    if (!data->current_lyrics) {
        return G_SOURCE_CONTINUE;
    }
    
    double position = audio_player_get_position(player);
    double duration = audio_player_get_duration(player);
    
    if (position < 0 || duration <= 0) return G_SOURCE_CONTINUE;
    
    /* Trouver la ligne actuelle - recherche binaire pour meilleure performance */
    int new_index = -1;
    if (data->current_lyrics->count > 0) {
        /* Recherche linéaire optimisée */
        for (int i = 0; i < data->current_lyrics->count; i++) {
            double line_time = data->current_lyrics->lines[i].timestamp;
            double next_time = (i + 1 < data->current_lyrics->count) ? 
                               data->current_lyrics->lines[i + 1].timestamp : duration;
            
            if (position >= line_time && position < next_time) {
                new_index = i;
                break;
            }
        }
        
        /* Si on est après la dernière ligne */
        if (new_index == -1 && data->current_lyrics->count > 0) {
            double last_time = data->current_lyrics->lines[data->current_lyrics->count - 1].timestamp;
            if (position >= last_time) {
                new_index = data->current_lyrics->count - 1;
            }
        }
    }
    
    /* Mettre à jour l'affichage si la ligne a changé */
    if (new_index != data->current_line_index) {
        data->current_line_index = new_index;
        
        /* Ligne précédente */
        if (new_index > 0) {
            char prev_markup[1024];
            snprintf(prev_markup, sizeof(prev_markup), 
                    "<span size='large' foreground='#A7A7A7'>%s</span>",
                    data->current_lyrics->lines[new_index - 1].text);
            gtk_label_set_markup(GTK_LABEL(data->prev_line_label), prev_markup);
        } else {
            gtk_label_set_text(GTK_LABEL(data->prev_line_label), "");
        }
        
        /* Ligne actuelle - mise en évidence */
        if (new_index >= 0 && new_index < data->current_lyrics->count) {
            char markup[2048];
            const char* text = data->current_lyrics->lines[new_index].text;
            /* Échapper les caractères HTML spéciaux */
            char escaped[1024];
            int j = 0;
            for (int i = 0; text[i] && j < sizeof(escaped) - 1; i++) {
                if (text[i] == '&') {
                    strcpy(escaped + j, "&amp;");
                    j += 5;
                } else if (text[i] == '<') {
                    strcpy(escaped + j, "&lt;");
                    j += 4;
                } else if (text[i] == '>') {
                    strcpy(escaped + j, "&gt;");
                    j += 4;
                } else {
                    escaped[j++] = text[i];
                }
            }
            escaped[j] = '\0';
            
            snprintf(markup, sizeof(markup), 
                    "<span size='xx-large' weight='bold' foreground='#1DB954'>%s</span>",
                    escaped);
            gtk_label_set_markup(GTK_LABEL(data->current_line_label), markup);
        } else if (new_index == -1) {
            gtk_label_set_markup(GTK_LABEL(data->current_line_label), 
                                "<span size='x-large' foreground='#A7A7A7'>En attente...</span>");
        }
        
        /* Ligne suivante */
        if (new_index >= 0 && new_index + 1 < data->current_lyrics->count) {
            char next_markup[1024];
            snprintf(next_markup, sizeof(next_markup), 
                    "<span size='large' foreground='#A7A7A7'>%s</span>",
                    data->current_lyrics->lines[new_index + 1].text);
            gtk_label_set_markup(GTK_LABEL(data->next_line_label), next_markup);
        } else {
            gtk_label_set_text(GTK_LABEL(data->next_line_label), "");
        }
    }
    
    /* Mettre à jour la progression */
    char progress[64];
    int pos_min = (int)position / 60;
    int pos_sec = (int)position % 60;
    int dur_min = (int)duration / 60;
    int dur_sec = (int)duration % 60;
    snprintf(progress, sizeof(progress), "%02d:%02d / %02d:%02d", 
             pos_min, pos_sec, dur_min, dur_sec);
    gtk_label_set_text(GTK_LABEL(data->progress_label), progress);
    
    return G_SOURCE_CONTINUE;
}

/* Callback: retour à la liste */
static void on_karaoke_back_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    KaraokeViewData* data = (KaraokeViewData*)user_data;
    
    /* Arrêter le timer */
    if (data->update_timer) {
        g_source_remove(data->update_timer);
        data->update_timer = 0;
    }
    
    /* Libérer les paroles */
    if (data->current_lyrics) {
        free_lyrics(data->current_lyrics);
        data->current_lyrics = NULL;
    }
    
    show_song_list(data);
}

/* Callback: lancer le karaoké pour une chanson */
static void on_karaoke_song_activated(GtkListBox* lb, GtkListBoxRow* row, gpointer user_data) {
    (void)lb;
    KaraokeViewData* data = (KaraokeViewData*)user_data;
    
    if (!row) return;
    
    int music_id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "music-id"));
    if (music_id > 0) {
        show_lyrics_view(data, music_id);
    }
}

/* Callback: play/pause dans la vue karaoké */
static void on_karaoke_play_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    KaraokeViewData* data = (KaraokeViewData*)user_data;
    
    if (!data->ctx || !data->ctx->controller || !data->ctx->controller->player) return;
    
    AudioPlayer* player = data->ctx->controller->player;
    
    if (player->state == PLAYER_STATE_PLAYING) {
        audio_player_pause(player);
        gtk_button_set_label(GTK_BUTTON(data->play_button), "▶ Reprendre");
    } else {
        audio_player_play(player);
        gtk_button_set_label(GTK_BUTTON(data->play_button), "⏸ Pause");
    }
}

/* Afficher la liste des chansons */
static void show_song_list(KaraokeViewData* data) {
    gtk_widget_set_visible(data->song_list, TRUE);
    gtk_widget_set_visible(data->lyrics_view, FALSE);
    
    /* Effacer la liste actuelle */
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(data->song_list)) != NULL) {
        if (GTK_IS_LIST_BOX_ROW(child)) {
            gtk_list_box_remove(GTK_LIST_BOX(data->song_list), child);
        } else {
            break;
        }
    }
    
    /* Récupérer les musiques */
    Catalog* catalog = data->ctx->controller->catalog;
    if (!catalog || catalog->count == 0) {
        GtkWidget* empty = gtk_label_new("Aucune musique dans le catalogue.\nImportez des musiques pour utiliser le karaoké.");
        gtk_widget_set_margin_top(empty, 50);
        gtk_widget_add_css_class(empty, "dim-label");
        
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), empty);
        gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_list_box_append(GTK_LIST_BOX(data->song_list), row);
        return;
    }
    
    for (int i = 0; i < catalog->count; i++) {
        Music* m = catalog->musics[i];
        
        GtkWidget* row = gtk_list_box_row_new();
        
        GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
        gtk_widget_set_margin_start(box, 15);
        gtk_widget_set_margin_end(box, 15);
        gtk_widget_set_margin_top(box, 12);
        gtk_widget_set_margin_bottom(box, 12);
        
        GtkWidget* icon = gtk_label_new("🎤");
        PangoAttrList* attrs = pango_attr_list_new();
        pango_attr_list_insert(attrs, pango_attr_scale_new(1.5));
        gtk_label_set_attributes(GTK_LABEL(icon), attrs);
        pango_attr_list_unref(attrs);
        gtk_box_append(GTK_BOX(box), icon);
        
        GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        gtk_widget_set_hexpand(info_box, TRUE);
        
        GtkWidget* title = gtk_label_new(m->title ? m->title : "Sans titre");
        gtk_widget_set_halign(title, GTK_ALIGN_START);
        PangoAttrList* title_attrs = pango_attr_list_new();
        pango_attr_list_insert(title_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
        gtk_label_set_attributes(GTK_LABEL(title), title_attrs);
        pango_attr_list_unref(title_attrs);
        gtk_box_append(GTK_BOX(info_box), title);
        
        GtkWidget* artist = gtk_label_new(m->artist ? m->artist : "Artiste inconnu");
        gtk_widget_set_halign(artist, GTK_ALIGN_START);
        gtk_widget_add_css_class(artist, "dim-label");
        gtk_box_append(GTK_BOX(info_box), artist);
        
        gtk_box_append(GTK_BOX(box), info_box);
        
        /* Indicateur si paroles disponibles */
        char* lrc_path = find_lyrics_file(m->filepath);
        if (lrc_path) {
            GtkWidget* lrc_badge = gtk_label_new("LRC ✓");
            gtk_widget_add_css_class(lrc_badge, "lrc-badge");
            gtk_box_append(GTK_BOX(box), lrc_badge);
            free(lrc_path);
        }
        
        GtkWidget* arrow = gtk_image_new_from_icon_name("go-next-symbolic");
        gtk_widget_set_size_request(arrow, 20, 20);
        gtk_widget_add_css_class(arrow, "dim-label");
        gtk_box_append(GTK_BOX(box), arrow);
        
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);
        g_object_set_data(G_OBJECT(row), "music-id", GINT_TO_POINTER(m->id));
        gtk_list_box_append(GTK_LIST_BOX(data->song_list), row);
    }
}

/* Afficher la vue des paroles */
static void show_lyrics_view(KaraokeViewData* data, int music_id) {
    data->current_music_id = music_id;
    
    /* Récupérer la musique */
    Music* music = catalog_get_music_by_id(data->ctx->controller->catalog, music_id);
    if (!music) return;
    
    /* Chercher le fichier de paroles */
    char* lrc_path = find_lyrics_file(music->filepath);
    
    /* Libérer les anciennes paroles */
    if (data->current_lyrics) {
        free_lyrics(data->current_lyrics);
        data->current_lyrics = NULL;
    }
    
    /* Charger les nouvelles paroles */
    if (lrc_path) {
        data->current_lyrics = load_lyrics(lrc_path);
        free(lrc_path);
    }
    
    /* Mettre à jour le titre */
    char title_text[256];
    snprintf(title_text, sizeof(title_text), "🎤 %s - %s",
             music->artist ? music->artist : "Artiste inconnu",
             music->title ? music->title : "Sans titre");
    gtk_label_set_text(GTK_LABEL(data->song_title_label), title_text);
    
    /* Réinitialiser l'affichage des paroles */
    data->current_line_index = -1;
    gtk_label_set_text(GTK_LABEL(data->prev_line_label), "");
    gtk_label_set_text(GTK_LABEL(data->next_line_label), "");
    
    if (data->current_lyrics && data->current_lyrics->count > 0) {
        gtk_label_set_markup(GTK_LABEL(data->current_line_label), 
                            "<span size='xx-large' foreground='#1DB954'>Appuyez sur Play pour commencer...</span>");
    } else {
        gtk_label_set_markup(GTK_LABEL(data->current_line_label), 
                            "<span size='x-large' foreground='#A7A7A7'>Pas de paroles disponibles pour cette chanson.\n\n"
                            "Placez un fichier .lrc avec le même nom\nque votre fichier audio.</span>");
    }
    
    /* Lancer la musique */
    if (app_controller_play_music(data->ctx->controller, music_id)) {
        main_window_update_player_info(data->ctx, music);
        main_window_update_play_state(data->ctx, PLAYER_STATE_PLAYING);
        gtk_button_set_label(GTK_BUTTON(data->play_button), "⏸ Pause");
    }
    
    /* Démarrer le timer de mise à jour - plus fréquent pour meilleure synchronisation */
    if (data->update_timer) {
        g_source_remove(data->update_timer);
    }
    /* Mise à jour toutes les 50ms pour une synchronisation fluide */
    data->update_timer = g_timeout_add(50, update_lyrics_display, data);
    
    /* Afficher la vue */
    gtk_widget_set_visible(data->song_list, FALSE);
    gtk_widget_set_visible(data->lyrics_view, TRUE);
}

void karaoke_view_show(AppContext* ctx) {
    if (karaoke_data && karaoke_data->main_box) {
        karaoke_data->ctx = ctx;
        show_song_list(karaoke_data);
        return;
    }
    
    karaoke_data = g_malloc0(sizeof(KaraokeViewData));
    karaoke_data->ctx = ctx;
    karaoke_data->current_line_index = -1;
    
    /* Container principal */
    karaoke_data->main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    
    /* ===== LISTE DES CHANSONS ===== */
    karaoke_data->song_list = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(karaoke_data->song_list),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(karaoke_data->song_list, TRUE);
    
    /* Header */
    GtkWidget* header_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_start(header_box, 20);
    gtk_widget_set_margin_end(header_box, 20);
    gtk_widget_set_margin_top(header_box, 20);
    gtk_widget_set_margin_bottom(header_box, 10);
    
    GtkWidget* title = gtk_label_new("🎤 Mode Karaoké");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    PangoAttrList* attrs = pango_attr_list_new();
    pango_attr_list_insert(attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(attrs, pango_attr_scale_new(1.8));
    gtk_label_set_attributes(GTK_LABEL(title), attrs);
    pango_attr_list_unref(attrs);
    gtk_box_append(GTK_BOX(header_box), title);
    
    GtkWidget* subtitle = gtk_label_new("Sélectionnez une chanson pour afficher les paroles");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);
    gtk_widget_add_css_class(subtitle, "dim-label");
    gtk_box_append(GTK_BOX(header_box), subtitle);
    
    gtk_box_append(GTK_BOX(karaoke_data->main_box), header_box);
    gtk_box_append(GTK_BOX(karaoke_data->main_box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    /* Liste */
    GtkWidget* list_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget* listbox = gtk_list_box_new();
    gtk_widget_add_css_class(listbox, "karaoke-list");
    g_signal_connect(listbox, "row-activated", G_CALLBACK(on_karaoke_song_activated), karaoke_data);
    gtk_box_append(GTK_BOX(list_container), listbox);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(karaoke_data->song_list), list_container);
    
    /* Remplacer la référence vers la listbox */
    g_object_set_data(G_OBJECT(karaoke_data->song_list), "listbox", listbox);
    GtkWidget* old_song_list = karaoke_data->song_list;
    karaoke_data->song_list = listbox;
    
    gtk_box_append(GTK_BOX(karaoke_data->main_box), old_song_list);
    
    /* ===== VUE DES PAROLES ===== */
    karaoke_data->lyrics_view = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_visible(karaoke_data->lyrics_view, FALSE);
    gtk_widget_set_vexpand(karaoke_data->lyrics_view, TRUE);
    
    /* Header paroles */
    GtkWidget* lyrics_header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_start(lyrics_header, 20);
    gtk_widget_set_margin_end(lyrics_header, 20);
    gtk_widget_set_margin_top(lyrics_header, 15);
    gtk_widget_set_margin_bottom(lyrics_header, 15);
    
    karaoke_data->back_button = gtk_button_new_with_label("⬅ Retour");
    gtk_widget_add_css_class(karaoke_data->back_button, "secondary-button");
    g_signal_connect(karaoke_data->back_button, "clicked", G_CALLBACK(on_karaoke_back_clicked), karaoke_data);
    gtk_box_append(GTK_BOX(lyrics_header), karaoke_data->back_button);
    
    karaoke_data->song_title_label = gtk_label_new("");
    gtk_widget_set_hexpand(karaoke_data->song_title_label, TRUE);
    gtk_widget_set_halign(karaoke_data->song_title_label, GTK_ALIGN_START);
    PangoAttrList* song_attrs = pango_attr_list_new();
    pango_attr_list_insert(song_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(song_attrs, pango_attr_scale_new(1.2));
    gtk_label_set_attributes(GTK_LABEL(karaoke_data->song_title_label), song_attrs);
    pango_attr_list_unref(song_attrs);
    gtk_box_append(GTK_BOX(lyrics_header), karaoke_data->song_title_label);
    
    karaoke_data->play_button = gtk_button_new_with_label("⏸ Pause");
    gtk_widget_add_css_class(karaoke_data->play_button, "spotify-button");
    g_signal_connect(karaoke_data->play_button, "clicked", G_CALLBACK(on_karaoke_play_clicked), karaoke_data);
    gtk_box_append(GTK_BOX(lyrics_header), karaoke_data->play_button);
    
    gtk_box_append(GTK_BOX(karaoke_data->lyrics_view), lyrics_header);
    gtk_box_append(GTK_BOX(karaoke_data->lyrics_view), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    /* Zone des paroles */
    GtkWidget* lyrics_area = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_vexpand(lyrics_area, TRUE);
    gtk_widget_set_valign(lyrics_area, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_start(lyrics_area, 50);
    gtk_widget_set_margin_end(lyrics_area, 50);
    gtk_widget_set_margin_top(lyrics_area, 50);
    gtk_widget_set_margin_bottom(lyrics_area, 50);
    
    /* Ligne précédente */
    karaoke_data->prev_line_label = gtk_label_new("");
    gtk_widget_add_css_class(karaoke_data->prev_line_label, "karaoke-prev");
    PangoAttrList* prev_attrs = pango_attr_list_new();
    pango_attr_list_insert(prev_attrs, pango_attr_scale_new(1.2));
    gtk_label_set_attributes(GTK_LABEL(karaoke_data->prev_line_label), prev_attrs);
    pango_attr_list_unref(prev_attrs);
    gtk_box_append(GTK_BOX(lyrics_area), karaoke_data->prev_line_label);
    
    /* Ligne actuelle */
    karaoke_data->current_line_label = gtk_label_new("");
    gtk_widget_add_css_class(karaoke_data->current_line_label, "karaoke-current");
    gtk_label_set_wrap(GTK_LABEL(karaoke_data->current_line_label), TRUE);
    gtk_label_set_justify(GTK_LABEL(karaoke_data->current_line_label), GTK_JUSTIFY_CENTER);
    gtk_box_append(GTK_BOX(lyrics_area), karaoke_data->current_line_label);
    
    /* Ligne suivante */
    karaoke_data->next_line_label = gtk_label_new("");
    gtk_widget_add_css_class(karaoke_data->next_line_label, "karaoke-next");
    PangoAttrList* next_attrs = pango_attr_list_new();
    pango_attr_list_insert(next_attrs, pango_attr_scale_new(1.2));
    gtk_label_set_attributes(GTK_LABEL(karaoke_data->next_line_label), next_attrs);
    pango_attr_list_unref(next_attrs);
    gtk_box_append(GTK_BOX(lyrics_area), karaoke_data->next_line_label);
    
    gtk_box_append(GTK_BOX(karaoke_data->lyrics_view), lyrics_area);
    
    /* Barre de progression */
    GtkWidget* progress_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign(progress_bar, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_bottom(progress_bar, 20);
    
    karaoke_data->progress_label = gtk_label_new("00:00 / 00:00");
    gtk_widget_add_css_class(karaoke_data->progress_label, "dim-label");
    gtk_box_append(GTK_BOX(progress_bar), karaoke_data->progress_label);
    
    gtk_box_append(GTK_BOX(karaoke_data->lyrics_view), progress_bar);
    
    gtk_box_append(GTK_BOX(karaoke_data->main_box), karaoke_data->lyrics_view);
    
    /* Initialiser avec la liste des chansons */
    show_song_list(karaoke_data);
}

void karaoke_view_refresh(AppContext* ctx) {
    if (karaoke_data) {
        karaoke_data->ctx = ctx;
        if (gtk_widget_get_visible(karaoke_data->song_list)) {
            show_song_list(karaoke_data);
        }
    }
}

GtkWidget* karaoke_view_get_widget(void) {
    return karaoke_data ? karaoke_data->main_box : NULL;
}
