import os, sys
from manlib import Manual

m = Manual("Aura Exciter", "1.2.0",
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
m.p("La fenêtre réunit les potards <b>Tune</b>, <b>Harmonics</b> et <b>Mix</b>, les boutons colorés du <b>Caractère</b>, "
    "le bouton <b>Écoute harmoniques</b>, le menu <b>Presets</b>, le bouton <b>Guide</b> et les info-bulles au survol. "
    "Le Guide résume le caractère de chaque mode et l'effet de chaque zone de Tune.")

m.h1("4. Les réglages")
m.p("<b>Tune</b> (1 à 12 kHz, 4,5 kHz par défaut) est la fréquence à partir de laquelle les aigus sont isolés puis excités. "
    "Plus bas, le haut-médium est aussi enrichi ; plus haut, seulement l'air et la brillance.")
m.table([
    ["Tune", "Zone traitée", "Effet"],
    ["1 à 3 kHz", "Haut-médium", "Présence, attaque, intelligibilité"],
    ["3 à 7 kHz", "Aigus", "Brillance, définition"],
    ["7 à 12 kHz", "Extrême aigu", "Air, ouverture"],
], [40, 50, 80])
m.p("<b>Harmonics</b> (0 à 100 %, 50 % par défaut) règle la quantité d'harmoniques générées. En Doux et Présence, la "
    "quantité suit le niveau de la bande aiguë, sans écraser la dynamique.")
m.p("<b>Mix</b> (0 à 100 %, 25 % par défaut) est le niveau de ce qui est ajouté au signal d'origine. À 0 %, le signal "
    "passe sans changement.")
m.p("<b>Écoute harmoniques</b> ne fait entendre que ce que le plugin ajoute. Réglez Tune et Harmonics ainsi, puis "
    "désactivez-la : tant qu'elle est active, le signal d'origine est coupé.")

m.h1("5. Caractère")
m.table([
    ["Caractère", "Harmoniques ajoutées (mesuré)", "Pour quoi (suggestion)"],
    ["Doux (défaut)", "Harmonique 2 seule, comme Sweeten. Aucune fréquence parasite, le plus naturel.", "Voix, acoustique, master"],
    ["Présence", "Harmonique 2 et une touche d'harmonique 3. Plus de mordant, très peu de parasites.",
     "Voix en retrait, synthés, mix terne"],
    ["Classique", "L'ancien traitement, conservé pour comparer. Plus métallique.", "Comparaison"],
], [32, 88, 50])

m.h1("6. Presets")
m.table([
    ["Preset", "Tune", "Harmonics", "Caractère", "Mix"],
    ["Neutre", "4,5 kHz", "50 %", "Doux", "0 %"],
    ["Voix - air", "6 kHz", "50 %", "Doux", "25 %"],
    ["Voix - présence", "3 kHz", "45 %", "Présence", "20 %"],
    ["Guitare acoustique", "5 kHz", "50 %", "Doux", "25 %"],
    ["Overheads / cymbales", "8 kHz", "40 %", "Doux", "20 %"],
    ["Mix terne", "4,5 kHz", "45 %", "Présence", "20 %"],
    ["Master - air léger", "10 kHz", "35 %", "Doux", "15 %"],
    ["Synthés - mordant", "3,5 kHz", "60 %", "Présence", "25 %"],
], [50, 28, 30, 32, 30])

m.h1("7. Méthode de travail")
m.p("Activez Écoute harmoniques, réglez Tune jusqu'à n'entendre que la zone voulue, puis Harmonics jusqu'à obtenir une "
    "matière claire mais pas agressive. Coupez l'écoute, partez de Mix à 0 % et montez jusqu'à sentir le gain de "
    "brillance, puis reculez légèrement. Sur une voix sibilante, montez Tune au-dessus des sifflantes ou préférez Doux.")

m.h1("8. Valeurs par défaut")
m.table([
    ["Réglage", "Plage", "Défaut"],
    ["Tune", "1 à 12 kHz", "4,5 kHz"],
    ["Harmonics", "0 à 100 %", "50 %"],
    ["Caractère", "Doux, Présence, Classique", "Doux"],
    ["Mix", "0 à 100 %", "25 %"],
    ["Écoute harmoniques", "Off / On", "Off"],
], [50, 80, 40])
m.space(16)
m.sm("Aura Exciter 1.2.0 — Dietcoke audio. Principe de Sweeten d'Airwindows (licence MIT). Construit avec JUCE.")
m.build(sys.argv[1])
