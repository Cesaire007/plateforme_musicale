
#include "view/main_window.h"
#include "view/view_callbacks.h"
#include "view/playlist_view.h"
#include "view/karaoke_view.h"
#include "view/artist_view.h"
#include "view/album_view.h"
#include "view/genre_view.h"
#include <stdio.h>

/* Prototypes */
static GtkWidget* create_sidebar(AppContext* ctx);
static GtkWidget* create_toolbar(AppContext* ctx);
static GtkWidget* create_music_list(AppContext* ctx);
static GtkWidget* create_player_controls(AppContext* ctx);
static void load_css(void);
static gboolean update_progress_callback(gpointer data);
static void on_position_update(double position, double duration, void* user_data);

/* Callback pour mise à jour de la progression */
static gboolean update_progress_callback(gpointer data) {
    AppContext* ctx = (AppContext*)data;
    
    if (!ctx || !ctx->controller || !ctx->controller->player) {
        return G_SOURCE_REMOVE;
    }
    
    AudioPlayer* player = ctx->controller->player;
    
    if (player->state == PLAYER_STATE_PLAYING) {
        double position = audio_player_get_position(player);
        double duration = audio_player_get_duration(player);
        
        if (position >= 0 && duration > 0) {
            main_window_update_progress(ctx, position, duration);
        }
    }
    
    return G_SOURCE_CONTINUE;
}

/* Callback de position du player */
static void on_position_update(double position, double duration, void* user_data) {
    AppContext* ctx = (AppContext*)user_data;
    if (ctx && !ctx->is_dragging_progress) {
        main_window_update_progress(ctx, position, duration);
    }
}

