import os, sys
from manlib import Manual

m = Manual("Low Bloom", "1.6.0",
           "Renfort de graves par harmoniques et sous-harmonique, avec analyseur de note.",
           "VST3 (Windows, macOS).", accent="#4f68b0", header="#e3e8f5")

m.h1("1. À quoi sert Low Bloom")
m.p("Low Bloom renforce les graves de deux façons complémentaires. Les <b>harmoniques</b> ajoutées au-dessus de la note "
    "rendent la basse audible sur les petits haut-parleurs, téléphones et ordinateurs portables, qui ne reproduisent pas "
    "la fondamentale : l'oreille reconstitue la note à partir de ses harmoniques. Le <b>Sub</b> ajoute à l'inverse une "
    "sous-harmonique, l'octave en dessous, pour donner de l'assise à une basse ou un kick qui en manquent.")
m.p("Les deux se règlent séparément : on peut n'utiliser que les harmoniques, que le sub, ou les deux ensemble. Un "
    "<b>analyseur</b> intégré repère la note dominante du morceau et propose le bon réglage de Tune.")

m.install("Low Bloom")

m.h1("3. L'interface")
m.p("L'interface reprend celle de Smooth. En haut : le menu <b>Presets</b>, le comparateur <b>A / B</b> (et A \u2192 B pour "
    "copier), <b>Bypass</b> sans clic et <b>Tips</b> pour les info-bulles. À gauche, le panneau <b>Réglages</b> réunit les "
    "potards <b>Tune</b>, <b>Dureté</b>, <b>Mix</b> et <b>Sub</b> (double-clic : valeur par défaut). À droite, le panneau "
    "<b>Harmoniques</b> regroupe le <b>Caractère</b>, l'<b>Écoute</b>, l'<b>Analyse des graves</b> (note dominante, "
    "Tune conseillé, part de sub) et deux rangées de LED (une tous les 3 dB) : le niveau d'entrée et celui de ce qui est "
    "ajouté. La fenêtre se redimensionne en gardant ses proportions.")
m.image(os.path.join(os.path.dirname(os.path.abspath(__file__)), "lowbloom_interface.png"), 858, 454)

m.h1("4. Harmoniques")
m.p("Depuis la version 1.3, les harmoniques sont générées sans recopier la note : la bande grave est normalisée par son "
    "enveloppe puis passée dans des polynômes de Tchebychev, qui produisent chacun exactement une harmonique. La note "
    "d'origine n'est jamais modifiée : pas de creux ni de bosse autour de Tune, le sub et la 808 restent nets.")
m.p("Depuis la version 1.6, le signe des harmoniques est choisi pour monter moins les crêtes en Mixte et en Octave. Ajouter des "
    "harmoniques monte toujours un peu les crêtes : gardez une marge avant le limiteur.")
m.p("<b>Tune</b> (30 à 200 Hz, 80 Hz par défaut) : les graves sous cette fréquence servent de source. Les harmoniques sont "
    "ajoutées entre Tune et 5 fois Tune.")
m.p("<b>Dureté</b> (0 à 100 %, 40 % par défaut) règle la part des harmoniques de rang élevé. Bas, l'ajout est rond et "
    "discret ; haut, il a plus de mordant et s'entend mieux sur les petits haut-parleurs. La quantité suit le volume de la "
    "basse, comme dans l'Aura Exciter.")
m.p("<b>Caractère</b> choisit le type d'harmoniques générées.")
m.table([
    ["Caractère", "Ce qui est ajouté (mesuré)", "Pour quoi (suggestion)"],
    ["Serré", "Harmoniques impaires (x3, x5) : grave dense, plus mordant", "Basse rock, densité"],
    ["Mixte (défaut)", "Paires et impaires (x2 à x5) : le réglage polyvalent", "Basse, synthé basse"],
    ["Octave", "Harmoniques paires (x2, x4, x6), dont l'octave au-dessus : du poids sans charger le sub",
     "Kick, 808, petites enceintes"],
], [30, 90, 50])
m.p("<b>Mix</b> (0 à 100 %, 30 % par défaut) est le niveau des harmoniques ajoutées. À 100 %, elles sortent à peu près au "
    "niveau de la note ; à 0 %, rien n'est ajouté. Les harmoniques sont mono, comme le sub.")

