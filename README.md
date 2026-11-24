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
