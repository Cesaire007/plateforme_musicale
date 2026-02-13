# Makefile pour MusiCatalog - Lecteur Audio GTK4 + GStreamer
# Projet ESIEA 3A - Marco

# === CONFIGURATION ===
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -I./include -D_GNU_SOURCE  # AJOUTER -D_GNU_SOURCE ICI
LDFLAGS = 
LIBS = -lm

# Packages PKG-CONFIG
PKG_DEPS = gtk4 sqlite3 gstreamer-1.0 gstreamer-audio-1.0 gstreamer-pbutils-1.0
PKG_CFLAGS = $(shell pkg-config --cflags $(PKG_DEPS))
PKG_LIBS = $(shell pkg-config --libs $(PKG_DEPS))

# === RÉPERTOIRES ===
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin
INC_DIR = include

# === MODES DE COMPILATION ===
DEBUG_FLAGS = -g -O0 -DDEBUG -fsanitize=address
RELEASE_FLAGS = -O2 -DNDEBUG

# === FICHIERS SOURCE ===
# Model
MODEL_SRC = $(SRC_DIR)/model/music.c \
            $(SRC_DIR)/model/catalog.c \
            $(SRC_DIR)/model/playlist.c \
            $(SRC_DIR)/model/music_dao.c \
            $(SRC_DIR)/model/playlist_dao.c \
            $(SRC_DIR)/model/audio_player.c \
            $(SRC_DIR)/model/metadata_extractor.c

# View
VIEW_SRC = $(SRC_DIR)/view/main_window.c \
           $(SRC_DIR)/view/view_callbacks.c \
           $(SRC_DIR)/view/playlist_view.c \
           $(SRC_DIR)/view/artist_view.c \
           $(SRC_DIR)/view/album_view.c \
           $(SRC_DIR)/view/genre_view.c \
           $(SRC_DIR)/view/karaoke_view.c \
           $(SRC_DIR)/view/edit_dialog.c \
           $(SRC_DIR)/view/visualizer.c

# Controller
CTRL_SRC = $(SRC_DIR)/controller/app_controller.c

# Main
MAIN_SRC = $(SRC_DIR)/main.c

# Tous les sources
ALL_SRC = $(MODEL_SRC) $(VIEW_SRC) $(CTRL_SRC) $(MAIN_SRC)
ALL_OBJ = $(ALL_SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

# === EXÉCUTABLE ===
TARGET = $(BIN_DIR)/musicatalog

# === RÈGLES ===
.PHONY: all debug release clean run valgrind help dirs

# Par défaut : mode debug
all: debug

# Mode Debug
debug: CFLAGS += $(DEBUG_FLAGS)
debug: dirs $(TARGET)
	@echo "✅ Compilation en mode DEBUG terminée"
	@echo "   Exécutable : $(TARGET)"

# Mode Release
release: CFLAGS += $(RELEASE_FLAGS)
release: dirs $(TARGET)
	@echo "✅ Compilation en mode RELEASE terminée"
	@echo "   Exécutable : $(TARGET)"

# Création des répertoires
dirs:
	@mkdir -p $(BIN_DIR) $(OBJ_DIR)
	@mkdir -p $(OBJ_DIR)/model $(OBJ_DIR)/view $(OBJ_DIR)/controller
	@mkdir -p data

# Compilation de l'exécutable
$(TARGET): $(ALL_OBJ)
	@echo "🔗 Linking $(TARGET)..."
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS) $(PKG_LIBS)

# Compilation des fichiers objets
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "📦 Compiling $<..."
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(PKG_CFLAGS) -c $< -o $@

# Exécution
run: debug
	@echo "▶️  Lancement de MusiCatalog..."
	$(TARGET)

# Analyse mémoire avec Valgrind
valgrind: debug
	@echo "🔍 Analyse mémoire avec Valgrind..."
	G_SLICE=always-malloc G_DEBUG=gc-friendly \
	valgrind --leak-check=full \
	         --show-leak-kinds=all \
	         --track-origins=yes \
	         --verbose \
	         --log-file=valgrind.log \
	         $(TARGET)
	@echo "📄 Rapport : valgrind.log"

# Nettoyage
clean:
	@echo "🧹 Nettoyage..."
	rm -rf $(OBJ_DIR) $(BIN_DIR) valgrind.log
	@echo "✅ Nettoyage terminé"

# Aide
help:
	@echo "=== MusiCatalog - Système de Build ==="
	@echo ""
	@echo "Commandes disponibles :"
	@echo "  make         - Compile en mode debug (par défaut)"
	@echo "  make debug   - Compile en mode debug avec sanitizers"
	@echo "  make release - Compile en mode release (optimisé)"
	@echo "  make run     - Compile et exécute"
	@echo "  make valgrind- Analyse mémoire"
	@echo "  make clean   - Nettoie les fichiers générés"
	@echo "  make help    - Affiche cette aide"
	@echo ""
	@echo "Dépendances requises :"
	@echo "  - GTK4 (libgtk-4-dev)"
	@echo "  - SQLite3 (libsqlite3-dev)"
	@echo "  - GStreamer 1.0 (gstreamer1.0-plugins-*)"
	@echo ""

# Dépendances des headers
-include $(ALL_OBJ:.o=.d)

$(OBJ_DIR)/%.d: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(PKG_CFLAGS) -MM -MT $(OBJ_DIR)/$*.o $< > $@
