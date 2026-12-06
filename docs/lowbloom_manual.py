import os, sys
from manlib import Manual

m = Manual("Low Bloom", "1.2.0",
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
m.p("La fenêtre réunit les potards <b>Tune</b>, <b>Drive</b>, <b>Mix</b> et <b>Sub</b>, les boutons colorés du mode "
    "<b>Harmoniques</b>, le bouton <b>Écoute harmoniques</b>, le menu <b>Presets</b>, le bouton <b>Guide</b> et les "
    "info-bulles. Sous les réglages, le panneau de l'<b>analyseur</b> affiche le spectre des graves, la note dominante, la "
    "part de sub et un Tune conseillé.")

m.h1("4. Harmoniques")
m.p("<b>Tune</b> (30 à 200 Hz, 80 Hz par défaut) est la fréquence en dessous de laquelle les graves sont isolés pour être "
    "renforcés.")
m.p("<b>Drive</b> (0 à 100 %, 40 % par défaut) est l'intensité de la saturation appliquée à ces graves isolés. Plus il est "
    "haut, plus les harmoniques sont nombreuses : le son devient plus dense et plus audible sur les petits haut-parleurs.")
m.p("<b>Harmoniques</b> choisit le type d'harmoniques générées.")
m.table([
    ["Mode", "Ce qui est ajouté (mesuré)", "Pour quoi (suggestion)"],
    ["Serré", "Harmoniques impaires (x3, x5) : grave dense, plus agressif", "Basse rock, densité"],
    ["Mixte (défaut)", "Paires et impaires : le réglage polyvalent", "Basse, synthé basse"],
    ["Octave", "Harmoniques paires (x2, x4), dont l'octave au-dessus : du poids sans charger le sub",
     "Kick, 808, petites enceintes"],
], [30, 90, 50])
m.p("<b>Mix</b> (0 à 100 %, 30 % par défaut) est le niveau des harmoniques ajoutées au signal d'origine. À 0 %, le signal "
    "passe sans changement.")

m.h1("5. Sub : la sous-harmonique")
m.p("<b>Sub</b> (0 à 100 %, 0 % par défaut) ajoute l'octave en dessous de la basse, tirée de la basse elle-même, sans "
    "oscillateur (principe de BassKit d'Airwindows, licence MIT). La bande grave est redressée puis inversée une période "
    "sur deux : le sub suit la forme et le volume de la basse et s'arrête avec elle, en moins de 100 ms.")
m.p("Il est indépendant de Mix et reste discret : à 100 %, il se situe environ 8 dB sous la note. Il est mono. Pour qu'il "
    "suive bien la basse, réglez Tune au-dessus de la note grave ; l'analyseur vous y aide.")

m.h1("6. L'analyseur")
m.p("Cliquez sur <b>Analyser</b>, lancez la lecture du morceau ou d'un passage typique et attendez quelques secondes. Le "
    "panneau affiche le spectre des graves, la <b>note dominante</b>, la <b>part de sub</b> et un <b>Tune conseillé</b>. "
    "Cliquez sur <b>Appliquer à Tune</b> pour l'utiliser.")
m.p("La note dominante est la plus présente dans les graves sur la durée analysée. Le Tune conseillé vaut 1,5 fois cette "
    "note, pour l'inclure entièrement. Les notes sont en notation anglo-saxonne (A1 = 55 Hz).")
m.p("<b>Écoute harmoniques</b> ne fait entendre que ce que le plugin ajoute. Vérifiez ainsi le résultat, puis "
    "désactivez-la : tant qu'elle est active, le signal d'origine est coupé.")

m.h1("7. Presets")
m.table([
    ["Preset", "Tune", "Drive", "Mode", "Mix", "Sub"],
    ["Neutre", "80 Hz", "40 %", "Mixte", "0 %", "0 %"],
    ["Kick", "70 Hz", "45 %", "Octave", "30 %", "0 %"],
    ["Basse électrique", "100 Hz", "35 %", "Mixte", "25 %", "0 %"],
    ["808 / sub", "60 Hz", "50 %", "Octave", "35 %", "0 %"],
    ["Synthé basse", "90 Hz", "40 %", "Mixte", "30 %", "0 %"],
    ["Petites enceintes", "80 Hz", "55 %", "Octave", "40 %", "0 %"],
    ["Densité (serré)", "100 Hz", "60 %", "Serré", "30 %", "0 %"],
    ["Sub discret", "110 Hz", "40 %", "Mixte", "15 %", "25 %"],
    ["Basse + fond de sub", "110 Hz", "35 %", "Mixte", "25 %", "40 %"],
], [48, 24, 24, 26, 24, 24])

m.h1("8. Méthodes de travail")
m.h2("Une basse qui passe partout")
m.p("Lancez l'analyseur et appliquez le Tune conseillé. Choisissez Octave ou Mixte, montez Drive vers 50 % et dosez avec "
    "Mix en écoutant sur de petites enceintes ou un téléphone. Revenez ensuite sur votre système principal pour vérifier "
    "que le grave n'est pas devenu envahissant.")
m.h2("Donner de l'assise")
m.p("Laissez Mix bas et montez Sub entre 20 et 40 %. Le sub suit la basse et s'arrête avec elle : il ne crée pas de "
    "traîne. Comparez souvent avec Sub à 0 %.")

m.h1("9. Valeurs par défaut")
m.table([
    ["Réglage", "Plage", "Défaut"],
    ["Tune", "30 à 200 Hz", "80 Hz"],
    ["Drive", "0 à 100 %", "40 %"],
    ["Harmoniques", "Serré, Mixte, Octave", "Mixte"],
    ["Mix", "0 à 100 %", "30 %"],
    ["Sub", "0 à 100 %", "0 %"],
    ["Écoute harmoniques", "Off / On", "Off"],
], [50, 80, 40])
m.space(16)
m.sm("Low Bloom 1.2.0 — Dietcoke audio. Sub d'après le principe de BassKit d'Airwindows (licence MIT). Construit avec JUCE.")
m.build(sys.argv[1])
