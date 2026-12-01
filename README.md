# Phoenix VST3

Port C++/JUCE de `JClones_Phoenix.jsfx` (JClones, MIT — https://github.com/JClones/JSFXClones).

## Build local
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
Le VST3 est copié automatiquement dans le dossier VST3 système (COPY_PLUGIN_AFTER_BUILD).
Prérequis : CMake ≥ 3.22, compilateur C++17 (Xcode / VS 2022 / GCC), accès réseau (JUCE téléchargé via FetchContent).

## Paramètres
Input Trim (±10 dB), Process (0–100 %), Output Trim (±6 dB), Brightness (Opal/Gold/Sapphire),
Type (Luminescent/Iridescent/Radiant/Luster/Dark Essence), Auto Gain.

## Licence
Code DSP dérivé du JSFX original (MIT, © JClones) : conserver la mention de copyright.

## Build automatique (Windows / macOS / Linux)
Pousse le dossier sur un dépôt GitHub : l'onglet Actions compile le plugin
(.github/workflows/build.yml) et fournit le VST3 en artefact téléchargeable.
Sous Windows, copier `Phoenix.vst3` dans `C:\Program Files\Common Files\VST3`.

## Info-bulles
Le bouton « Info-bulles » en haut à droite active des explications au survol de chaque
paramètre. L'option est désactivée par défaut et mémorisée avec le projet / le preset.

## Sélecteurs et presets (Phoenix)
Brightness et Type se choisissent d'un clic sur des boutons. Le menu « Presets » (et la liste de
programmes de l'hôte) propose des points de départ : ce ne sont pas des réglages officiels,
à affiner à l'oreille.

## Code couleur et guide (Phoenix)
Chaque mode a sa couleur. Brightness va du sombre (Opal, brun) au clair (Sapphire, bleu).
Type : Luminescent (jaune, clair), Iridescent (orange, le plus saturé), Radiant (vert, propre),
Luster (violet, discret), Dark Essence (bordeaux, sombre). Le bouton « Guide » affiche
l'aide-mémoire : caractère mesuré de chaque mode et suggestions d'usage.

## Aura Exciter et Low Bloom
Même logique que le Phoenix : sélecteurs colorés (Caractère / Harmoniques), presets, bouton
« Guide » et info-bulles. « Écoute harmoniques » ne laisse entendre que ce que le plugin ajoute.

Low Bloom intègre un analyseur : clique sur « Analyser », lance la lecture du morceau quelques
secondes, il affiche le spectre des graves, la note dominante, la part de sub et un Tune conseillé
(1,5 x la note), applicable d'un clic avec « Appliquer à Tune ».

## Aura Exciter v2
Nouveau cœur : harmonique 2 propre (principe de Sweeten d'Airwindows, MIT), normalisée par le
niveau de la bande, puis filtrée pour retirer les produits graves. Caractères : Doux (harmonique 2
seule), Présence (+ touche d'harmonique 3) et Classique (ancien traitement, pour comparer).

## Low Bloom : Sub
Réglage « Sub » : sous-octave tirée de la basse elle-même, sans oscillateur (principe de BassKit
d'Airwindows, MIT). La bande grave est redressée puis inversée une période sur deux : le sub suit
la forme et le volume de la basse et s'arrête avec elle. Mono, discret (~8 dB sous la note à 100 %).