static void load_css(void) {
    GtkCssProvider* provider = gtk_css_provider_new();
    GFile* css_file = g_file_new_for_path("data/style.css");
    
    if (g_file_query_exists(css_file, NULL)) {
        gtk_css_provider_load_from_file(provider, css_file);
        gtk_style_context_add_provider_for_display(
            gdk_display_get_default(),
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    }
    g_object_unref(css_file);
}

AppContext* main_window_create(GtkApplication* app, AppController* controller) {
    AppContext* ctx = (AppContext*)g_malloc0(sizeof(AppContext));
    ctx->app = app;
    ctx->controller = controller;
    
    /* Charger le CSS */
    load_css();
    
    /* Fenêtre principale */
    ctx->window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(ctx->window), "🎵 MusiCatalog - Lecteur Audio");
    gtk_window_set_default_size(GTK_WINDOW(ctx->window), 1280, 800);
    gtk_widget_add_css_class(ctx->window, "main-window");
    
    /* Box principale (verticale) */
    GtkWidget* main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_child(GTK_WINDOW(ctx->window), main_box);
    
    /* Toolbar */
    GtkWidget* toolbar = create_toolbar(ctx);
    gtk_box_append(GTK_BOX(main_box), toolbar);
    
    /* Paned (sidebar + contenu) */
    GtkWidget* paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_append(GTK_BOX(main_box), paned);
    gtk_widget_set_vexpand(paned, TRUE);
    
    /* Sidebar */
    GtkWidget* sidebar = create_sidebar(ctx);
    gtk_paned_set_start_child(GTK_PANED(paned), sidebar);
    gtk_paned_set_shrink_start_child(GTK_PANED(paned), FALSE);
    gtk_paned_set_resize_start_child(GTK_PANED(paned), FALSE);
    
    /* Zone de contenu avec Stack */
    ctx->content_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(ctx->content_stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(ctx->content_stack), 200);
    
    /* Vue Catalogue (liste des musiques) */
    ctx->content_area = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_margin_start(ctx->content_area, 10);
    gtk_widget_set_margin_end(ctx->content_area, 10);
    gtk_widget_set_margin_top(ctx->content_area, 10);
    
    GtkWidget* music_list = create_music_list(ctx);
    gtk_box_append(GTK_BOX(ctx->content_area), music_list);
    gtk_widget_set_vexpand(music_list, TRUE);
    
    gtk_stack_add_named(GTK_STACK(ctx->content_stack), ctx->content_area, "catalog");
    
    /* Vue Artistes */
    artist_view_show(ctx);
    GtkWidget* artist_widget = artist_view_get_widget();
    if (artist_widget) {
        gtk_stack_add_named(GTK_STACK(ctx->content_stack), artist_widget, "artists");
        printf("✅ Vue artistes ajoutée au stack\n");
    }
    
    /* Vue Albums */
    album_view_show(ctx);
    GtkWidget* album_widget = album_view_get_widget();
    if (album_widget) {
        gtk_stack_add_named(GTK_STACK(ctx->content_stack), album_widget, "albums");
        printf("✅ Vue albums ajoutée au stack\n");
    }
    
    /* Vue Genres */
    genre_view_show(ctx);
    GtkWidget* genre_widget = genre_view_get_widget();
    if (genre_widget) {
        gtk_stack_add_named(GTK_STACK(ctx->content_stack), genre_widget, "genres");
        printf("✅ Vue genres ajoutée au stack\n");
    }
    
    /* Vue Playlists */
    playlist_view_show(ctx);
    GtkWidget* playlist_widget = playlist_view_get_widget();
    if (playlist_widget) {
        gtk_stack_add_named(GTK_STACK(ctx->content_stack), playlist_widget, "playlists");
        printf("✅ Vue playlists ajoutée au stack\n");
    }
    
    /* Vue Karaoké */
    karaoke_view_show(ctx);
    GtkWidget* karaoke_widget = karaoke_view_get_widget();
    if (karaoke_widget) {
        gtk_stack_add_named(GTK_STACK(ctx->content_stack), karaoke_widget, "karaoke");
        printf("✅ Vue karaoké ajoutée au stack\n");
    }
    
    gtk_paned_set_end_child(GTK_PANED(paned), ctx->content_stack);
    gtk_paned_set_shrink_end_child(GTK_PANED(paned), FALSE);
    gtk_paned_set_position(GTK_PANED(paned), 220);
    
    /* Contrôles du lecteur */
    GtkWidget* player = create_player_controls(ctx);
    gtk_box_append(GTK_BOX(main_box), player);
    
    /* Barre de statut */
    ctx->statusbar = gtk_label_new("Prêt");
    gtk_widget_set_halign(ctx->statusbar, GTK_ALIGN_START);
    gtk_widget_set_margin_start(ctx->statusbar, 10);
    gtk_widget_set_margin_bottom(ctx->statusbar, 5);
    gtk_widget_add_css_class(ctx->statusbar, "dim-label");
    gtk_box_append(GTK_BOX(main_box), ctx->statusbar);
    
    /* Configurer les callbacks du player */
    if (ctx->controller && ctx->controller->player) {
        audio_player_set_position_callback(ctx->controller->player, on_position_update, ctx);
    }
    
    /* Timer pour mise à jour de la progression (toutes les 250ms) */
    ctx->progress_update_id = g_timeout_add(250, update_progress_callback, ctx);
    
    /* Charger les données */
    main_window_refresh_music_list(ctx);
    
    /* Afficher la vue catalogue par défaut */
    gtk_stack_set_visible_child_name(GTK_STACK(ctx->content_stack), "catalog");
    
    return ctx;
}

