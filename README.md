# Vouivre — Gamebuino AKA et PC
Portage de Vouivre (META 1.1). Règles dans `components/vouivre`, matériel dans `main/` (AKA) et `platform_sdl/` (PC).

## Changements par rapport à la META
- Relief calculé en 320x240 (au lieu de 160x128), vue 20 % plus loin, sol interpolé sur une distance plus grande.
- Sur AKA, rendu réparti sur les deux cœurs.
- Tirs : noyau clair, halo, traînée ; tirs ennemis magenta, pulsants, sur fond assombri.
- Pas d'effets de LED.

## Installer (AKA)
Copier `sdcard_files/Vouivre` à la racine de la carte SD. MENU met en pause ; « Options du jeu » ouvre la pause d'origine. RUN éteint la console.

## PC
`cmake -S platform_sdl -B build-pc && cmake --build build-pc`. Flèches, X (A), C (B), Échap (pause), F11 (plein écran).

## Compiler l'AKA
ESP-IDF 5.5.1 : `idf.py build`

## Droits
L'archive d'origine ne contient pas de licence pour le jeu : demander à son auteur avant de publier.
