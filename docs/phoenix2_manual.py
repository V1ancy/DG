import os, sys
from manlib import Manual

m = Manual("Phoenix II", "1.11.0",
           "Saturation façon bande, fidèle au JSFX JClones Phoenix, avec modes ACM et Mid/Side.",
           "VST3 (Windows, macOS).", accent="#24797d", header="#dcebea")

m.h1("1. À quoi sert Phoenix II")
m.p("Phoenix II ajoute de la densité et une saturation douce, dans l'esprit des processeurs de type bande. C'est un port en "
    "C++ (JUCE) du JSFX <b>JClones Phoenix</b> 1.1.3, publié sous licence MIT par JClones : même traitement, même "
    "disposition d'interface, avec un rendu lisse et deux réglages en plus, l'<b>ACM</b> et les <b>canaux</b>.")
m.note("Phoenix II ne remplace pas Phoenix dans vos projets : ce sont deux plugins distincts. Le premier Phoenix dose le "
       "traitement plus fort que le JSFX d'origine (sauf en Luster) ; à réglage égal, Phoenix II est donc plus discret.")

m.install("Phoenix II")

m.h1("3. L'interface")
m.image(os.path.join(os.path.dirname(os.path.abspath(__file__)), "phoenix2_interface.png"), 830, 328)
m.p("Glissez verticalement sur un potard ou sur sa valeur ; Maj ralentit le mouvement, un double-clic remet la valeur par "
    "défaut. Pour Brightness et Type, cliquez sur un nom ou sur la case noire ; pour Canaux et ACM, sur le mode voulu. En haut : <b>Presets</b>, le comparateur "
    "<b>A / B</b> (A&gt;B copie le réglage dans l'autre mémoire), <b>Tips</b> pour les info-bulles et <b>Bypass</b>. "
    "La fenêtre se redimensionne en gardant ses proportions.")

m.h1("4. Les réglages")
m.p("<b>Input Trim</b> est le gain avant traitement : plus le signal entre fort, plus il sature. <b>Process</b> est la "
    "quantité de traitement ; à 0 %, le signal passe sans coloration. <b>Output Trim</b> est le gain de sortie. "
    "<b>Auto Gain</b> compense en partie la montée de volume due à Process.")
m.p("<b>Canaux</b> choisit ce qui est traité. <b>Stéréo</b> : gauche et droite, comme l'original. <b>M/S</b> : le centre et les côtés "
    "passent chacun dans leur propre étage, donc un centre fort ne fait plus saturer les côtés. <b>Mid</b> ne traite que le centre, "
    "<b>Side</b> que les côtés ; l'autre partie passe sans saturation ; Input et Output Trim, eux, agissent toujours sur tout le signal. En Mid ou en Side, monter Process change aussi un peu la largeur, puisque le "
    "niveau d'une seule partie bouge : Auto Gain en compense l'essentiel. Un son entièrement centré sonne pareil en stéréo et en M/S.")
m.p("<b>ACM</b> donne à la gauche et à la droite de petits écarts opposés dans la saturation, comme deux canaux d'une "
    "machine analogique jamais tout à fait identiques. Trois modes : <b>discret</b> (0,1 à 0,4 dB d'écart selon la bande, "
    "pour un master), <b>vivant</b> (deux fois plus, pour un bus ou un mix) et <b>ample</b> (trois fois et demie, pour une piste ou un "
    "effet). Plus Process est haut, plus les écarts sont grands. Le grave reste centré et la somme mono change très "
    "peu. Sur <b>off</b>, il n'y a aucun écart. Sur une piste mono, ACM est sans effet. Le discret correspond à l'ancien réglage "
    "à 100 % ; un projet qui utilisait un pourcentage s'ouvre en discret.")

m.h1("5. Brightness et Type")
m.p("Mesures à Process 60 %, Auto Gain actif. Distorsion à 1 kHz, Brightness sur Gold.")
m.table([
    ["Type", "60 Hz / 10 kHz (Gold)", "Distorsion à -12 / -3 dBFS"],
    ["Luminescent", "+0,5 / +0,4 dB", "0,4 % / 2,9 %"],
    ["Iridescent (défaut)", "+0,4 / +0,5 dB", "0,4 % / 2,5 %"],
    ["Radiant", "+0,4 / −1,3 dB", "moins de 0,1 % / 4,4 %"],
    ["Luster", "+0,5 / −1,9 dB", "0,1 % / 10,8 %"],
    ["Dark Essence", "+0,5 / −1,4 dB", "0,1 % / 8,7 %"],
], [50, 55, 65])
m.p("<b>Brightness</b> va du sombre au clair : Opal retire 0,7 à 1,6 dB à 10 kHz par rapport à Gold, Sapphire en ajoute "
    "0,2 à 1,3 dB, selon le type.")

m.h1("6. Valeurs par défaut")
m.table([
    ["Réglage", "Plage", "Défaut"],
    ["Input Trim", "−10 à +10 dB", "0 dB"],
    ["Process", "0 à 100 %", "0 %"],
    ["Output Trim", "−6 à +6 dB", "0 dB"],
    ["Brightness", "Opal, Gold, Sapphire", "Gold"],
    ["Type", "Luminescent, Iridescent, Radiant, Luster, Dark Essence", "Iridescent"],
    ["Auto Gain", "Off / On", "Off"],
    ["Canaux", "Stéréo, M/S, Mid, Side", "Stéréo"],
    ["ACM", "Off, Discret, Vivant, Ample", "Off"],
], [40, 90, 40])
m.sm("Les presets d'usine sont des points de départ ; tous remettent ACM sur off et Canaux sur stéréo.")
m.space(12)
m.sm("Phoenix II 1.11.0 — Dietcoke audio. Traitement et interface dérivés de JClones_Phoenix.jsfx, Copyright (c) 2026 JClones, "
     "licence MIT (texte complet : LICENSES/JClones-MIT.txt, github.com/JClones/JSFXClones). Construit avec JUCE.")
m.build(sys.argv[1])