static GtkWidget* create_toolbar(AppContext* ctx) {
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_margin_start(box, 15);
    gtk_widget_set_margin_end(box, 15);
    gtk_widget_set_margin_top(box, 12);
    gtk_widget_set_margin_bottom(box, 12);
    gtk_widget_add_css_class(box, "toolbar");
    
    /* Bouton Importer (Icon only for cleaner look, or Icon + Label) */
    /* Pour simplifier et faire "pro", on utilise une icône standard + tooltip */
    ctx->import_button = gtk_button_new_from_icon_name("document-open");
    gtk_widget_add_css_class(ctx->import_button, "flat-button");
    gtk_widget_set_tooltip_text(ctx->import_button, "Importer des musiques");
    gtk_box_append(GTK_BOX(box), ctx->import_button);
    g_signal_connect(ctx->import_button, "clicked", G_CALLBACK(on_import_clicked), ctx);
    
    /* Bouton Nouvelle Playlist */
    ctx->playlist_button = gtk_button_new_from_icon_name("list-add");
    gtk_widget_add_css_class(ctx->playlist_button, "flat-button");
    gtk_widget_set_tooltip_text(ctx->playlist_button, "Nouvelle Playlist");
    gtk_box_append(GTK_BOX(box), ctx->playlist_button);
    g_signal_connect(ctx->playlist_button, "clicked", G_CALLBACK(on_playlist_clicked), ctx);
    
    /* Bouton Ajouter à Playlist (avec icône) */
    ctx->add_to_playlist_button = gtk_button_new();
    GtkWidget* btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget* btn_icon = gtk_image_new_from_icon_name("list-add");
    GtkWidget* btn_label = gtk_label_new("Ajouter à Playlist");
    gtk_box_append(GTK_BOX(btn_box), btn_icon);
    gtk_box_append(GTK_BOX(btn_box), btn_label);
    gtk_button_set_child(GTK_BUTTON(ctx->add_to_playlist_button), btn_box);
    
    gtk_widget_add_css_class(ctx->add_to_playlist_button, "secondary-button");
    gtk_box_append(GTK_BOX(box), ctx->add_to_playlist_button);
    g_signal_connect(ctx->add_to_playlist_button, "clicked", G_CALLBACK(on_add_to_playlist_clicked), ctx);

    /* Bouton Modifier */
    ctx->edit_button = gtk_button_new();
    GtkWidget* edit_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget* edit_icon = gtk_image_new_from_icon_name("document-edit");
    GtkWidget* edit_label = gtk_label_new("Modifier");
    gtk_box_append(GTK_BOX(edit_box), edit_icon);
    gtk_box_append(GTK_BOX(edit_box), edit_label);
    gtk_button_set_child(GTK_BUTTON(ctx->edit_button), edit_box);
    
    gtk_widget_add_css_class(ctx->edit_button, "secondary-button");
    gtk_widget_set_tooltip_text(ctx->edit_button, "Modifier les informations de la musique");
    gtk_box_append(GTK_BOX(box), ctx->edit_button);
    g_signal_connect(ctx->edit_button, "clicked", G_CALLBACK(on_edit_music_clicked), ctx);
    
    /* Bouton Supprimer (avec icône et label) */
    ctx->delete_button = gtk_button_new();
    GtkWidget* del_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget* del_icon = gtk_image_new_from_icon_name("user-trash");
    GtkWidget* del_label = gtk_label_new("Supprimer");
    gtk_box_append(GTK_BOX(del_box), del_icon);
    gtk_box_append(GTK_BOX(del_box), del_label);
    gtk_button_set_child(GTK_BUTTON(ctx->delete_button), del_box);
    
    gtk_widget_add_css_class(ctx->delete_button, "destructive-action");
    gtk_widget_set_tooltip_text(ctx->delete_button, "Supprimer la musique sélectionnée (Catalogue et BDD)");
    gtk_box_append(GTK_BOX(box), ctx->delete_button);
    g_signal_connect(ctx->delete_button, "clicked", G_CALLBACK(on_delete_music), ctx);
    
    /* Spacer */
    GtkWidget* spacer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_hexpand(spacer, TRUE);
    gtk_box_append(GTK_BOX(box), spacer);
    
    /* Recherche */
    ctx->search_entry = gtk_search_entry_new();
    gtk_widget_set_size_request(ctx->search_entry, 300, -1);
    /* GtkSearchEntry n'a pas de placeholder_text, on utilise le tooltip */
    gtk_widget_set_tooltip_text(ctx->search_entry, "Rechercher titres, artistes, albums...");
    gtk_box_append(GTK_BOX(box), ctx->search_entry);
    g_signal_connect(ctx->search_entry, "search-changed", G_CALLBACK(on_search_changed), ctx);
    
    ctx->theme_button = NULL;
    /* Theme button removed as requested */
    
    return box;
}

