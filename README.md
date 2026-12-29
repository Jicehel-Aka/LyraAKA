# Les Ruines de Lyra — Gamebuino AKA
Portage de https://github.com/seldon39/LesRuinesDeLyra (version META 3.3). Le code du jeu est repris tel quel ; seul `main/main.cpp` est nouveau.

**Droits** : code MIT ; dessins, récit et musiques réservés à seldon39 (voir `LICENCES.md`). Demander son accord avant de publier ce portage.

## Installer
Copier `sdcard_files/Lyra` à la racine de la carte SD (la sauvegarde sera `Lyra/PARTIE.SAV`).

## Commandes
Croix ou joystick, A, B comme sur META. MENU : menu système AKA, qui met le jeu en pause ; « Options du jeu » ouvre la pause d'origine (duels rapides, écran titre). RUN éteint la console.

## Différences
Image 160x128 agrandie en 300x240. Pas d'effets de LED (l'option « Lumières » est sans effet).

## Compiler
ESP-IDF 5.5.1 : `idf.py build`

## Version PC (SDL2)
Linux : `sudo apt install libsdl2-dev`, puis `cmake -S platform_sdl -B build-pc && cmake --build build-pc` et `./build-pc/lyra_pc`.

Clavier : flèches, X / Espace / Entrée (A), C / Retour arrière (B), Échap ou P (pause), F11 (plein écran). Manette : croix ou stick, A, B, Start.

## GitHub Actions
`build-aka.yml` et `build-pc.yml` compilent à chaque push. Un tag `v*` (ex. `v1.0.0`) lance `release.yml`, qui prépare une release **en brouillon** avec les trois paquets.
