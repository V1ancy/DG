import os, sys
from manlib import Manual

m = Manual("Phoenix", "1.3.0",
           "Saturation et coloration façon bande, d'après le JSFX JClones Phoenix.",
           "VST3 (Windows, macOS).", accent="#b8452c", header="#f5e4de")

m.h1("1. À quoi sert Phoenix")
m.p("Phoenix ajoute de la chaleur, du corps et une saturation douce, dans l'esprit des processeurs de type bande. Un seul "
    "potard dose le traitement, deux sélecteurs choisissent sa couleur. On l'utilise sur une piste pour l'épaissir, sur un "
    "bus pour coller les éléments, ou légèrement sur le master.")
m.p("C'est un port en C++ (JUCE) du JSFX <b>JClones Phoenix</b>, publié sous licence MIT par JClones, lui-même inspiré du "
    "Crane Song Phoenix. Le traitement suit le JSFX d'origine ; l'interface, les presets, l'afficheur et les info-bulles sont "
    "propres à cette version.")

m.install("Phoenix")

m.h1("3. L'interface")
m.p("L'interface reprend celle de Smooth. En haut : le menu <b>Presets</b>, le comparateur <b>A / B</b> (et A \u2192 B pour "
    "copier), <b>Bypass</b> sans clic et <b>Tips</b> pour les info-bulles. À gauche, le grand potard <b>Process</b>, avec "
    "<b>Input</b> et <b>Output</b> en dessous (double-clic : valeur par défaut). À droite, l'afficheur montre la réponse en "
    "fréquence du réglage en cours, mesurée sur une copie du moteur à \u221218 dBFS, les niveaux d'entrée et de sortie et "
    "leur écart. En bas, le panneau <b>Couleur</b> regroupe <b>Brightness</b>, <b>Type</b> et <b>Auto Gain</b>, avec une "
    "description du choix en cours. La fenêtre se redimensionne en gardant ses proportions.")
m.image(os.path.join(os.path.dirname(os.path.abspath(__file__)), "phoenix_interface.png"), 170, 84)

m.h1("4. Les réglages")
m.p("<b>Input Trim</b> (−10 à +10 dB) est le gain appliqué avant le traitement. Plus le signal entre fort, plus la "
    "saturation est sollicitée.")
m.p("<b>Process</b> (0 à 100 %) est la quantité de traitement. À 0 %, le signal passe sans coloration ; plus on monte, "
    "plus la couleur et la saturation sont marquées.")
m.p("<b>Output Trim</b> (−6 à +6 dB) est le gain de sortie, appliqué après le traitement. Il sert aussi à égaliser le "
    "volume entre les modes, qui ne sortent pas tous au même niveau.")
m.p("<b>Auto Gain</b> compense la montée de volume due à Process. Il ne gomme pas les écarts de volume entre les types : "
    "pour comparer deux types à niveau égal, ajustez Output Trim.")

m.h1("5. Brightness et Type")
m.p("<b>Brightness</b> règle la balance sombre / clair, quel que soit le type.")
m.table([
    ["Brightness", "Caractère"],
    ["Opal", "Sombre : aigus en retrait, graves mis en avant. C'est aussi le réglage qui sature le plus."],
    ["Gold (défaut)", "Équilibré : graves et aigus relevés à peu près autant."],
    ["Sapphire", "Clair : le plus d'aigus et d'air (3 à 5 dB d'aigus de plus qu'Opal), le moins de saturation."],
], [35, 135])
m.p("<b>Type</b> choisit le caractère du traitement. Les mesures ci-dessous ont été faites avec Process à 60 %, Brightness "
    "sur Gold et Auto Gain actif.")
m.table([
    ["Type", "Caractère mesuré", "Pour quoi (suggestion)"],
    ["Luminescent", "Clair et ouvert : graves +5 dB, aigus +4 dB. Saturation douce qui monte vite si on pousse.",
     "Voix, guitares, pistes à éclaircir"],
    ["Iridescent (défaut)", "Clair, le plus coloré. Proche de Luminescent, mais c'est le mode qui sature le plus.",
     "Basse, batterie, saturation franche"],
    ["Radiant", "Propre et centré : graves +3 dB, aigus neutres, très peu de distorsion.",
     "Pistes à garder naturelles, batterie"],
    ["Luster", "Le plus discret : presque aucun changement de volume ni de graves, aigus un peu adoucis.",
     "Bus, colle légère, acoustique"],
    ["Dark Essence", "Sombre et chaud : graves +4 dB, aigus en retrait, surtout en Opal.",
     "Master, mix trop brillant"],
], [32, 88, 50])

m.h1("6. Presets")
m.p("Le menu Presets, aussi visible dans la liste de programmes de votre DAW, propose des points de départ. Chaque preset "
    "règle Process, Brightness, Type et Auto Gain. Ce ne sont pas des réglages officiels : affinez-les à l'oreille.")
m.table([
    ["Preset", "Process", "Brightness", "Type"],
    ["Défaut (neutre)", "0 %", "Gold", "Iridescent"],
    ["Piste - chaleur douce", "35 %", "Gold", "Luminescent"],
    ["Voix - présence", "30 %", "Sapphire", "Luminescent"],
    ["Basse - épaisseur", "45 %", "Opal", "Iridescent"],
    ["Batterie - corps", "40 %", "Gold", "Radiant"],
    ["Synthés - brillance", "40 %", "Sapphire", "Iridescent"],
    ["Bus - colle", "30 %", "Gold", "Luster"],
    ["Master - Dark Essence", "25 %", "Gold", "Dark Essence"],
    ["Saturation marquée", "80 %", "Opal", "Iridescent"],
], [55, 30, 40, 45])
m.sm("Tous les presets sauf Défaut activent Auto Gain.")

m.h1("7. Méthodes de travail")
m.p("Partez de Process à 0 %, choisissez le type, puis montez Process jusqu'à entendre l'effet et reculez un peu. Activez "
    "Auto Gain pour juger la couleur sans être trompé par le volume. Pour plus de saturation sans changer de couleur, "
    "montez Input Trim plutôt que Process ; pour plus d'air, passez sur Sapphire.")
m.note("Sur le master, restez léger : un Process de 15 à 30 % en Luster ou en Dark Essence suffit en général à coller le "
       "mix sans le saturer.")

m.h1("8. Valeurs par défaut")
m.table([
    ["Réglage", "Plage", "Défaut"],
    ["Input Trim", "−10 à +10 dB", "0 dB"],
    ["Process", "0 à 100 %", "0 %"],
    ["Output Trim", "−6 à +6 dB", "0 dB"],
    ["Brightness", "Opal, Gold, Sapphire", "Gold"],
    ["Type", "Luminescent, Iridescent, Radiant, Luster, Dark Essence", "Iridescent"],
    ["Auto Gain", "Off / On", "Off"],
], [40, 90, 40])
m.space(16)
m.sm("Phoenix 1.3.0 — Dietcoke audio. Code DSP dérivé de JClones_Phoenix.jsfx (JClones, licence MIT, "
     "github.com/JClones/JSFXClones). Construit avec JUCE.")
m.build(sys.argv[1])