static GtkWidget* create_sidebar(AppContext* ctx) {
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(box, 200, -1);
    gtk_widget_add_css_class(box, "sidebar");
    
    /* Titre */
    GtkWidget* logo_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_margin_start(logo_box, 15);
    gtk_widget_set_margin_top(logo_box, 20);
    gtk_widget_set_margin_bottom(logo_box, 20);
    
    GtkWidget* logo = gtk_image_new_from_icon_name("audio-x-generic");
    gtk_image_set_icon_size(GTK_IMAGE(logo), GTK_ICON_SIZE_LARGE);
    gtk_widget_set_size_request(logo, 32, 32);
    gtk_box_append(GTK_BOX(logo_box), logo);
    
    GtkWidget* title = gtk_label_new("MusiCatalog");
    PangoAttrList* title_attrs = pango_attr_list_new();
    pango_attr_list_insert(title_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    pango_attr_list_insert(title_attrs, pango_attr_scale_new(1.3));
    gtk_label_set_attributes(GTK_LABEL(title), title_attrs);
    pango_attr_list_unref(title_attrs);
    gtk_box_append(GTK_BOX(logo_box), title);
    
    gtk_box_append(GTK_BOX(box), logo_box);
    
    /* Séparateur */
    gtk_box_append(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    
    /* Label Navigation */
    GtkWidget* nav_label = gtk_label_new("NAVIGATION");
    gtk_widget_set_halign(nav_label, GTK_ALIGN_START);
    gtk_widget_set_margin_start(nav_label, 15);
    gtk_widget_set_margin_top(nav_label, 15);
    gtk_widget_set_margin_bottom(nav_label, 8);
    gtk_widget_add_css_class(nav_label, "dim-label");
    PangoAttrList* nav_attrs = pango_attr_list_new();
    pango_attr_list_insert(nav_attrs, pango_attr_scale_new(0.8));
    pango_attr_list_insert(nav_attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    gtk_label_set_attributes(GTK_LABEL(nav_label), nav_attrs);
    pango_attr_list_unref(nav_attrs);
    gtk_box_append(GTK_BOX(box), nav_label);
    
    /* ListBox de navigation */
    ctx->sidebar_list = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(ctx->sidebar_list), GTK_SELECTION_SINGLE);
    gtk_widget_add_css_class(ctx->sidebar_list, "navigation-list");
    
    const char* labels[] = {"Catalogue", "Artistes", "Albums", "Genres", "Playlists", "Karaoké"};
    const char* icon_names[] = {"folder-music", "system-users", "media-optical", "emblem-music-symbolic", "view-list", "audio-input-microphone"};
    const char* view_names[] = {"catalog", "artists", "albums", "genres", "playlists", "karaoke"};
    
    for (int i = 0; i < 6; i++) {
        GtkWidget* row = gtk_list_box_row_new();
        gtk_widget_add_css_class(row, "nav-row");
        
        GtkWidget* item_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_widget_set_margin_start(item_box, 15);
        gtk_widget_set_margin_end(item_box, 10);
        gtk_widget_set_margin_top(item_box, 10);
        gtk_widget_set_margin_bottom(item_box, 10);
        
        /* Icône GTK */
        GtkWidget* icon = gtk_image_new_from_icon_name(icon_names[i]);
        gtk_image_set_icon_size(GTK_IMAGE(icon), GTK_ICON_SIZE_LARGE);
        gtk_widget_set_size_request(icon, 20, 20);
        gtk_box_append(GTK_BOX(item_box), icon);
        
        /* Label texte */
        GtkWidget* item_label = gtk_label_new(labels[i]);
        gtk_widget_set_halign(item_label, GTK_ALIGN_START);
        gtk_widget_set_hexpand(item_label, TRUE);
        gtk_box_append(GTK_BOX(item_box), item_label);
        
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), item_box);
        g_object_set_data(G_OBJECT(row), "view-name", (gpointer)view_names[i]);
        gtk_list_box_append(GTK_LIST_BOX(ctx->sidebar_list), row);
    }
    
    g_signal_connect(ctx->sidebar_list, "row-activated", G_CALLBACK(on_sidebar_row_activated), ctx);
    
    /* Sélectionner la première ligne par défaut */
    GtkListBoxRow* first_row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(ctx->sidebar_list), 0);
    if (first_row) {
        gtk_list_box_select_row(GTK_LIST_BOX(ctx->sidebar_list), first_row);
    }
    
    gtk_box_append(GTK_BOX(box), ctx->sidebar_list);
    
    /* Spacer */
    GtkWidget* spacer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(spacer, TRUE);
    gtk_box_append(GTK_BOX(box), spacer);
    
    /* Info en bas */
    GtkWidget* info_label = gtk_label_new("Music Catalog © 2026 Divin - Marco - ESIEA");
    gtk_widget_set_margin_start(info_label, 15);
    gtk_widget_set_margin_bottom(info_label, 15);
    gtk_widget_set_halign(info_label, GTK_ALIGN_START);
    gtk_widget_add_css_class(info_label, "dim-label");
    PangoAttrList* info_attrs = pango_attr_list_new();
    pango_attr_list_insert(info_attrs, pango_attr_scale_new(0.8));
    gtk_label_set_attributes(GTK_LABEL(info_label), info_attrs);
    pango_attr_list_unref(info_attrs);
    gtk_box_append(GTK_BOX(box), info_label);
    
    return box;
}

