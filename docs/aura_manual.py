import os, sys
from manlib import Manual

m = Manual("Aura Exciter", "1.3.0",
           "Excitation des aigus par harmonique 2, inspirée de l'aural exciter et de Sweeten d'Airwindows.",
           "VST3 (Windows, macOS).", accent="#c8962a", header="#f6eedb")

m.h1("1. À quoi sert Aura Exciter")
m.p("Un exciter ajoute de la brillance sans égaliseur : au lieu de remonter des aigus existants, il en crée de nouveaux à "
    "partir du signal. Aura Exciter isole les aigus au-dessus d'une fréquence choisie, leur ajoute des harmoniques, puis "
    "mélange ce résultat au signal d'origine. Une voix gagne en présence, une guitare acoustique en définition, un mix "
    "terne en air.")
m.p("Le cœur ajoute une <b>harmonique 2 propre</b>, sur le principe de Sweeten d'Airwindows (licence MIT). La quantité "
    "générée suit le niveau de la bande aiguë, sans écraser sa dynamique, puis le résultat est filtré pour retirer les "
    "produits graves.")
m.note("Peu suffit : un exciter s'entend surtout quand on le coupe. Comparez souvent avec Mix à 0 %.")

m.install("Aura Exciter")

m.h1("3. L'interface")
m.p("L'interface reprend celle de Smooth. En haut : le menu <b>Presets</b>, le comparateur <b>A / B</b> (et A \u2192 B), "
    "<b>Bypass</b> sans clic et <b>Tips</b> pour les info-bulles. À gauche, les potards <b>Tune</b> et <b>Mix</b>. À droite, "
    "l'afficheur <b>Excitation</b> montre la zone traitée, les harmoniques ajoutées selon le caractère, le niveau d'entrée, "
    "le niveau de l'ajout et leur écart. En bas, le <b>Caractère</b> et l'<b>Écoute</b>.")
m.image(os.path.join(os.path.dirname(os.path.abspath(__file__)), "aura_interface.png"), 170, 84)

m.h1("4. Les réglages")
m.p("<b>Tune</b> (1 à 12 kHz, 4,5 kHz par défaut) est la fréquence à partir de laquelle les aigus sont isolés puis excités. "
    "Plus bas, le haut-médium est aussi enrichi ; plus haut, seulement l'air et la brillance.")
m.table([
    ["Tune", "Zone traitée", "Effet"],
    ["1 à 3 kHz", "Haut-médium", "Présence, attaque, intelligibilité"],
    ["3 à 7 kHz", "Aigus", "Brillance, définition"],
    ["7 à 12 kHz", "Extrême aigu", "Air, ouverture"],
], [40, 50, 80])
m.p("<b>Mix</b> (0 à 100 %, 15 % par défaut) est le seul dosage de l'effet. La quantité d'harmoniques suit le niveau de la "
    "bande aiguë, sans écraser la dynamique ; à 100 %, l'harmonique 2 sort environ 3 dB sous la bande traitée. À 0 %, rien "
    "n'est ajouté. (Le potard Harmonics des versions précédentes faisait double emploi avec Mix : il a été retiré.)")
m.p("<b>Écoute</b> ne fait entendre que ce que le plugin ajoute. Réglez Tune ainsi, puis désactivez-la : tant qu'elle est "
    "active, le signal d'origine est coupé.")

m.h1("5. Caractère")
m.table([
    ["Caractère", "Harmoniques ajoutées (mesuré)", "Pour quoi (suggestion)"],
    ["Doux (défaut)", "Harmonique 2 seule, comme Sweeten. Le plus naturel, sans fréquence parasite sur une note seule.", "Voix, acoustique, master"],
    ["Présence", "Harmonique 2 et une touche d'harmonique 3. Plus de mordant, très peu de parasites.",
     "Voix en retrait, synthés, mix terne"],
    ["Classique", "L'ancien traitement, conservé pour comparer. Plus métallique, remonte aussi un peu la bande d'origine.", "Comparaison"],
], [32, 88, 50])

m.h1("6. Presets")
m.table([
    ["Preset", "Tune", "Caractère", "Mix"],
    ["Neutre", "4,5 kHz", "Doux", "0 %"],
    ["Voix - air", "6 kHz", "Doux", "16 %"],
    ["Voix - présence", "3 kHz", "Présence", "12 %"],
    ["Guitare acoustique", "5 kHz", "Doux", "16 %"],
    ["Overheads / cymbales", "8 kHz", "Doux", "11 %"],
    ["Mix terne", "4,5 kHz", "Présence", "12 %"],
    ["Master - air léger", "10 kHz", "Doux", "7 %"],
    ["Synthés - mordant", "3,5 kHz", "Présence", "18 %"],
], [60, 34, 40, 36])

m.h1("7. Méthode de travail")
m.p("Activez Écoute et réglez Tune jusqu'à n'entendre que la zone voulue, une matière claire mais pas agressive. "
    "Coupez l'écoute, partez de Mix à 0 % et montez jusqu'à sentir le gain de "
    "brillance, puis reculez légèrement. Sur une voix sibilante, montez Tune au-dessus des sifflantes ou préférez Doux.")

m.h1("8. Valeurs par défaut")
m.table([
    ["Réglage", "Plage", "Défaut"],
    ["Tune", "1 à 12 kHz", "4,5 kHz"],
    ["Caractère", "Doux, Présence, Classique", "Doux"],
    ["Mix", "0 à 100 %", "15 %"],
    ["Écoute", "Off / On", "Off"],
    ["Bypass, Tips", "Off / On", "Off, On"],
], [50, 80, 40])
m.space(16)
m.sm("Aura Exciter 1.3.0 — Dietcoke audio. Principe de Sweeten d'Airwindows (licence MIT). Police Inter (SIL OFL). Construit avec JUCE.")
m.build(sys.argv[1])