m.h1("5. Sub : la sous-harmonique")
m.p("<b>Sub</b> (0 à 100 %, 0 % par défaut) ajoute l'octave en dessous de la basse, tirée de la basse elle-même, sans "
    "oscillateur (principe de BassKit d'Airwindows, licence MIT). La bande grave est redressée puis inversée une période "
    "sur deux : le sub suit la forme et le volume de la basse et s'arrête avec elle, en moins de 100 ms.")
m.p("Il est indépendant de Mix et reste discret : à 100 %, il se situe environ 7 dB sous la note. Il est mono. Pour qu'il "
    "suive bien la basse, réglez Tune au-dessus de la note grave ; l'analyseur vous y aide.")

m.h1("6. L'analyseur")
m.p("Cliquez sur <b>Analyser</b>, lancez la lecture du morceau ou d'un passage typique et attendez quelques secondes. Le "
    "panneau affiche la <b>note dominante</b>, la <b>part de sub</b> et un <b>Tune conseillé</b>. "
    "Cliquez sur <b>Appliquer à Tune</b> pour l'utiliser.")
m.p("La note dominante est la plus présente dans les graves sur la durée analysée. Le Tune conseillé vaut 1,5 fois cette "
    "note, pour l'inclure entièrement. Les notes sont en notation anglo-saxonne (A1 = 55 Hz).")
m.p("<b>Écoute</b> ne fait entendre que ce que le plugin ajoute. Vérifiez ainsi le résultat, puis "
    "désactivez-la : tant qu'elle est active, le signal d'origine est coupé.")

m.h1("7. Presets")
m.table([
    ["Preset", "Tune", "Dureté", "Caractère", "Mix", "Sub"],
    ["Neutre", "80 Hz", "40 %", "Mixte", "0 %", "0 %"],
    ["Kick", "70 Hz", "45 %", "Octave", "30 %", "0 %"],
    ["Basse électrique", "100 Hz", "35 %", "Mixte", "25 %", "0 %"],
    ["808 / sub", "60 Hz", "30 %", "Octave", "35 %", "0 %"],
    ["Synthé basse", "90 Hz", "40 %", "Mixte", "30 %", "0 %"],
    ["Petites enceintes", "80 Hz", "60 %", "Octave", "45 %", "0 %"],
    ["Densité (serré)", "100 Hz", "60 %", "Serré", "30 %", "0 %"],
    ["Sub discret", "110 Hz", "40 %", "Mixte", "15 %", "25 %"],
    ["Basse + fond de sub", "110 Hz", "35 %", "Mixte", "25 %", "40 %"],
], [48, 24, 24, 26, 24, 24])

m.h1("8. Méthodes de travail")
m.h2("Une basse qui passe partout")
m.p("Lancez l'analyseur et appliquez le Tune conseillé. Choisissez Octave ou Mixte, montez Dureté vers 50 % et dosez avec "
    "Mix en écoutant sur de petites enceintes ou un téléphone. Revenez ensuite sur votre système principal pour vérifier "
    "que le grave n'est pas devenu envahissant.")
m.h2("Donner de l'assise")
m.p("Laissez Mix bas et montez Sub entre 20 et 40 %. Le sub suit la basse et s'arrête avec elle : il ne crée pas de "
    "traîne. Comparez souvent avec Sub à 0 %.")

m.h1("9. Valeurs par défaut")
m.table([
    ["Réglage", "Plage", "Défaut"],
    ["Tune", "30 à 200 Hz", "80 Hz"],
    ["Dureté", "0 à 100 %", "40 %"],
    ["Caractère", "Serré, Mixte, Octave", "Mixte"],
    ["Mix", "0 à 100 %", "30 %"],
    ["Sub", "0 à 100 %", "0 %"],
    ["Écoute", "Off / On", "Off"],
    ["Bypass, Tips", "Off / On", "Off, On"],
], [50, 80, 40])
m.space(16)
m.sm("Low Bloom 1.6.0 — Dietcoke audio. Sub d'après le principe de BassKit d'Airwindows (licence MIT). Police Inter (SIL OFL). Construit avec JUCE.")
m.build(sys.argv[1])