static GtkWidget* create_music_list(AppContext* ctx) {
    GtkWidget* scrolled = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    
    /* Créer le modèle (list store) avec toutes les colonnes */
    ctx->music_list_store = gtk_list_store_new(9,
        G_TYPE_INT,      /* ID */
        G_TYPE_STRING,   /* Titre */
        G_TYPE_STRING,   /* Artiste */
        G_TYPE_STRING,   /* Album */
        G_TYPE_STRING,   /* Genre */
        G_TYPE_STRING,   /* Durée */
        G_TYPE_STRING,   /* Format */
        G_TYPE_INT,      /* Année */
        G_TYPE_INT       /* Lectures */
    );
    
    /* Tree View */
    ctx->music_tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(ctx->music_list_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(ctx->music_tree_view), TRUE);
    gtk_tree_view_set_enable_search(GTK_TREE_VIEW(ctx->music_tree_view), TRUE);
    gtk_widget_add_css_class(ctx->music_tree_view, "music-list");
    
    /* Colonnes améliorées avec plus d'informations */
    const char* cols[] = {"#", "Titre", "Artiste", "Album", "Genre", "Durée", "Format", "Année", "Lectures"};
    int col_widths[] = {40, 280, 200, 200, 120, 70, 70, 60, 70};
    
    for (int i = 0; i < 9; i++) {
        GtkCellRenderer* renderer = gtk_cell_renderer_text_new();
        g_object_set(renderer, "ellipsize", PANGO_ELLIPSIZE_END, NULL);
        
        GtkTreeViewColumn* column = gtk_tree_view_column_new_with_attributes(
            cols[i], renderer, "text", i, NULL);
        gtk_tree_view_column_set_resizable(column, TRUE);
        gtk_tree_view_column_set_sort_column_id(column, i);
        gtk_tree_view_column_set_min_width(column, col_widths[i]);
        gtk_tree_view_append_column(GTK_TREE_VIEW(ctx->music_tree_view), column);
    }
    
    /* Double-clic pour jouer */
    g_signal_connect(ctx->music_tree_view, "row-activated",
                    G_CALLBACK(on_music_double_clicked), ctx);
    
    /* Sélection */
    GtkTreeSelection* selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(ctx->music_tree_view));
    g_signal_connect(selection, "changed", G_CALLBACK(on_music_selected), ctx);
    
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), ctx->music_tree_view);
    
    return scrolled;
}

