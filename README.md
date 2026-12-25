# Dietcoke audio : Phoenix, Phoenix II, Aura Exciter, Low Bloom (VST3)

Port C++/JUCE de `JClones_Phoenix.jsfx` (JClones, MIT — https://github.com/JClones/JSFXClones).

## Télécharger

Dernière version vérifiée (liens fixes) : [PhoenixII Windows](https://github.com/V1ancy/DG/releases/latest/download/PhoenixII-Windows.zip), [PhoenixII Mac](https://github.com/V1ancy/DG/releases/latest/download/PhoenixII-Mac.zip), [manuel](https://github.com/V1ancy/DG/releases/latest/download/PhoenixII_Manuel.pdf), [AuraExciter Windows](https://github.com/V1ancy/DG/releases/latest/download/AuraExciter-Windows.zip), [AuraExciter Mac](https://github.com/V1ancy/DG/releases/latest/download/AuraExciter-Mac.zip), [manuel](https://github.com/V1ancy/DG/releases/latest/download/AuraExciter_Manuel.pdf), [LowBloom Windows](https://github.com/V1ancy/DG/releases/latest/download/LowBloom-Windows.zip), [LowBloom Mac](https://github.com/V1ancy/DG/releases/latest/download/LowBloom-Mac.zip), [manuel](https://github.com/V1ancy/DG/releases/latest/download/LowBloom_Manuel.pdf), [Phoenix Windows](https://github.com/V1ancy/DG/releases/latest/download/Phoenix-Windows.zip), [Phoenix Mac](https://github.com/V1ancy/DG/releases/latest/download/Phoenix-Mac.zip), [manuel](https://github.com/V1ancy/DG/releases/latest/download/Phoenix_Manuel.pdf).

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

## Phoenix II (1.5)
Plugin distinct (code `Phn2`), dans `Source/PhoenixII`. Moteur fidèle au JSFX JClones_Phoenix 1.1.3, interface d'origine
en rendu lisse, et ACM : petits écarts opposés entre gauche et droite dans la saturation, filtrés sous 150 Hz.
Le premier Phoenix est conservé tel quel pour les projets existants : il oublie le facteur `a3` du type sur la quantité
ajoutée, donc il dose le traitement plus fort que le JSFX (sauf en Luster).

## Licence
Code DSP dérivé du JSFX original (MIT, © JClones) : conserver la mention de copyright (`LICENSES/JClones-MIT.txt`).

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

## Interface (1.3)
Aura Exciter et Low Bloom ont leur propre interface colorée (`Source/Common/WashView.h`, `Wash.h`, police Outfit SIL OFL).

Phoenix garde l'interface commune d'origine (`Source/Common/DgView.h`, `Look.h`, police Inter SIL OFL) :
Presets, comparateur A/B, Bypass sans clic, Tips, potards anthracite, fenêtre redimensionnable.
Affichage minimal (1.4) : deux rangées de LED de niveau, une tous les 3 dB (entrée et sortie pour Phoenix,
entrée et ajout pour Aura Exciter et Low Bloom) ; Low Bloom garde son analyse des graves en une ligne. Les identifiants de paramètres de Phoenix sont inchangés.

## Aura Exciter et Low Bloom (1.3)
Les deux plugins partagent les mêmes noms : Tune, Caractère, Mix, Écoute. Chaque moteur ne calcule que
« ce qui est ajouté » ; le signal sec reste intact (`Source/Common/EffectProcessor.h` fait le mélange).

Aura Exciter : harmonique 2 (principe de Sweeten d'Airwindows, MIT), calculée séparément par bandes d'un sixième d'octave et
normalisée par le niveau de chaque bande (1.7) : pas de sommes ni de différences entre les notes d'un accord. Caractères Doux, Présence (+ harmonique 3), Classique (ancien traitement). Le potard Harmonics, qui
faisait double emploi avec Mix, est retiré : Mix est le seul dosage.

Low Bloom : harmoniques sans fondamentale (bande grave mono normalisée par son enveloppe, polynômes de
Tchebychev, filtrage entre Tune et 5 x Tune). La note d'origine n'est jamais modifiée. Dureté règle la part
des rangs élevés. Sub : sous-octave tirée de la basse (principe de BassKit d'Airwindows, MIT), ~7 dB sous la
note à 100 %. Analyseur intégré : note dominante, part de sub, Tune conseillé (1,5 x la note).

## Tests
```
c++ -O2 -std=c++17 tests/engine_test.cpp -o engine_test && ./engine_test   # moteurs DSP, sans JUCE
cmake -B build -DDG_TESTS=ON && cmake --build build --target LowBloomSnapshot   # capture de l'interface
```
