# Brawler – GBA-Projekt

## Dateien
- `source/main.c`: Spielcode
- `Makefile`: devkitARM-Build-Konfiguration
- `.github/workflows/build.yml`: baut die ROM automatisch mit GitHub Actions

## Auf GitHub hochladen
1. ZIP-Datei entpacken.
2. Erstelle ein neues GitHub-Repository.
3. Lade den **Inhalt** dieses Ordners hoch (nicht den ZIP-Ordner selbst).
4. Achte darauf, dass `Makefile`, `source/` und `.github/` direkt im Stammverzeichnis des Repositorys liegen.
5. Committe die Dateien auf den Branch `main`.

## ROM erzeugen und herunterladen
1. Öffne im Repository den Tab **Actions**.
2. Wähle den Workflow **Build GBA ROM** und öffne den neuesten erfolgreichen Lauf.
3. Unter **Artifacts** findest du `brawler-gba-rom`.
4. Lade das ZIP-Artefakt herunter und entpacke es. Darin liegt `brawler.gba`.

Du kannst einen neuen Build jederzeit über **Actions → Build GBA ROM → Run workflow** starten.

## Hinweis
Der Workflow baut den vorhandenen Spielcode. Die Grafik besteht aktuell aus farbigen Rechtecken; Text, richtige Sprites und zusätzliche Animationen sind noch nicht enthalten.