static GtkWidget* create_player_controls(AppContext* ctx) {
    GtkWidget* player_bar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(player_bar, 20);
    gtk_widget_set_margin_end(player_bar, 20);
    gtk_widget_set_margin_top(player_bar, 15);
    gtk_widget_set_margin_bottom(player_bar, 15);
    gtk_widget_add_css_class(player_bar, "player-bar");
    
    /* Ligne supérieure: Info + Barre de progression */
    GtkWidget* top_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    
    /* Info musique (gauche) */
    GtkWidget* info_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_size_request(info_box, 250, -1);
    
    /* Album art placeholder */
    ctx->album_art = gtk_image_new_from_icon_name("audio-x-generic");
    gtk_image_set_icon_size(GTK_IMAGE(ctx->album_art), GTK_ICON_SIZE_LARGE);
    gtk_widget_set_size_request(ctx->album_art, 48, 48);
    gtk_box_append(GTK_BOX(info_box), ctx->album_art);
    
    ctx->player_info_label = gtk_label_new("Aucune musique sélectionnée");
    gtk_label_set_ellipsize(GTK_LABEL(ctx->player_info_label), PANGO_ELLIPSIZE_END);
    gtk_widget_set_halign(ctx->player_info_label, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(info_box), ctx->player_info_label);
    
    gtk_box_append(GTK_BOX(top_row), info_box);
    
    /* Zone centrale: Contrôles + Progression */
    GtkWidget* center_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(center_box, TRUE);
    
    /* Boutons de contrôle */
    GtkWidget* controls = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(controls, GTK_ALIGN_CENTER);
    
    /* Shuffle */
    ctx->shuffle_button = gtk_toggle_button_new();
    gtk_button_set_icon_name(GTK_BUTTON(ctx->shuffle_button), "media-playlist-shuffle");
    gtk_widget_add_css_class(ctx->shuffle_button, "icon-button");
    gtk_widget_set_tooltip_text(ctx->shuffle_button, "Lecture aléatoire");
    gtk_box_append(GTK_BOX(controls), ctx->shuffle_button);
    g_signal_connect(ctx->shuffle_button, "toggled", G_CALLBACK(on_shuffle_toggled), ctx);
    
    /* Previous */
    ctx->prev_button = gtk_button_new_from_icon_name("media-skip-backward");
    gtk_widget_add_css_class(ctx->prev_button, "icon-button");
    gtk_widget_set_tooltip_text(ctx->prev_button, "Précédent");
    gtk_box_append(GTK_BOX(controls), ctx->prev_button);
    g_signal_connect(ctx->prev_button, "clicked", G_CALLBACK(on_prev_clicked), ctx);
    
    /* Play */
    ctx->play_button = gtk_button_new_from_icon_name("media-playback-start");
    gtk_widget_add_css_class(ctx->play_button, "play-button");
    gtk_widget_set_size_request(ctx->play_button, 48, 48); /* Plus grand */
    gtk_widget_set_tooltip_text(ctx->play_button, "Lecture");
    gtk_box_append(GTK_BOX(controls), ctx->play_button);
    g_signal_connect(ctx->play_button, "clicked", G_CALLBACK(on_play_clicked), ctx);
    
    /* Pause */
    ctx->pause_button = gtk_button_new_from_icon_name("media-playback-pause");
    gtk_widget_add_css_class(ctx->pause_button, "icon-button");
    gtk_widget_set_size_request(ctx->pause_button, 48, 48); /* Plus grand */
    gtk_widget_set_tooltip_text(ctx->pause_button, "Pause");
    gtk_box_append(GTK_BOX(controls), ctx->pause_button);
    g_signal_connect(ctx->pause_button, "clicked", G_CALLBACK(on_pause_clicked), ctx);
    
    /* Stop */
    ctx->stop_button = gtk_button_new_from_icon_name("media-playback-stop");
    gtk_widget_add_css_class(ctx->stop_button, "icon-button");
    gtk_widget_set_tooltip_text(ctx->stop_button, "Arrêter");
    gtk_box_append(GTK_BOX(controls), ctx->stop_button);
    g_signal_connect(ctx->stop_button, "clicked", G_CALLBACK(on_stop_clicked), ctx);
    
    /* Next */
    ctx->next_button = gtk_button_new_from_icon_name("media-skip-forward");
    gtk_widget_add_css_class(ctx->next_button, "icon-button");
    gtk_widget_set_tooltip_text(ctx->next_button, "Suivant");
    gtk_box_append(GTK_BOX(controls), ctx->next_button);
    g_signal_connect(ctx->next_button, "clicked", G_CALLBACK(on_next_clicked), ctx);
    
    /* Repeat */
    ctx->repeat_button = gtk_button_new_from_icon_name("media-playlist-repeat");
    gtk_widget_add_css_class(ctx->repeat_button, "icon-button");
    gtk_widget_set_tooltip_text(ctx->repeat_button, "Répétition");
    gtk_box_append(GTK_BOX(controls), ctx->repeat_button);
    g_signal_connect(ctx->repeat_button, "clicked", G_CALLBACK(on_repeat_clicked), ctx);
    
    gtk_box_append(GTK_BOX(center_box), controls);
    
    /* Barre de progression avec temps */
    GtkWidget* progress_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    
    ctx->time_label = gtk_label_new("00:00");
    gtk_widget_add_css_class(ctx->time_label, "dim-label");
    gtk_widget_set_size_request(ctx->time_label, 50, -1);
    gtk_box_append(GTK_BOX(progress_box), ctx->time_label);
    
    ctx->progress_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 0.1);
    gtk_scale_set_draw_value(GTK_SCALE(ctx->progress_scale), FALSE);
    gtk_widget_set_hexpand(ctx->progress_scale, TRUE);
    gtk_widget_add_css_class(ctx->progress_scale, "progress-bar");
    gtk_box_append(GTK_BOX(progress_box), ctx->progress_scale);
    
    /* Gestionnaire de clic pour le seek */
    GtkGesture* click_gesture = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(click_gesture), GDK_BUTTON_PRIMARY);
    g_signal_connect(click_gesture, "pressed", G_CALLBACK(on_progress_press), ctx);
    g_signal_connect(click_gesture, "released", G_CALLBACK(on_progress_release), ctx);
    gtk_widget_add_controller(ctx->progress_scale, GTK_EVENT_CONTROLLER(click_gesture));
    
    g_signal_connect(ctx->progress_scale, "value-changed", G_CALLBACK(on_progress_changed), ctx);
    
    GtkWidget* duration_label = gtk_label_new("00:00");
    gtk_widget_add_css_class(duration_label, "dim-label");
    gtk_widget_set_size_request(duration_label, 50, -1);
    g_object_set_data(G_OBJECT(ctx->progress_scale), "duration-label", duration_label);
    gtk_box_append(GTK_BOX(progress_box), duration_label);
    
    gtk_box_append(GTK_BOX(center_box), progress_box);
    gtk_box_append(GTK_BOX(top_row), center_box);
    
    /* Volume (droite) */
    GtkWidget* volume_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_size_request(volume_box, 150, -1);
    gtk_widget_set_halign(volume_box, GTK_ALIGN_END);
    
    GtkWidget* volume_icon = gtk_image_new_from_icon_name("audio-volume-high");
    gtk_box_append(GTK_BOX(volume_box), volume_icon);
    
    ctx->volume_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
    gtk_scale_set_draw_value(GTK_SCALE(ctx->volume_scale), FALSE);
    gtk_range_set_value(GTK_RANGE(ctx->volume_scale), 80);
    gtk_widget_set_size_request(ctx->volume_scale, 100, -1);
    g_signal_connect(ctx->volume_scale, "value-changed", G_CALLBACK(on_volume_changed), ctx);
    gtk_box_append(GTK_BOX(volume_box), ctx->volume_scale);
    
    gtk_box_append(GTK_BOX(top_row), volume_box);
    gtk_box_append(GTK_BOX(player_bar), top_row);
    
    return player_bar;
}

