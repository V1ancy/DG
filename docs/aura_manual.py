import os, sys
from manlib import Manual

m = Manual("Aura Exciter", "1.9.0",
           "Excitation des aigus sur le principe de l'aural exciter.",
           "VST3 (Windows, macOS).", accent="#c8962a", header="#f6eedb")

m.h1("1. À quoi sert Aura Exciter")
m.p("Aura Exciter isole les aigus au-dessus d'une fréquence choisie, les sature légèrement, "
    "puis ajoute le résultat au signal d'origine, qui passe intact. Une voix gagne en présence, une guitare acoustique en "
    "définition, un mix terne en air.")
m.p("Depuis la version 1.8, Aura revient au principe du début : ce qui est ajouté est l'aigu du morceau, densifié. Les versions 1.2 à 1.7 "
    "n'ajoutaient que des harmoniques fabriquées, qui s'entendaient comme des notes étrangères au son. Le défaut de phase de la "
    "toute première version, qui retirait de l'air au-dessus de 13 kHz, est corrigé. La version 1.9 garde la même proportion d'harmoniques à tous les niveaux : un passage doux est enrichi autant qu'un "
    "passage fort, sans relever le souffle davantage.")
m.note("Peu suffit : un exciter s'entend surtout quand on le coupe. Comparez souvent avec Mix à 0 %.")

m.install("Aura Exciter")

m.h1("3. L'interface")
m.p("L'interface reprend celle de Smooth. En haut : le menu <b>Presets</b>, le comparateur <b>A / B</b> (et A \u2192 B), "
    "<b>Bypass</b> sans clic et <b>Tips</b> pour les info-bulles. À gauche, les potards <b>Tune</b> et <b>Mix</b>. À droite, "
    "le niveau d'entrée et celui de ce qui est ajouté ; en bas, l'<b>Écoute</b>.")
m.image(os.path.join(os.path.dirname(os.path.abspath(__file__)), "aura_interface.png"), 660, 470)

m.h1("4. Les réglages")
m.p("<b>Tune</b> (1 à 9 kHz, 4,5 kHz par défaut) est la fréquence à partir de laquelle les aigus sont isolés puis excités. "
    "Plus bas, le haut-médium est aussi enrichi ; plus haut, seulement l'air et la brillance.")
m.table([
    ["Tune", "Zone traitée", "Effet"],
    ["1 à 3 kHz", "Haut-médium", "Présence, attaque, intelligibilité"],
    ["3 à 7 kHz", "Aigus", "Brillance, définition"],
    ["7 à 9 kHz", "Extrême aigu", "Air, ouverture"],
], [40, 50, 80])
m.p("<b>Mix</b> (0 à 100 %, 20 % par défaut) dose ce qui est ajouté. À 25 %, un mix gagne environ 2 à 3 dB au-dessus de 9 kHz. "
    "Juste sous Tune, l'aigu baisse légèrement (moins de 1 dB le plus souvent) : "
    "c'est la signature d'un aural exciter. À 0 %, rien n'est ajouté.")
m.p("<b>Écoute</b> ne fait entendre que ce que le plugin ajoute. Réglez Tune ainsi, puis désactivez-la : tant qu'elle est "
    "active, le signal d'origine est coupé.")

m.h1("5. Presets")
m.table([
    ["Preset", "Tune", "Mix"],
    ["Neutre", "4,5 kHz", "0 %"],
    ["Voix - air", "6 kHz", "25 %"],
    ["Voix - présence", "2,8 kHz", "20 %"],
    ["Guitare acoustique", "5 kHz", "25 %"],
    ["Overheads / cymbales", "7 kHz", "20 %"],
    ["Mix terne", "4,5 kHz", "25 %"],
    ["Master - air léger", "6,5 kHz", "10 %"],
    ["Synthés - mordant", "3,5 kHz", "35 %"],
], [70, 50, 50])

m.h1("6. Méthode de travail")
m.p("Activez Écoute et réglez Tune jusqu'à n'entendre que la zone voulue, une matière claire mais pas agressive. "
    "Coupez l'écoute, partez de Mix à 0 % et montez jusqu'à sentir le gain de "
    "brillance, puis reculez légèrement. Sur une voix sibilante, montez Tune au-dessus des sifflantes.")

m.h1("7. Valeurs par défaut")
m.table([
    ["Réglage", "Plage", "Défaut"],
    ["Tune", "1 à 9 kHz", "4,5 kHz"],
    ["Mix", "0 à 100 %", "20 %"],
    ["Écoute", "Off / On", "Off"],
    ["Bypass, Tips", "Off / On", "Off, On"],
], [50, 80, 40])
m.space(16)
m.sm("Aura Exciter 1.9.0 — Dietcoke audio. Police Inter (SIL OFL). Construit avec JUCE.")
m.build(sys.argv[1])
