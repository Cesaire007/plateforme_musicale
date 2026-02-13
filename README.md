MusiCatalog - Lecteur Audio GTK4

Application de gestion de catalogue musical avec lecteur intégré, style Spotify.

Fonctionnalités

- ✅ Import de fichiers audio (MP3, WAV, OGG, FLAC)
- ✅ Extraction automatique des métadonnées
- ✅ Recherche et tri
- ✅ Lecture audio avec GStreamer
- ✅ Barre de progression cliquable
- ✅ Playlists
- ✅ Vues Artistes/Albums
- ✅ Style sombre type Spotify

Installation

```bash
# Dépendances Ubuntu/Debian
sudo apt install -y libgtk-4-dev libsqlite3-dev \
    libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev \
    gstreamer1.0-plugins-good gstreamer1.0-plugins-ugly

# Compilation
make clean && make run
```

Visualiser la Base de Données

```bash
sqlite3 data/musicatalog.db
sqlite> SELECT * FROM musics;
sqlite> SELECT * FROM playlists;
sqlite> .quit
```

Auteur : FLORIAN CESAIRE NJANJOUO TIWA