void main_window_refresh_music_list(AppContext* ctx) {
    if (!ctx || !ctx->controller) return;
    
    gtk_list_store_clear(ctx->music_list_store);
    
    Catalog* catalog = app_controller_get_current_catalog(ctx->controller);
    if (!catalog) return;
    
    for (int i = 0; i < catalog->count; i++) {
        Music* m = catalog->musics[i];
        
        char duration_str[16];
        music_format_duration(m->duration, duration_str, sizeof(duration_str));
        
        GtkTreeIter iter;
        gtk_list_store_append(ctx->music_list_store, &iter);
        gtk_list_store_set(ctx->music_list_store, &iter,
            0, m->id,
            1, m->title ? m->title : "Sans titre",
            2, m->artist ? m->artist : "Artiste inconnu",
            3, m->album ? m->album : "",
            4, m->genre ? m->genre : "Non spécifié",
            5, duration_str,
            6, m->format ? m->format : "",
            7, m->year,
            8, m->play_count,
            -1);
    }
    
    char status[256];
    snprintf(status, sizeof(status), "📀 %d musiques dans le catalogue", catalog->count);
    main_window_set_status(ctx, status);
}

void main_window_set_status(AppContext* ctx, const char* message) {
    if (ctx && ctx->statusbar && message) {
        gtk_label_set_text(GTK_LABEL(ctx->statusbar), message);
    }
}

void main_window_update_player_info(AppContext* ctx, Music* music) {
    if (!ctx || !ctx->player_info_label) return;
    
    if (!music) {
        gtk_label_set_text(GTK_LABEL(ctx->player_info_label), "Aucune musique sélectionnée");
        return;
    }
    
    char info[512];
    snprintf(info, sizeof(info), "<b>%s</b>\n<span size='small'>%s</span>",
             music->title ? music->title : "Sans titre",
             music->artist ? music->artist : "Artiste inconnu");
    
    gtk_label_set_markup(GTK_LABEL(ctx->player_info_label), info);
    
    /* Reset progress on new song */
    if (ctx->progress_scale) {
        g_signal_handlers_block_by_func(ctx->progress_scale, on_progress_changed, ctx);
        gtk_range_set_value(GTK_RANGE(ctx->progress_scale), 0.0);
        g_signal_handlers_unblock_by_func(ctx->progress_scale, on_progress_changed, ctx);
    }
    if (ctx->time_label) {
        gtk_label_set_text(GTK_LABEL(ctx->time_label), "00:00");
    }
}

void main_window_update_progress(AppContext* ctx, double position, double duration) {
    if (!ctx || !ctx->progress_scale || !ctx->time_label) return;
    
    /* Mettre à jour la barre seulement si on ne la drag pas */
    if (!ctx->is_dragging_progress && duration > 0) {
        double percent = (position / duration) * 100.0;
        g_signal_handlers_block_by_func(ctx->progress_scale, on_progress_changed, ctx);
        gtk_range_set_value(GTK_RANGE(ctx->progress_scale), percent);
        g_signal_handlers_unblock_by_func(ctx->progress_scale, on_progress_changed, ctx);
    }
    
    /* Mettre à jour les labels de temps */
    int pos_min = (int)position / 60;
    int pos_sec = (int)position % 60;
    int dur_min = (int)duration / 60;
    int dur_sec = (int)duration % 60;
    
    char pos_str[16];
    snprintf(pos_str, sizeof(pos_str), "%02d:%02d", pos_min, pos_sec);
    gtk_label_set_text(GTK_LABEL(ctx->time_label), pos_str);
    
    /* Mettre à jour le label de durée */
    GtkWidget* duration_label = g_object_get_data(G_OBJECT(ctx->progress_scale), "duration-label");
    if (duration_label) {
        char dur_str[16];
        snprintf(dur_str, sizeof(dur_str), "%02d:%02d", dur_min, dur_sec);
        gtk_label_set_text(GTK_LABEL(duration_label), dur_str);
    }
}

void main_window_update_play_state(AppContext* ctx, PlayerState state) {
    if (!ctx) return;
    
    gtk_widget_set_sensitive(ctx->play_button, state != PLAYER_STATE_PLAYING);
    gtk_widget_set_sensitive(ctx->pause_button, state == PLAYER_STATE_PLAYING);
    gtk_widget_set_sensitive(ctx->stop_button, state != PLAYER_STATE_STOPPED);
}

void main_window_show_view(AppContext* ctx, const char* view_name) {
    if (!ctx || !ctx->content_stack || !view_name) return;
    
    gtk_stack_set_visible_child_name(GTK_STACK(ctx->content_stack), view_name);
    
    /* Rafraîchir la vue si nécessaire */
    if (strcmp(view_name, "playlists") == 0) {
        playlist_view_refresh(ctx);
    } else if (strcmp(view_name, "karaoke") == 0) {
        karaoke_view_refresh(ctx);
    }
}

void main_window_select_sidebar_row(AppContext* ctx, int index) {
    if (!ctx || !ctx->sidebar_list) return;
    
    GtkListBoxRow* row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(ctx->sidebar_list), index);
    if (row) {
        gtk_list_box_select_row(GTK_LIST_BOX(ctx->sidebar_list), row);
    }
}

void main_window_free(AppContext* ctx) {
    if (ctx) {
        if (ctx->progress_update_id > 0) {
            g_source_remove(ctx->progress_update_id);
        }
        if (ctx->karaoke_timer_id > 0) {
            g_source_remove(ctx->karaoke_timer_id);
        }
        g_free(ctx);
    }
}
