# Suivi des demandes et du développement

Branche `dev/ffbedition` (ex-`dev/ffbedition8`, renommée le 21/10), poussée sur `origin`. Les 3 jeux (OutRun 2 SP SDX, Hummer Extreme, Sega Race TV)
marchent avec retour de force ; commits signés `njz3 <benjamin.maurin@gmail.com>`, après accord.

Légende : ✅ fait et vérifié · 🔄 en cours · ⏳ à faire · ⚠️ fait, non vérifié

## Demandes

| # | Date | Demande | État |
|--:|:--|:--|:--|
| 1 | 19/10 | Compiler linuxloader avec MSVC | ✅ preset `msvc-x86`, vcpkg x86-windows-static |
| 2 | 19/10 | Format de jeu attendu pour OutRun 2 SP SDX | ✅ dossier du jeu extrait, ELF `Jennifer` (pas de CHD) |
| 3 | 19/10 | Copier OutRun, Hummer, Sega Race TV depuis racecab1 | ✅ `games/outrun2spdx`, `games/hummer`, `games/segaracetv` |
| 4 | 19/10 | Lancer OutRun, vérifier l'affichage, essayer les autres ELF | ✅ |
| 5 | 19/10 | Déboguer en local jusqu'à une partie avec vJoy et retour de force | ✅ OutRun, Hummer |
| 6 | 19/10 | Sega Race TV + network outputs (protocole de sm2-emu) | ✅ SRTV jouable, outputs TCP 8000 / UDP 8001 |
| 7 | 19/10 | Ne plus dépendre d'outputblaster.dll / FFBPlugin | ✅ fichiers mis à la Corbeille, FFB SDL natif |
| 8 | 19/10 | Résoudre le problème des shaders (SRTV) | ✅ programmes ARB NVIDIA traduits, voir journal |
| 9 | 19/10 | Expliquer le blocage « INITIALIZE STEP [4] » | ✅ puis corrigé (réseau, voir journal) |
| 10 | 19/10 | Pas de commit tant que les 3 jeux ne marchent pas avec FFB | règle en vigueur |
| 11 | 19/10 | Retour de force : traduire les effets selon le protocole RS422 (`DRIVEBOARD.md` de BackForceFeeder) | ✅ vérifié sur les 3 jeux avec vJoy |
| 12 | 19/10 | Interface graphique : reprendre celle de sm2-emu (picker de catalogue, paramètres F10) | ✅ picker + F10 (testés par captures automatiques ; à essayer au clavier) |
| 13 | 19/10 | Aspect ratio (original, 4:3, 16:9) et modes d'affichage (fenêtre pixels carrés, fenêtre étirée, plein écran, plein écran étiré) | ✅ `ASPECT_RATIO`, `DISPLAY_MODE`, aussi dans F10 (appliqué en direct) |
| 14 | 19/10 | Tenir ce fichier de suivi | 🔄 |
| 15 | 19/10 | Renommer le fichier de suivi en notes.md | ✅ `NOTES.md` |
| 16 | 19/10 | Commit et push | ✅ `09bc3fd` sur `origin/dev/ffbedition8` (réécrit, voir 18) |
| 17 | 19/10 | Page de réglage des contrôles | ✅ onglet Contrôles de F10 (testé : capture d'un axe vJoy, sauvegarde, rechargement en jeu) |
| 18 | 19/10 | Signer les commits `njz3 <benjamin.maurin@gmail.com>`, pas l'email pro | ✅ config locale du dépôt ; `f118420` réécrit en `09bc3fd`, poussé en force |
| 19 | 19/10 | Build et zip comme une release officielle | ✅ `emulateurs/releases/linuxloader-v3.0.12-ffbedition8-20261019-njz3-win32.zip` |
| 20 | 19/10 | Comparer le FFB avec celui d'un autre fork | ✅ VooDooUdo2 (repris d'Arkhist) : pages 9D/9E/FB à reprendre, et leur sens est le bon ; hyp36rmax : recherche sur OutRun SDX, rien à fusionner |
| 21 | 19/10 | Reprendre la lecture des pages 9D/9E/FB, option d'inversion du sens dans F10 | ✅ testé sur OutRun avec vJoy (pages jouées à 16 ms par pas) |
| 22 | 19/10 | Thread séparé pour le FFB ? (un SideWinder ralentissait flycast) | ✅ thread FFB unique, le dernier état gagne ; OutRun et SRTV testés avec vJoy, Hummer à refaire avec `-c hummer.ini` |
| 23 | 19/10 | F10 : mettre le jeu en pause et afficher la fenêtre devant (invisible pendant le jeu), couper aussi le son | ✅ vérifié par capture en pleine course sur OutRun et SRTV ; arrêt du son à confirmer à l'oreille |
| 24 | 19/10 | Hummer : retour de force sans `hummer.ini` | ✅ carte servo émulée en `AUTO` pour les 4 Hummer ; Extreme vérifié avec vJoy |
| 25 | 19/10 | Hummer : changer la résolution ou remplir la fenêtre | ✅ patch de résolution appliqué à toutes les tailles (demande 29) : l'image remplit la fenêtre de 640×480 à 1920×1080 |
| 26 | 19/10 | Page de contrôles organisée comme celle de Flycast | ✅ testée dans OutRun avec vJoy (capture, jauges, réinitialisation) ; à essayer à la main |
| 27 | 20/10 | Copier R-Tuned et Initial D 4 depuis racecab1, les lancer en local | ✅ les deux affichent leur mode démo ; R-Tuned après 12 fonctions de la libc ajoutées ; Initial D 4 : les taches noires sont des feuilles mortes qui volent, un effet voulu (confirmé par l'utilisateur) |
| 28 | 20/10 | Essayer tous les jeux en différents rapports d'aspect (surtout étiré) et résolutions (640×480 à 1920×1080) | ✅ 5 jeux × 6 résolutions en fenêtre étirée, aspects, plein écran (étiré et 4:3), 3840×2160 ; 2 défauts trouvés et corrigés (OutRun 640×480, Hummer ≤ 1280×720) |
| 29 | 20/10 | Faire aussi les trois tâches proposées : shaders d'Initial D 4, rendu hors écran, alignement de pile | ✅ rendu hors écran et alignement de pile en place ; Initial D 4 : programmes rejetés corrigés, les taches noires sont des feuilles mortes voulues (effet d'automne) |
| 30 | 20/10 | Nouvelle compilation release officielle | ✅ `emulateurs/releases/linuxloader-v3.0.12-ffbedition8-20261020-njz3-win32.zip` (commit `9b84019`) ; 5 jeux lancés depuis le zip |
| 31 | 20/10 | F9 ne quitte pas le picker | ✅ après un jeu, la console du picker gardait le clavier, et le jeu lancé avec Entrée se relançait ; le picker reprend le clavier et relâche les touches. Testé : F9 le ferme après un jeu |
| 32 | 20/10 | Page Contrôles : impossible d'associer des valeurs | ✅ sans `controls.ini` (dossier neuf, picker), la page n'avait aucune ligne ; le fichier est créé avec les valeurs par défaut à l'ouverture. Testé dans un dossier vierge (touche B liée et enregistrée) |
| 33 | 20/10 | Fenêtre étirée / plein écran étiré : impossible de descendre à 512×384 ou 640×480 | ✅ taille minimale de la fenêtre abaissée à 320×240 sous Windows (rendu hors écran) ; OutRun 1024×768 réduit à 400×300, image entière |
| 34 | 20/10 | Taches noires d'Initial D 4 | ✅ normales : des feuilles mortes qui volent (effet d'automne) |
| 35 | 20/10 | OutRun : « DRIVE BOARD FAULT DETECTED (2) OVERCURRENT ALARM » en démo | ✅ la carte servo émulée renvoyait parfois un octet jamais écrit ; elle renvoie maintenant sa dernière réponse. Vu 43 valeurs parasites en 2 min avant la correction |
| 36 | 20/10 | Le bouton Test n'ouvre pas le menu de service ; les autres jeux en ont-ils un ? | ✅ comme segaboot sur une borne : le jeu qui quitte après Test lance son mode test (`JenTest` pour OutRun, `-t` pour les autres), et quitter le menu relance le jeu. Menus vus : OutRun, SRTV, Hummer, Initial D 4 ; R-Tuned : deux fonctions GL d'arrêt manquaient, corrigé |
| 37 | 20/10 | Charger Dead Heat | ✅ jeu Namco ES1, pas Lindbergh (SDL 1.2, ~20 fonctions système ajoutées) ; jouable depuis les demandes 42 et 47, course en MinGW et MSVC à la demande 95 |
| 38 | 21/10 | Boutons vJoy pour tester sans clavier (Coin, Test, Service, Start, vue 1, vue 2...) | ✅ `controls.ini` de `build-mingw` et `build-msvc/Release`, clavier gardé |
| 39 | 21/10 | Mode agent : rendu capturable, télémétrie, image par image, comme sm2-emu et Supermodel | ✅ `--agent` / `--agent-show`, protocole de sm2-emu ; client `scripts/agent/llagent.py` |
| 40 | 21/10 | Finir les menus de service, essayer le mode agent dans tous les jeux avec captures | ✅ menus : sortie du test et job du picker vérifiés ; agent : les 5 jeux, du démarrage au choix de la voiture |
| 41 | 21/10 | Inventaire des jeux Linux de racecab1 | ✅ 18 jeux Linux : 7 Lindbergh, 3 Namco ES1 (Dead Heat, Maximum Heat 3D, Nirin), 3 Namco N2 (Dead Heat Riders, Maximum Tune 3 et 3DX+), Cruis'n Blast, 3 Gaelco (Championship Tuning Race, Ring Riders, Tokyo Cop) ; les autres sont des jeux Windows |
| 42 | 21/10 | Support de Dead Heat | ✅ jouable : course complète en mode agent, menus, menu de test (voir 47) ; son à écouter |
| 43 | 21/10 | Un « windowsloader » pour Sega Rally 3 ou Daytona Championship USA : dans ce projet ? | ✅ réponse : un dépôt à part, qui reprend le code commun (carte servo, JVS, FFB, interface) ; il ne tournerait que sous Windows, ou sous Linux par Wine |
| 44 | 21/10 | Aspect « 4:3 avec bandes noires » : une image 16:9 entière sur un écran 4:3 | ✅ `ASPECT_RATIO = 4:3_LETTERBOX`, aussi dans F10 ; vérifié en mode agent (ID4 en fenêtre et fenêtre étirée, OutRun 1920×1080) |
| 45 | 21/10 | Paramètre « Résolution interne » : taille de calcul et de rendu du jeu, avant l'aspect et le mode | ✅ liste dans F10 (Native, 640×480 à 3840×2160), écrite en `WIDTH`/`HEIGHT` ; OutRun calculé en 1920×1080 |
| 46 | 21/10 | Info-bulle de la résolution interne : les jeux pris en charge | ⚠️ liste et limites tirées de `patchResolution.c` et des essais de la demande 28 ; compilée, pas encore vue à l'écran |
| 47 | 21/10 | Dead Heat : commandes, son, une partie, appels su/sudo, plantage MSVC | ✅ carte d'E/S N2 et carte volant émulées (volant, pédales analogiques, monnayeur, Test, retour de force) ; course jouée, menu de test ; plantage MSVC trouvé et corrigé (mémoire non mise à zéro) ; commandes Linux plus lancées sous Windows ; son non écouté |
| 48 | 21/10 | Nom de cette session | ✅ « MSVC compilation » |
| 49 | 21/10 | Code commun aux deux chargeurs, chargeur Windows | ✅ décision : pas de sous-module commun (il compliquerait les fusions avec upstream) ; `windowsloader` (https://github.com/njz3/windowsloader.git) reste indépendant de linuxloader, projet CMake multiplateforme comme lui ; pas encore commencé |
| 50 | 21/10 | Renommer `dev/ffbedition8` en `dev/ffbedition`, en local et sur origin | ✅ aucune PR ouverte sur l'ancienne branche ; `dev/ffbedition` suit `origin/dev/ffbedition` |
| 51 | 21/10 | Réorganiser l'historique en commits par fonction, pour des PR vers upstream (FFB, interface...) | ✅ 9 commits par fonction + NOTES.md, poussés en force sur `dev/ffbedition` ; arbre final identique ; chaque étape compile (MinGW et MSVC) ; ancien historique dans la branche locale `backup/ffbedition-84d5d1e` ; Linux non essayé |
| 52 | 21/10 | Lancer les jeux depuis le partage de racecab1 (question de la session « Image borne ») | ✅ possible en lecture : Dead Heat lancé depuis `\\racecab1\C\racecab\Games`, rien d'écrit sur la borne ; mais démarrage en 100 s au lieu de 11 s et démo saccadée (données lues par le réseau) |
| 53 | 21/10 | Dossier d'écriture pour UWF : tout en lecture seule sauf un dossier, réglages, NVRAM et fichiers des jeux en overlay ; même spécification pour sm2-emu, Supermodel et Flycast | ⚠️ linuxloader : `--write-dir` / `[Paths] WRITE_DIR`, essayé avec OutRun et Dead Heat (dossiers des jeux intacts) ; spécification envoyée aux trois sessions ; sm2-emu et Supermodel l'ont faite (non commitée) ; Flycast sans réponse |
| 54 | 21/10 | Initial D 5 ne freine pas (signalé par un joueur) : le copier et l'essayer | ✅ copié dans `games/initiald5` ; le frein marche dans le loader : le défaut vient sans doute de la version, de la manette ou du `controls.ini` du joueur (à lui demander) |
| 55 | 21/10 | Quels autres jeux peuvent passer par le linuxloader (question à la session « Image borne ») | ✅ six : Initial D 4 Export (traduction FR), Maximum Heat 3D, Dead Heat Riders, Ring Riders, Tokyo Cop, Gaelco Championship Tuning Race ; copiés de racecab1 dans `games/` |
| 56 | 21/10 | Les faire tous, dans l'ordre | ✅ cinq jouables (ID4 FR, Maximum Heat 3D, Ring Riders, Tokyo Cop, Gaelco Tuning) ; Dead Heat Riders fini à la demande 77 ; détail dans `BILAN.md` |
| 57 | 21/10 | Creuser Initial D 4 FR (écran « Card Stocker Cleaning », image décalée) | ✅ les deux corrigés, démo en français plein écran (voir journal) |
| 58 | 21/10 | Tester aussi les autres nouveaux jeux | ✅ voir 56 |
| 59 | 22/10 | Continuer avec les autres jeux | ✅ voir 56 |
| 60 | 22/10 | Mettre à jour les notes avec les derniers développements | ✅ |
| 61 | 22/10 | Supprimer la copie locale de Cruis'n Blast si plus rien n'est possible dessus | ✅ `games/cruisnblast` (12 Go) mis à la Corbeille |
| 62 | 22/10 | Un bilan par fonction (contrôles, vJoy, FFB, affichage, menu de service...) dans un markdown rempli au fur et à mesure | ✅ `BILAN.md` : tableau par jeu, bilan par fonction, détail par jeu |
| 63 | 22/10 | Ne plus s'arrêter avant d'avoir lancé tous les jeux et fait tous les essais | ✅ sauf Dead Heat Riders (fini à la demande 77) ; jeux Gaelco joués par vJoy le 22/10 au soir |
| 64 | 22/10 | Effacer les copies locales des jeux déjà pris en charge ; retirer FFB Plugin et DLL TeknoParrot de chaque nouvelle copie | ✅ ID4 FR, Maximum Heat 3D, Dead Heat mis à la Corbeille ; copies nettoyées ; restent `deadheatriders`, `gaelcotuning`, `ringriders`, `tokyocop` |
| 65 | 22/10 | (relayée par windowsloader) Titre de fenêtre « titre [nom court] » pour l'autodétection de BackForceFeeder | ✅ toutes les fenêtres (GLUT, GLX, SDL 1.2, SDL, X11) |
| 66 | 22/10 | (relayée par windowsloader) ASPECT_RATIO comme windowsloader : 4:3 et 16:9 = forme du cadre, image à son rapport avec bandes noires, seuls les modes étirés étirent | ✅ |
| 67 | 22/10 | Émuler le son des jeux Gaelco | ✅ carte son émulée (`gaelcoSound.c`) : banque `roms.new`, 16 voies, IMA ADPCM ; vérifié par captures WAV (MinGW et MSVC), pas encore écouté |
| 68 | 22/10 | Essai vJoy des jeux Gaelco après la série de windowsloader | ✅ les trois joués par vJoy (pièce, Start, commandes, retour de force reçu) ; accélérateur de vJoy sur l'axe 3 (vJoy à 4 axes) |
| 69 | 22/10 | Remettre le 4:3 « plein » (16:9 comprimé) et le 16:9 étiré ; ajouter 4:3 et 16:9 recadrés, avec un curseur de recadrage | ✅ `ASPECT_RATIO` = `4:3_STRETCH`, `16:9_STRETCH`, `4:3_CROP`, `16:9_CROP`, `CROP_POSITION` (−100 à 100) ; dans F10 avec le curseur ; 4:3 et 16:9 gardent leurs bandes noires (accord windowsloader) ; vérifié sur Tuning (4:3) et Dead Heat Riders (16:9), MinGW et MSVC compilés |
| 70 | 22/10 | Recadré : montrer quand même les parties coupées, comprimées sur les bords comme sur un cylindre (taille de la zone centrale, rayon de courbure) | ✅ `CROP_BARREL`, `BARREL_CENTER` (%), `BARREL_RADIUS` (%) ; dans F10 (case et deux curseurs, compilé, pas encore vu à l'écran) ; vérifié sur Dead Heat Riders (4:3 recadré) et Tuning (16:9 recadré), MinGW et MSVC compilés |
| 71 | 22/10 | Réglages par jeu et en ligne de commande | ✅ `<nom court>.ini` à côté de `linuxloader.ini` lu à sa place pour ce jeu ; bouton F10 « Sauvegarder pour ce jeu » (copie du fichier commun la première fois, puis les sauvegardes y vont ; compilé, pas encore vu à l'écran) ; `--set SECTION.CLE=VALEUR` répétable, par-dessus le fichier lu ; vérifié en mode agent (fichier du jeu, `--set`, les deux ensemble) |
| 72 | 22/10 | Demander à windowsloader, Flycast, Supermodel et sm2-emu les mêmes réglages d'aspect, de sauvegarde par jeu et de ligne de commande | ✅ spécification envoyée aux quatre sessions (windowsloader en file d'attente) |
| 73 | 22/10 | Que reste-t-il à faire ? | ✅ réponse : Nirin, Maximum Tune 3 et 3DX+, Dead Heat Riders, des vérifications à l'écran |
| 74 | 22/10 | Poursuivre avec les jeux de la borne | ✅ Nirin fini à la demande 77 ; Maximum Tune 3 et 3DX+ aux demandes 78, 82, 88 et 96 |
| 75 | 22/10 | Pause pour redémarrer le PC, puis commit et push | ✅ `0b377d3` poussé (avec les fichiers de Cruis'n Blast, au choix de l'utilisateur) |
| 76 | 22/10 | Reprendre | ✅ voir 74 |
| 77 | 22/10 | Finir Nirin et Dead Heat Riders | ✅ les deux jouables : Nirin (course menée en mode agent et par vJoy) ; Dead Heat Riders (cartes N2 et Kickback émulées, course menée en mode agent, MinGW et MSVC) ; voir journal |
| 78 | 23/10 | Commit et push, puis continuer avec Maximum Tune 3 | ✅ `ea5690e` poussé ; Maximum Tune 3 jouable (démarrage, menu de test, partie, FFB, son en capture WAV) ; lecteur-imprimante de cartes émulé à la demande 82, 3DX+ fait à la demande 88, courses en MSVC corrigées à la demande 96 |
| 79 | 23/10 | Inventaire des jeux Linux de racecab1 (refait) | ✅ 65 dossiers parcourus : 18 jeux Linux (7 Lindbergh, 3 Namco ES1, 3 Namco N2, 2 Cruis'n Blast, 3 Gaelco), 47 Windows ; 15 se jouent, restent MT3DX+ (à copier), les cartes de MT3, Cruis'n Blast (abandonné) ; tableau dans `BILAN.md` |
| 88 | 23/10 | Continuer les jeux et l'intégration, commit à la fin seulement | ✅ Maximum Tune 3 mené par vJoy (entrées corrigées hors mode agent), écriture de la carte vue ; Maximum Tune 3DX+ jouable : démarrage, menus, course, FFB, vJoy, menu de test ; les deux en `WORKING` (voir journal) |
| 90 | 23/10 | Tableau des jeux faits et restant à faire | ✅ donné dans la conversation ; `BILAN.md` à jour |
| 93 | 23/10 | Reste-t-il des jeux ? | ✅ deux jeux incomplets : R-Tuned (course entière, plantage MSVC) et Initial D 4 Japon (carte servo, FFB) |
| 94 | 23/10 | Les faire | ✅ R-Tuned : plus de plantage MSVC, course entière, FFB, menu de test, vJoy ; Initial D 4 Japon : FFB par défaut, course, vJoy (voir journal) |
| 248 | 16/12 | Release -21 et publication sur GitHub | ✅ `9cc8f96` poussé ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261216-21-njz3-win32.zip`, 18 721 900 octets, SHA-256 du zip `7b4e4274…`, de l'exe `bac9878d…` ; https://github.com/njz3/linuxloader/releases/tag/v3.0.15-ffbedition-21 (tag annoté, « Latest »), zip retéléchargé identique ; seuls l'exe et RELEASE.txt changent depuis la -20 ; vérifiée depuis le zip : `--list-games` comme la -20, LINK_ID 2 pour Race TV et Dead Heat, OutRun 2, Race TV et Cruis'n Blast en course (NVIDIA et Intel UHD), Initial D 4, Dead Heat et Nirin sur NVIDIA ; pas essayés : AMD, les bornes, Initial D 5 |
| 247 | 15/12 | OutRun 2 : écran noir au démarrage avec la VSync et le limiteur coupé (retour d'Endprodukt, PR 3) | ✅ `67aff73` poussé ; le jeu décompresse ses fichiers dans ce qui reste d'un budget de 14,6 ms compté depuis le swap et lu après son dessin ; le pilote NVIDIA rend la main du swap aussitôt et attend l'écran dans le premier appel OpenGL de l'image suivante : budget épuisé, `System_Ctrl` reste à l'étape 3 ; `glFinish` après le swap, pour OutRun 2 seulement, si `VSYNC` est actif ou le limiteur coupé ; démarrages réels sur un bureau caché, NVIDIA : -20 bloquée 6 fois sur 6, corrigée 6 sur 6 en 1,4 s ; l'Intel UHD n'avait pas le défaut ; limiteur à 63 sur un écran à 60 Hz corrigé aussi ; pas essayé : fenêtre visible sur un vrai écran, AMD, MSVC, la version sans Rev A ; pas dans la -20, dans la -21 |
| 246 | 15/12 | Publication de la -20 sur GitHub | ✅ https://github.com/njz3/linuxloader/releases/tag/v3.0.15-ffbedition-20 (tag annoté sur `caab21f`, « Latest ») ; notes depuis la -19 ; zip retéléchargé : même SHA-256 `62b920c1…` |
| 245 | 15/12 | Release -20 (PR 3 à 7 d'Endprodukt, soleil d'OutRun 2) | ✅ `caab21f` poussé ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261215-20-njz3-win32.zip`, 18 721 762 octets, SHA-256 du zip `62b920c1…`, de l'exe `217b16cc…` ; l'exe, RELEASE.txt et `lang/` changent depuis la -19 ; vérifiée depuis le zip : `--list-games` comme la -19, LINK_ID 2 = cab2 pour Race TV et Dead Heat, FFB de Race TV, Race TV en course en 1920x1080 et Cruis'n Blast en course (NVIDIA en 21:9 3440x1440, Intel UHD), Initial D 4, OutRun 2, Dead Heat et Nirin sur NVIDIA ; pas essayés : AMD, les bornes, Initial D 5 (pas de programme valide dans `games` ici), FULLSCREEN |
| 244 | 15/12 | OutRun 2 SP SDX : soleil trop blanc par rapport à la borne (retour d'un utilisateur) | ✅ `9e10b57` poussé ; `outrunLensFlareFix` agrandissait avec la résolution les limites du fondu, alors que le jeu place toujours le soleil dans un repère de 800x480 : éclat au maximum presque partout, et jusqu'à 2,4 fois le maximum à gauche ; seul le diviseur du comptage de pixels suit encore la résolution ; vérifié sur la Rev A en démo, 1920x1080 contre 800x480, NVIDIA et Intel UHD ; pas essayé sur AMD, le HD 4600 ni la version sans Rev A ; dans la -20 |
| 243 | 15/12 | Revue des PR 3 à 7 d'Endprodukt | ✅ les cinq fusionnées après corrections, la 6 en dernier ; essayées en MinGW sur NVIDIA, sauf la 4 (plein écran), compilée et relue seulement ; la 6 essayée aussi en MSVC ; PR 3 : OutRun 2 démarre avec `VSYNC = true`, limite d'images gardée ; pas essayé : deux écrans, écran à 144 Hz, AMD, Linux, la manette dans le sélecteur ; dans la -20 |
| 242 | 13/12 | Publication de la -19 sur GitHub | ✅ https://github.com/njz3/linuxloader/releases/tag/v3.0.15-ffbedition-19 (tag annoté sur `086a7fe`, « Latest ») ; notes depuis la -16, la -17 et la -18 n'ayant pas été publiées ; zip retéléchargé : même SHA-256 `74496441…` |
| 241 | 13/12 | Commit, poussée et release -19 (Race TV) | ✅ `086a7fe` poussé ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261213-19-njz3-win32.zip`, 18 710 281 octets, SHA-256 du zip `74496441…`, de l'exe `16a3e507…` ; seuls l'exe et RELEASE.txt changent depuis la -18 ; vérifiée depuis le zip : `--list-games` comme la -18, LINK_ID 2 = cab2 pour 5 jeux, FFB de Race TV, Race TV en 3840x2160 et 1920x1080, et sur l'Intel UHD d'ici Race TV, Cruis'n Blast et l'attract des jeux Gaelco ; PC chargé par d'autres émulateurs pendant l'essai : vitesses basses, pareilles avec la -18 ; Race TV confirmé ensuite sur le HD 4600 avec la version d'essai (demande 240) ; pas publiée sur GitHub |
| 240 | 13/12 | (Essai de la -18 par Image borne) Race TV encore blanc sur le HD 4600 de Racecab2 | ✅ route et voitures encore blanches avec la -18 ; cause trouvée (commentaires GLSL finissant par `\`) et corrigée (`shaderPatches.c`), refus des shaders écrits dans le journal (`glHooks.cpp`) ; confirmé sur le HD 4600 avec la version d'essai (même correctif que la -19) : course complète, aucun shader refusé |
| 239 | 13/12 | Corriger le cadrage de Race TV en 1920x1080 | ✅ `patchResolution.c` : course entière quand la résolution demandée dépasse la fenêtre (rendu hors écran), et en 854x480 ; vérifié de 640x360 à 3840x2160, caché, en fenêtre et BORDERLESS, NVIDIA et Intel ; MSVC compile, pas lancée ; pas dans la -18 |
| 238 | 13/12 | Release -18 (Intel, Cruis'n Blast) | ✅ `0edc066` et `8a57eb8` poussés ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261213-18-njz3-win32.zip`, 18 709 237 octets, SHA-256 du zip `0ea0d336…`, de l'exe `64340881…` ; seuls l'exe et RELEASE.txt changent depuis la -17 ; vérifiée depuis le zip : `--list-games` comme la -17, LINK_ID 2 = cab2 pour 5 jeux, FFB de Race TV, et sur l'Intel UHD d'ici Race TV et Cruis'n Blast en course, l'attract des trois jeux Gaelco et de Nirin ; pas essayée sur les bornes ni sur AMD ; pas publiée sur GitHub |
| 237 | 13/12 | (Bilan d'Image borne, -17 en link) Sur Racecab2 (Intel HD 4600) : décor de Race TV tout blanc en course, Cruis'n Blast qui se ferme au démarrage | ✅ reproduits et corrigés sur l'Intel UHD d'ici (`srtv.c`, `nvProgramToArb.c`, `glHooks.cpp`) : image complète en début de course dans les deux jeux, MinGW et MSVC ; pas essayé sur Racecab2 ni sur AMD (voir journal) |
| 236 | 13/12 | Corriger la luminosité de Cruis'n Blast, puis commiter avec les corrections Intel | ✅ conversion sRGB coupée pendant les copies du loader, et le jeu dessine toujours dans un FBO sRGB (`blitStretching.c`) : même image en fenêtre, hors écran et agrandie ; défaut reproduit ici puis parti ; commité, pas poussé ; pas essayé sur les bornes (voir journal) |
| 235 | 13/12 | (Utilisateur) Cruis'n Blast trop clair au choix de la voiture et en course sur une RTX 3050, bon sur une GTX 1080 : comment est-ce possible ? | ✅ réponse : le jeu demande la conversion sRGB à l'écriture (`GL_FRAMEBUFFER_SRGB`) et la surface où il dessine l'applique ou non, selon le pilote et la fenêtre ; les deux rendus obtenus ici sur la même RTX 3050 (voir journal) ; corrigé à la demande 236 |
| 234 | 13/12 | Des bornes sont en Intel et en AMD : traduire les effets NVIDIA des jeux Gaelco | ✅ `nvEmulation.cpp` : register combiners et programmes de sommets NVIDIA traduits en programmes ARB ; Tokyo Cop, Ring Riders (blanc avant) et Tuning Race (noir avant) jouables sur l'Intel UHD d'ici ; pas essayé sur AMD ni sur le HD 4600 (voir journal) |
| 233 | 13/12 | Chercher la cause des défauts d'image de Racecab2 (Intel HD 4600), par son log ou en forçant l'Intel de ce PC | ✅ pas de log gardé sur la borne ; reproduits ici sur l'UHD (exe à `NvOptimusEnablement` = 0). Nirin : `GL_COLOR_MATERIAL` laissé actif, la couleur des sommets compte deux fois sur Intel ; corrigé dans `glHooks.cpp` (`ShaderColorMaterial`). Tokyo Cop : register combiners NVIDIA absents d'Intel ; cause prouvée, pas corrigé (voir journal) |
| 232 | 13/12 | Prévenir Image borne pour la -17, sans la publier sur GitHub | ✅ posée par Image borne sur les deux bornes (solo et LINK) ; vu par elle : Nirin solo et Tokyo Cop sans leurs erreurs, course de Nirin à deux bornes (LINK_ID 1 et 2) ; course de Tokyo Cop pas jouée ; défauts d'image sur Racecab2 seulement, qui n'a en ce moment qu'un Intel HD 4600 (pilote 20.19.15.5126) : Nirin très sombre en course, Tokyo Cop avec une mauvaise texture sur la console et un sol bleu ; pas urgent, pas cherché |
| 231 | 13/12 | Commit, poussée et release -17 (Nirin en solo, Tokyo Cop) | ✅ `e5e4d28` poussé ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261213-17-njz3-win32.zip`, 18 651 887 octets, SHA-256 du zip `d50068d6…`, de l'exe `fc912da2…` ; seuls l'exe et RELEASE.txt changent depuis la -16 ; vérifiée depuis le zip (Nirin sans sauvegarde : SINGLE ; modèle link inchangé ; Tokyo Cop : plateforme coupée, 57 i/s ; `--list-games` comme la -16 ; LINK_ID 2 = cab2 pour 5 jeux ; FFB de Race TV ; Cruis'n Blast à 60 i/s) ; pas essayée sur les bornes ; pas publiée sur GitHub |
| 230 | 13/12 | Nirin est-il dans la liste Bike3D ; des motos dans les listes voiture ? Les faire ranger par Image borne | ✅ Nirin y était ; Image borne a retiré les motos d'ArcadeLoaders (et variantes), Keisho, Supermodel et MAME3D, et passé 7 motos d'ArcadeLoadersMulti à BikeMulti (10 jeux) ; listes relues, identiques dans l'image et sur les deux bornes ; LinuxLoaderRaw laissée (pas de liste moto Raw) ; affichage dans AttractPlus pas vérifié |
| 229 | 12/12 | Deux demandes d'Image borne (accord du propriétaire) : « LINK ERROR, NETWORK TIMED OUT » de Nirin en solo, « MOTION SYSTEM ERROR! » de Tokyo Cop | ✅ Nirin : sans réglage sauvé et sans `LINK_ID`, le loader écrit `IS_BATTLE = FALSE` (SINGLE) ; Tokyo Cop : plateforme toujours coupée, comme MOTION SYSTEM OFF ; vérifié ici (builds MinGW, MSVC compile), pas essayé sur les bornes ; dans la -17 (voir journal) |
| 228 | 11/12 | Notifier Image borne pour déployer la -16 ; faire une release sur GitHub | ✅ release GitHub `v3.0.15-ffbedition-16` (tag annoté sur `5843e26`, poussé) avec le zip (18 651 248 octets) et les notes : https://github.com/njz3/linuxloader/releases/tag/v3.0.15-ffbedition-16 ; Image borne injoignable (sa session n'apparaît pas dans la liste) : pas prévenue |
| 227 | 11/12 | Que apportent les pull requests de Legired, cassent-elles quelque chose ? | ✅ réponse : ArcServer (cartes d'Initial D 4 / 5 et de Maximum Tune par le code Aime, Initial D en ligne), `[Network] ID_SEAT`, `LINK = AUTO` (bornes trouvées sur le réseau, UDP 50766) pour 12 jeux, lecteurs de cartes réels (PC/SC, PN532, Sega, AIC Pico) ; tout désactivé par défaut ; rien de cassé vu ici après la fusion (LINK_ID, 60 i/s, gain FFB, Cruis'n Blast) ; pas essayé : leurs fonctions elles-mêmes ; NOTES.md repassé en CRLF par leur commit (corrigé à la fusion) |
| 226 | 11/12 | Release avec le gain FFB par jeu | ✅ `f1a6020` ; la poussée a révélé `origin` en avance (PR 1 et 2 de Legired fusionnées le 09/12) : fusion `3b3b795` (seul NOTES.md en conflit), RELEASE.txt complété (`5843e26`) ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261211-16-njz3-win32.zip`, 18 651 248 octets, SHA-256 du zip `b9c0aed1…`, de l'exe `09fd97e3…` ; vérifiée depuis le zip ; Image borne injoignable (sa session n'est pas lancée) : pas prévenue |
| 225 | 11/12 | Ajouter le réglage du gain global par jeu, mis d'office à la valeur qui compense le gain demandé à la servoboard (50 % demandé = 200 % par défaut) | ✅ `[Game.<nom court>] FFB_GAIN` (page Options du jeu, 0 à 400 %), pour tous les jeux qui passent par le modèle de carte servo ; 0 = Auto (défaut) : × 127 / gain `83` demandé par le jeu, recalculé à chaque changement ; le plafond `81` du jeu reste appliqué avant ; vérifié en mode agent sur Race TV (gain 0x40 en attract) : couple max 0,127 à 100 %, 0,252 en Auto (×2), 0,381 à 300 % ; traduit ; pas commité |
| 224 | 11/12 | Le FFB est très faible sur OutRun 2 et Hummer : pourquoi ? | ✅ réponse : ces jeux envoient surtout ressort, amortisseur et secousses ou vibrations, presque pas de couple ; OutRun demande un gain `83 40` (50 %) et un plafond `81 30` (38 %), Hummer ni l'un ni l'autre (défauts 50 %) ; le loader reproduit ces réductions, faites pour le moteur puissant d'une borne ; rien remesuré (jeux absents de ce PC) |
| 223 | 26/11 | Release -15 (RELEASE.txt dans l'archive) | ✅ entrée -15 ajoutée à RELEASE.txt ; `e992861` (RELEASE.txt, `pack-release.py`) et `fee34e1` (NOTES) poussés ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261126-15-njz3-win32.zip` : 22 fichiers (la -14 et `RELEASE.txt`), 18 611 991 octets, SHA-256 du zip `01624510…`, de l'exe `b230ac41…` (le code de la -13) ; vérifiée depuis le zip (`--list-games` comme la -14, LINK_ID 2 = cab2 pour Race TV et Initial D 4 / 5, Cruis'n Blast à 60 i/s) ; Image borne prévenue ; posée sur les deux bornes à la demande de njz3 (`Emulators\linuxloader` et `linuxloader LINK`, 22 fichiers, MD5 relus, `--version` vérifié dans les quatre dossiers ; la -14 sauvegardée dans `_sauvegardes\linuxloader-3.0.15-14-avant-15-20261126` ; RELEASE.txt à côté du README et dans `gameassets`) ; pas relancée en jeu |
| 222 | 26/11 | Ajouter un RELEASE.txt en anglais pour le changelog | ✅ `RELEASE.txt` à la racine du dépôt : les releases de l'édition FFB, la plus récente en tête (3.0.15 -7 à -14 une à une, 3.0.14, 3.0.13 et 3.0.12 résumées), d'après le journal git et NOTES.md ; `pack-release.py` le met à la racine de l'archive (essai : 22 fichiers) ; pas commité, dans la prochaine release |
| 221 | 26/11 | Release -14 (le README dans l'archive) | ✅ `0298b11` (README, `pack-release.py`) et `13f0595` (NOTES) poussés ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261126-14-njz3-win32.zip`, la première faite par `scripts/windows/pack-release.py` : 21 fichiers (la -13 et `README.md`), 18 609 521 octets, SHA-256 du zip `00d90970…`, de l'exe `310c1191…` (le code de la -13, seul le nom de build change) ; vérifiée depuis le zip (`--list-games` comme la -13, LINK_ID 2 = cab2 pour Race TV et Initial D 4 / 5, Cruis'n Blast à 60 i/s) ; Image borne prévenue ; posée par Image borne sur les deux bornes (accord du propriétaire ; `Emulators\linuxloader` et `linuxloader LINK`, 21 fichiers, MD5 relus ; la -13 sauvegardée dans `_sauvegardes\linuxloader-3.0.15-13-avant-14-20261126` ; README.md à côté de l'exe et dans `gameassets`) ; pas relancée en jeu (même code que la -13) |
| 220 | 26/11 | Ajouter le README.md dans l'archive de release, avec les informations pour configurer le link | ✅ README.md : section « Linking cabinets » (les clés `[Network]`, les jeux et leur maximum, un exemple à deux bornes, les pièges) ; `scripts/windows/pack-release.py` dans le dépôt (le script du scratchpad avait été effacé) : l'archive prend `README.md` à sa racine, refuse un `lang/` en CRLF ; archive d'essai faite et relue (21 fichiers) ; pas commité, pas de release |
| 219 | 26/11 | Comment fait-on pour jouer en link à GRID ? | ✅ réponse : GRID est un jeu de windowsloader, pas de linuxloader ; `[Game.grid]` `LINK` = les PC des bornes (jusqu'à 6, la borne 1 en premier, hôte), `CABINET = 0`, pare-feu pour `GRID.exe` ; lié sur les bornes fin octobre (notes de windowsloader) ; la manipulation en jeu pas documentée |
| 218 | 25/11 | Notifie Image borne pour déployer | ✅ demandé (la -13 étant déjà posée) : le nouveau lanceur de link et les modèles cab3 à cab8 ; posés sur les deux bornes (ancien lanceur sauvegardé) ; Build-Config pas encore à jour, le lanceur prend son repli (LINK_ID = la borne, LINK_CABINETS = 2) ; départ en link prévu vers 14 h, aucune ligne « written » attendue sur cab1/cab2 (leurs réglages sont déjà les bons) |
| 217 | 25/11 | Commit, pousse et fait la release (LINK_ID) ; faut-il aussi le nombre maximal de cabines pour certains jeux ? | ✅ `43c83c7` et `042b890` poussés ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261125-13-njz3-win32.zip` (MinGW) ; vérifiée depuis le zip (LINK_ID écrit à l'identique des modèles cab2 et cab4) ; posée par Image borne sur les deux bornes (accord du propriétaire, la -12 sauvegardée), link pas encore lancé. Le nombre : celui des bornes lancées (`LINK_CABINETS`), pas le maximum du jeu, utilisé par OutRun 2, Hummer, R-Tuned, Dead Heat, Max Heat 3D, Maximum Tune (voir journal) |
| 216 | 25/11 | (Image borne, demande du propriétaire) Le link de linuxloader au-delà de deux bornes, jusqu'au maximum de chaque jeu : maximum par jeu, clés pour N bornes, où vit l'ID de chaque borne, ce qui casse un link plus petit | ✅ réponses dans `docs/Link-Cabinets.md` ; rien n'était limité à deux dans le loader (seulement le lanceur) ; nouvelles clés `[Network] LINK_ID` et `LINK_CABINETS`, écrites par le loader dans les réglages du jeu (`linkSettings.c`) pour 15 jeux ; vérifié sur 8 jeux (fichiers identiques aux modèles cab2 et aux exemples cab4) ; MinGW et MSVC ; pas commité, pas de release (voir journal) |
| 215 | 20/11 | (Image borne) Quel réglage d'affichage en super-résolution (1024x384, 1280x480 : pixels 2:1 ; 1280x240 : 4:1 ; 1920x240 : 6:1) pour garder la forme du jeu sur le CRT 4:3 puis doubler en largeur ? | ✅ existe déjà : `ASPECT_RATIO = 4:3` avec `DISPLAY_MODE = BORDERLESS_STRETCH`, le même pour tous les modes, 512x384 compris (jeu 16:9 : 1024x288, 1280x360, 1280x180, 1920x180 avec bandes) ; lu dans `blitPresent`. Posé par Image borne le 20/11 (accord du propriétaire) : `ASPECT_RATIO = 4:3` en 1024x384, 1280x240, 1920x240 et 1280x480 seulement (colonne ASPECT_CHARGEURS de `resolutions.csv`), ORIGINAL ailleurs ; vérifié à l'écran sur les deux bornes en 1024x384 pour les 17 jeux solo : 16:9 en 1024x288 avec bandes, l'image 512x384 doublée, 4:3 plein écran ; 1280x240 et 1920x240 pas encore vus |
| 214 | 19/11 | Pousse et fait une release. Notifie Image borne pour déployer | ✅ `dev/ffbedition` poussé (`525da3c`) ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261119-12-njz3-win32.zip` (MinGW : arrêt du retour de force à la sortie, diagnostic des DLL) ; vérifiée depuis le zip ; posée par Image borne sur les deux bornes (accord de njz3, la -11 sauvegardée) ; essai du volant avec BFF laissé à njz3 (voir journal) |
| 213 | 19/11 | Fait un merge avec upstream | ✅ rien à fusionner : `upstream/main` (`96334eb`, 11/11) déjà dans `dev/ffbedition` (fusion `40b80ef`), aucune autre branche ni étiquette nouvelle (`v3.0.15` la dernière) |
| 212 | 19/11 | Un utilisateur : le loader plante sur plusieurs jeux, ce qui n'était pas le cas avant (journal `support/zhomgmyf1`) | 🔄 -10, The House of the Dead 4 : `ll-deps\libgcc_s_dw2-1.dll` ne se charge pas, d'où les `_Unwind_*` introuvables (exceptions C++ impossibles) ; mêmes messages reproduits ici en retirant `ll-deps\libwinpthread-1.dll` (le zip a les deux) ; le journal dit maintenant l'erreur Windows et la DLL manquante (ou seulement en 64 bits sur le PATH) ; la fin du jeu (code 0, sans erreur) pas expliquée ; pas commité (voir journal) |
| 211 | 19/11 | Fait l'arrêt du retour de force à la sortie d'un jeu | ✅ `sdlFfbStop()` (effets arrêtés et détruits, volant fermé, jamais rouvert, 300 ms d'attente au plus) puis couple nul `84 01 00 05` (et sinus nul) avant « mame_stop » pour les trames servo ; appelés dans `sdlQuit()`, à `exit()` (`atexit`), `abort()`, assertion du jeu, sortie de l'agent ; essayé sur vJoy en course de Cruis'n Blast, sortie de l'agent et fenêtre fermée ; MinGW et MSVC ; pas commité (voir journal) |
| 210 | 19/11 | Fait une release et notifie Image borne pour déployer | ✅ `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261119-11-njz3-win32.zip` (MinGW, `22a2a20` : luminosité après Tab, View, Tunes et clavier PIN de Cruis'n Blast) ; vérifiée depuis le zip ; Image borne prévenue pour déployer, avec le changement du menu de l'opérateur (ViewChange y revient en arrière) ; posée par Image borne sur les deux bornes (accord de njz3, la -10 sauvegardée), essayée sur racecab1 : luminosité après Tab, View, Tunes et la touche 5 du pavé numérique au test des contacts, bons (voir journal) |
| 209 | 18/11 | Cruis'n Blast : laisser Start seul, une info-bulle disant qu'il sert de boost ; le clavier PIN mappable, le pavé numérique par défaut | ✅ info-bulle de Start (et des touches du clavier) dans Contrôles ; 12 actions Keypad0..9, KeypadStar, KeypadHash ([Driving]), pavé numérique par défaut (# sur Entrée et le point), aussi pour les `controls.ini` déjà écrits ; le jeu les lit aux emplacements 0x167..0x172, vérifié au test des contacts touche par touche ; traduit ; pas commité (voir journal) |
| 208 | 18/11 | Cruis'n Blast : le test des entrées du menu de service, toutes mappées et configurables dans les contrôles ? Et la luminosité qui baisse fortement après Tab | ✅ View et Tunes du jeu n'étaient reliés à rien (ViewChange allait sur Vol -, CardInsert sur Vol +) : ViewChange sur View, MusicChange sur Tunes, entrées sans effet retirées (`remapPerGame`), vérifié au test des contacts ; luminosité : le jeu active `GL_FRAMEBUFFER_SRGB`, que `glPopAttrib` ne rendait pas après le menu, rendu à la main (`guiOverlay.cpp`), vérifié fenêtre visible ; commande d'agent `menu settings N` ; pas commité, pas essayé sur les bornes (voir journal) |
| 207 | 18/11 | Demander à windowsloader ce qu'il va implémenter pour l'arrêt du FFB, et proposer un plan équivalent | 🔄 réponse de Windows loader (code local, pas commité) : à `ExitProcess` et `TerminateProcess` du processus lui-même, `SDL_StopHapticEffects` puis `SDL_CloseHaptic` dans le fil des commandes (300 ms d'attente au plus), volant jamais rouvert, puis trame 84 de couple nul avant « mame_stop » pour ses trames servo ; rien pour un plantage ou un kill ; pas essayé sur un volant. Plan équivalent proposé à njz3 (voir journal) ; fait à la demande 211 |
| 206 | 18/11 | Quand on quitte un jeu, est-ce que les effets FFB sont bien tous arrêtés ? | ✅ réponse d'après le code : non dans tous les cas. Échap et fenêtre fermée : `SDL_Quit` retire les effets, mais le fil du FFB tourne encore ; « mame_stop » par `atexit`. `exit()` du jeu : « mame_stop » seul. Plantage ou kill : rien. `sdlFfbShutdown()` n'est jamais appelé |
| 205 | 18/11 | (Image borne) Modèle solo de Cruis'n Blast (`saves_single`, accepté par njz3) : avec `--seed-dir saves_single`, un jeu sans `saves_single\<jeu>` part-il vide ? Un fichier absent du modèle est-il encore lu dans le dossier du jeu ? | ✅ réponse d'après `writeDir.c` : rien ne part vide, le dossier d'écriture est une couche sur le dossier du jeu (lecture : le sien, sinon celui du jeu) ; sans `SEED\<jeu>`, comme sans `--seed-dir` ; un fichier absent du modèle est lu comme avant ; `saves_single` relatif au dossier de `linuxloader.exe`. Posé ensuite par Image borne sur les deux bornes (accord de njz3), modèle à côté de `linuxloader.exe`, ancien lanceur sauvegardé ; pas essayé, le dossier solo existant déjà (voir journal) |
| 204 | 18/11 | Commit et pousse. Fait une release | ✅ fenêtre d'options du picker commitée (`c4075ec`) et poussée sur `dev/ffbedition` ; `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261118-10-njz3-win32.zip` (MinGW) ; vérifiée depuis le zip : Cruis'n Blast et Race TV à 60 i/s ; Image borne prévenue ensuite ; posée par Image borne sur les deux bornes (accord de njz3, la -9 sauvegardée), pas essayée en jeu sur les bornes (voir journal) |
| 203 | 17/11 | (Image borne) Cruis'n Blast lancé par linuxloader depuis AttractPlus : quels fichiers ajoutés au dossier du jeu retirer (plugin FFB, TeknoParrot, `fmod.dll`), comment préparer les dossiers d'écriture solo et link, le solo avec Network On | ✅ aucun de ces fichiers n'est utilisé (FMOD vient de `utils\*.so`) ; vérifié ici sur un dossier réduit à ce qu'Image borne garde, avec un `--seed-dir` qui met Network On : course seule, 1 humain et 9 IA ; conseil envoyé : copier une fois le `cruisnblast\` déjà réglé dans chaque dossier d'écriture, Network Off pour le solo. Fait par Image borne le 17/11 (voir journal) : Cruis'n Blast passé de TeknoParrot à LinuxLoader dans AttractPlus, modèles link amorcés par `--seed-dir`, solo réglé à la main sans modèle dans l'image ; essayé en solo et en link par les lanceurs |
| 202 | 17/11 | Cruis'n Blast est normalement déjà présent sur les bornes | 🔄 Image borne l'avait dit absent ; demandé à Image borne : le chercher sur les deux bornes (lecture seule : ELF `game` à côté de `pmuser`, `SpecTex.ppm`, `eeprom.bin`, ou une entrée d'AttractPlus), puis, avec l'accord du propriétaire, l'essayer seul avec la -9, puis en link (Network on, machine ID 0 / 1). Trouvé sur les deux bornes, identique : `C:\Racecab\Games\Cruisn Blast 1.25 - Raw Thrills PC based`, lancé par TeknoParrot depuis AttractPlus ; son `game` a la même empreinte que le nôtre (le dump déchiffré, `CDB5F6B6…`), `game.Backup Original` est la version chiffrée ; réponse à Image borne : lancer `game` tel quel, rien à renommer, les écritures vont au dossier d'écriture ; pare-feu des bornes désactivé. Solo ✅ sur racecab1 (Image borne, accord du propriétaire, `--write-dir` à part) : 60 i/s en 1920x1080, étalonnage du volant et du gaz au premier lancement, course à Londres, retour de force, sortie par Échap ; « Serial Number mismatch » dans errorlog.txt (audit de TeknoParrot contre le dongle émulé 0xC0FFEE). Menu de l'opérateur : Scroll Up / Down = actions Up / Down de [Driving] (pas MusicChange ni les flèches, non liées), Select = Test, Exit = Service. ✅ Link entre les deux bornes (Image borne, 17/11) : course commune à Londres à 2 humains et 8 IA, PLAYER1 et PLAYER2 au classement, retour de force des deux côtés (voir journal) |
| 201 | 17/11 | Faire la release et prévenir Image borne | ✅ `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261117-9-njz3-win32.zip` (MinGW, `30c5982` : Cruis'n Blast et son link, sans la fenêtre d'options du picker) ; vérifiée depuis le zip : Cruis'n Blast et Race TV à 60 i/s ; posée par Image borne sur les deux bornes (accord du propriétaire, la -8 sauvegardée) ; Dead Heat, Initial D 5 et Race TV essayés sur racecab1 ; Cruis'n Blast pas copié, son link pas essayé (voir journal) |
| 200 | 17/11 | Commit et push de Cruis'n Blast ; regarder son mode link | ✅ `57fe5ad` poussé (le port, sans la fenêtre d'options du picker, toujours à l'essai) ; link : celui du jeu (réglage Network de son menu, machine ID 0 à 7, UDP 46500 et TCP vers l'hôte de la course), rien à émuler ; ✅ ici à deux copies (`LOCAL_LINK_ADDRESS` 127.0.0.2 / .3) : « Linked Game Starting », course à Londres à 2 humains et 8 IA, PLAYER1 et PLAYER2 ; pour deux PC, eth0 = l'adresse du PC quand Network est on (`cruisnBlastLinked`), vérifié ici sur une copie (192.168.1.134) ; MinGW et MSVC ; pas essayé sur les bornes ; commité et poussé le 17/11 (voir journal) |
| 199 | 16/11 | Les autres jeux comme Batman sont-ils pris en charge par le fork ? | ✅ non : ni Batman, ni Cars, ni Dirty Drivin', ni H2Overdrive (jeux Windows, `BILAN.md`) ; jeux de volant du fork donnés dans la conversation (MotoGP, Superbikes 3, Speed Driver, Maximum Tune 4…) |
| 198 | 16/11 | Reprendre la branche `rawthrills` du fork d'aderumier pour les jeux pas encore pris en charge ; puis porter Cruis'n Blast | 🔄 branche récupérée (`fork-aderumier/rawthrills`, 84 commits, jeux sous Linux seulement) ; Cruis'n Blast 1.25 copié de racecab1 (`games/cruisnblast`, 11,9 Go, `game` = le programme déchiffré, CRC 0xb919dbd6) ; ✅ porté dans notre loader Windows : calibrage du volant, menu de test, attract, partie au volant (course à Londres), FFB, son FMOD et SDL 1.2 ; la mémoire saturée venait de notre ALSA (FMOD écrivait sans fin dans une file SDL, 2,7 Go) ; en mode agent seulement, pas sur un vrai écran ni sur les bornes ; commité et poussé (`57fe5ad`, voir journal) |
| 197 | 16/11 | (njz3, relayé par Windows loader Berstett) Régler les options d'un jeu depuis le picker, sans le lancer, comme windowsloader | ✅ bouton « Options du jeu (O) » sur la fiche du jeu, touche O, Y à la manette : la page « Options du jeu » du menu en jeu, les réglages lus comme le jeu les lit, « Sauvegarder » écrit `[Game.<nom court>]` dans le fichier que le jeu lit, dossier d'écriture compris (sa copie, faite si besoin ; rien d'écrit s'il ne peut pas l'être, demande de njz3 en suite) ; MinGW et MSVC ; fenêtre pas essayée à la main (voir journal) ; commité (`c4075ec`, 18/11), dans la -10 |
| 196 | 14/11 | Release avec la correction d'Initial D, Image borne prévenue pour le réessayer | ✅ `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261114-8-njz3-win32.zip` (MinGW, `edef2f0`) ; vérifiée depuis le zip : les trois Initial D en rendu hors écran (mode agent caché), Dead Heat, Race TV avec les gains du FFB ; posée par Image borne sur les deux bornes (la -7 gardée) ; racecab2 en 1024x768 : Initial D 4 Export, 4 Rev B et 5 Export s'affichent à 60 i/s (noirs avec la -7), Dead Heat et Race TV comme avant ; en 640x480 (racecab2) aussi, les trois Initial D à 60 i/s ; l'œil du propriétaire à faire (voir journal) |
| 195 | 14/11 | (Image borne) Initial D 4 Export, 4 Japon et 5 Export : image noire sur les bornes en 1024x768 et 640x480 (60 i/s, les autres jeux s'affichent) | ✅ cause : un écran plus petit que l'image du jeu (1360x768) fait passer au rendu hors écran, et l'émulation des pbuffers (`pbufferBindDrawable`) rendait la fenêtre par `glBindFramebuffer(…, 0)` sans la redirection : Initial D dessinait dans la vraie fenêtre, jamais montrée. Reproduit ici en mode agent caché (même rendu hors écran, images à 0) ; corrigé (`blitRedirectFramebuffer(0)`), les trois Initial D affichent leur image ; MinGW et MSVC ; pas commité, pas de release (voir journal) |
| 194 | 12/11 | Prévenir Image borne pour déployer la -7 | ✅ posée par Image borne sur racecab1 et racecab2 (accord du propriétaire), `--version` et SHA-256 vérifiés, ini et dossier d'écriture pas touchés ; la 20261103 gardée dans `C:\Racecab\_sauvegardes\linuxloader-3.0.14-20261103-avant-3.0.15-20261112-7` ; Race TV (cab1) et Initial D 5 Export (cab2) : attract à 60 i/s, FFB envoyé à vJoy (34 et 32 paquets), pas d'erreur ; FFB au volant pas encore essayé (au propriétaire) |
| 193 | 12/11 | Faire la -7 | ✅ `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261112-7-njz3-win32.zip` (MinGW, `40b80ef`, le même code que le build de test de la demande 192 essayé sur racecab1) ; vérifiée depuis le zip : Race TV avec les gains du FFB, Dead Heat ; pas déployée, Image borne pas prévenue (voir journal) |
| 192 | 12/11 | Tester la fusion 3.0.15 sur racecab1 (pousser avant : `40b80ef` poussé) | ✅ build de test `…-v3.0.15-ffbedition-20261112-mergetest-njz3-win32.zip` (pas une release), vérifié depuis le zip ici (Race TV, FFB) ; essayé par Image borne sur racecab1 (accord du propriétaire, attract seulement) : Race TV, Initial D 4 et 5 Export, Dead Heat, OutRun 2 SP SDX comme la version installée (20261103, pas la -6) ; FFB au volant et gains pas essayés (voir journal) |
| 191 | 11/11 | Un pull, puis un merge avec upstream | ✅ rien de neuf sur `origin` ; upstream 3.0.15 (`96334eb`) fusionné, 10 fichiers en conflit résolus ; MinGW et MSVC compilent ; Race TV, Dead Heat, Initial D 4 et 5 Export essayés en mode agent ; pas poussé (voir journal) |
| 190 | 10/11 | Une release | ✅ release MinGW 3.0.14 -6 du 10/11 (`releases/linuxloader-v3.0.14-ffbedition-20261110-6-njz3-win32.zip`) depuis `d49aebc` (gains par effet du FFB), vérifiée depuis le zip (voir journal) |
| 189 | 10/11 | Pour le FFB, un gain par effet (ressort, sinus, couple constant, damper) à régler dans l'ini | ✅ `FFB_CONSTANT_GAIN`, `FFB_SPRING_GAIN`, `FFB_DAMPER_GAIN`, `FFB_SINE_GAIN` dans `[ForceFeedback]`, en %, 100 par défaut ; vérifiés en mode agent pour le couple et le damper ; MinGW et MSVC compilent (voir journal) |
| 188 | 10/11 | Une release | ✅ release MinGW 3.0.14 -5 du 10/11 (`releases/linuxloader-v3.0.14-ffbedition-20261110-5-njz3-win32.zip`) depuis `3b589c1`, vérifiée depuis le zip (voir journal) |
| 187 | 10/11 | Sous le curseur de zone morte de la direction, dire que certains jeux comme OutRun 2 SP SDX ont besoin d'une petite valeur | ✅ phrase sous `Steer_DeadZone` (`guiControls.cpp`), traduite en français avec les deux textes du relief 3D qui manquaient (`fr.po` complet) ; MinGW et MSVC compilent ; pas vue à l'écran |
| 186 | 10/11 | (un utilisateur, GTX 1080) OutRun 2 SP SDX très lent, journal rempli de l'avertissement GL 131222 | ✅ 60 i/s chez lui avec `DEBUG_MSGS = false` ; ces messages ne sortent qu'avec `DEBUG_MSGS = true` (défaut : non) ; ils sont maintenant limités à 5 par ID (les erreurs toujours), journal de Race TV 4 Mo → 17 Ko en 50 s ; la lenteur n'est pas reproduite : Race TV à 60 i/s avec ou sans ces messages (RTX 3050, journal dans un fichier), OutRun 2 pas essayé (pas de copie ici). Son « Original point error » avec les zones mortes à 0 : passe avec une zone morte non nulle ; sans doute le vrai volant, dont la position écrase celle que `driveBoard.c` simule pendant le centrage (`sdlInput.c`), lu dans le code, chargeur pas modifié |
| 185 | 10/11 | Un pull, puis une release | ✅ pull des demandes 181 à 183 (`708d0fd`) ; release MinGW 3.0.14 -4 du 10/11 (`releases/linuxloader-v3.0.14-ffbedition-20261110-4-njz3-win32.zip`), vérifiée depuis le zip (voir journal) |
| 184 | 10/11 | Un pull, puis un merge avec upstream | ✅ rien de neuf : `upstream/main` toujours à `87ffd44` (v3.0.14), déjà dans `dev/ffbedition` |
| 183 | 10/11 | Troisième journal d'antonioeves : corriger, commit, push, release ; prévenir Windows loader Berstett | ✅ `3e7e9e4` : périphérique audio au-dessus de 48 kHz, le son fait à 48 kHz ; `dev/release/linuxloader-v3.0.14-ffbedition-20261110-3-njz3-win32-msvc.zip` ; session prévenue ; pas essayé sur un vrai périphérique à 192 kHz |
| 182 | 10/11 | Plus de messages dans le journal pour le Hummer d'antonioeves, recompiler et lui envoyer | 🔄 `4ccffb0` : étapes du son et entrée/sortie du `main()` du jeu dans tout journal ; `dev/release/linuxloader-v3.0.14-ffbedition-20261110-2-njz3-win32-msvc.zip` ; en attente de son journal |
| 181 | 10/11 | (un utilisateur, antonioeves) Hummer Extreme MDX ne se lance pas ; la fin du jeu dans le journal ; une release pour la lui transmettre | 🔄 cause inconnue, en attente de son journal avec cette release ; `36fd28f` : code de sortie et rapport de plantage dans le journal ; `dev/release/linuxloader-v3.0.14-ffbedition-20261110-njz3-win32-msvc.zip` |
| 180 | 03/11 | Commit, push, release, Image borne prévenu | ✅ `3ee5c83` poussé (caméra muette 3 s : de retour à sa prochaine image) ; release 3.0.14 du 03/11 (`…-20261103-njz3`) vérifiée depuis le zip ; déployée par Image borne sur les deux bornes, caméra vue dans les deux jeux ; crédits effacés sur les bornes par Image borne, attract revenu (voir journal) |
| 179 | 03/11 | Demander à Image borne de tester les caméras, la lumière allumée ; son résultat | 🔄 racecab1, release -3 : Dead Heat montre l'image de la DV20 (la salle était sombre le 01/11) ; Maximum Heat 3D : la caméra donne ses images 103 s puis plus rien pendant 3 s, et le loader passait à l'image fixe pour toute la partie. Le silence de 3 s ne coupe plus la caméra : l'image fixe le temps du silence, la caméra dès qu'elle revient, la durée du silence dans le journal (voir journal) |
| 178 | 03/11 | (Image borne, accord du propriétaire) Effacer les crédits d'Initial D 4 Export et 5 Export, qui commencent seuls une partie en link | ✅ crédits dans `sram.bin` (pas `eeprom.bin`) ; outil `linktest-logs\tools\lindbergh_credits.py` (lecture, `--set 0`), essayé sur une copie du modèle de cab1 : Initial D 5 revient à son attract ; envoyé à Image borne, qui les efface sur les bornes (voir journal) |
| 177 | 03/11 | (Image borne) Les trois VS essayés sur les bornes avec les séquences de la demande 176 | ✅ Race TV, Initial D 4 Export et Initial D 5 Export en course commune sur racecab1 et racecab2 (release -3 de l'image, lanceur de link, à distance) ; vjoyd complété de Haut / Bas par Image borne (voir journal) |
| 176 | 03/11 | Trouver les séquences VS de Race TV, Initial D 4 Export et Initial D 5 Export à deux copies sur ce PC, les transmettre à Image borne | ✅ les trois en course commune ici (release -4, réglages link des bornes) ; Initial D 4 et 5 : menus aux entrées Up / Down (pas au volant), Start = OK, mode « In-store Battle » / 店内対戦 ; séquences, captures et journaux envoyés à Image borne (`linktest-logs\vs-sequences`, voir journal) |
| 175 | 03/11 | Demander à Image borne si Race TV, Initial D 4 Export et 5 Export ont été essayés en link | ✅ réponse : depuis le 31/10, aucune course commune ; Race TV et Initial D 4 Export réseau établi mais menus à minuterie trop rapides à distance (01/11, release 20261031-5) ; Initial D 5 pas essayé depuis le 26/10 ; Race TV avait couru à deux le 26/10 ; aucun journal gardé |
| 174 | 03/11 | Que reste-t-il à faire pour le link ? | ✅ donné dans la conversation : Initial D 4 japonais (Server Box imité, réseau qui ne démarre pas à deux copies), Race TV, Initial D 4 et 5 Export (VS jamais atteint sur les bornes) ; et vérifier les NVRAM des dossiers d'écriture des bornes |
| 173 | 02/11 | Merge avec upstream | ✅ rien de neuf : `upstream/main` (`87ffd44`, v3.0.14) et `bobby/jvs-passthrough-rewrite` déjà dans `dev/ffbedition` |
| 172 | 02/11 | Pull et merge d'upstream ; pousser `main` | ✅ `dev/ffbedition` à jour, upstream déjà fusionné le 30/10 ; `main` avancé sur `upstream/main` (`9aa6e3e` → `87ffd44`) et poussé sur `origin` |
| 171 | 01/11 | (Image borne) Release -3 déployée : Maximum Heat 3D net en 2D et relié, mais l'image de la caméra est noire sur les deux bornes, Dead Heat et Maximum Heat 3D (webcam « DV20 USB CAMERA » ouverte, « gives its pictures ») ; salle sombre ou images noires ? | 🔄 traces ajoutées (types d'image de la caméra, celui lu, luminosité de ses images, `LL_CAMERA_BMP`) ; `689b8a1` poussé ; release 3.0.14 -4 du 01/11 ; Image borne prévenu pour la déployer et relever les traces (voir journal) |
| 170 | 01/11 | Commit, push, release (2D et caméra), Image borne prévenu pour la déployer ; le link de R-Tuned sur les bornes (essai d'Image borne) | ✅ `2714677` poussé ; release 3.0.14 -3 du 01/11 vérifiée depuis le zip (voir journal) ; Image borne prévenu (déploiement avec l'accord du propriétaire). R-Tuned relié sur les bornes : les `sram.bin` des dossiers d'écriture étaient ceux d'une borne seule, remplacés par les modèles |
| 169 | 01/11 | Faire les deux : Maximum Heat 3D en 2D, et la caméra de Dead Heat et Maximum Heat 3D (demandes du propriétaire via Image borne) | ✅ `[Game.maxheat3d] STEREO_3D` (2D par défaut) ; caméra V4L2 émulée (`CAMERA` AUTO / PICTURE / OFF / nom, `CAMERA_PICTURE`) : image fixe et webcam du PC vérifiées ici (voir journal) |
| 168 | 01/11 | Le cadre « USB DONGLE ERROR » de 3DX+ en link (essai d'Image borne) ; commit, push, release, déploiement par Image borne | ✅ la borne a deux clés HASP, le loader n'en listait qu'une : en link l'écran titre ferme la seconde ; `1e97a9f` poussé ; release 3.0.14 -2 du 01/11 (voir journal) ; Image borne prévenu pour la déployer |
| 167 | 01/11 | Continuer le link de Nirin ; puis commit, push, release, envoi à Image borne | ✅ bataille engagée à deux copies (voir demande 165) ; `0ffc628` poussé ; release 3.0.14 du 01/11 (`…-20261101-njz3`, voir journal) ; Image borne prévenu |
| 166 | 01/11 | Disque presque plein : effacer les fichiers temporaires de la session et les jeux déjà reliés et fonctionnels | ✅ scratchpad 3,5 Go → 13 Mo (scripts, réglages des bornes et outils gardés) ; effacés de `games\` (tous présents sur `\\racecab1\C\racecab\Games`) : Maximum Tune 3 et 3DX+, Hummer, Dead Heat, Dead Heat Riders, R-Tuned, OutRun 2, Tuning Race, Tokyo Cop, Ring Riders ; gardés : Nirin, Initial D 4 japonais, Initial D 4 et 5 Export, Race TV. C: 29 Go libres → 56 Go |
| 165 | 01/11 | Étudier le code de Nirin pour son link | 🔄 cause principale trouvée : la borne lance `a.elf -netuse` (`exec/init`), le loader sans argument ; sans `-netuse`, ni `clNetwork` ni `clBattle`. `mainW.cpp` ajoute `-netuse` à Nirin. Ici à deux copies : « Network Checking » MINE / LINK, paquets UDP 10001 dans les deux sens ; **bataille engagée à deux copies** (« New Challenger! », course choisie ensemble, course à 4 avec 2P) : la cause du blocage était ma graine `PCB_ID = 2`, refusée pour sa somme de contrôle (les deux copies étaient la borne 1) ; traces de la bataille dans le log (`patch.c`) ; rien de commité |
| 164 | 31/10 | Demander à Image borne d'essayer le link de Hummer, Race TV, Initial D 4 Export et Initial D 5 Export | 🔄 Hummer relié sur les bornes (« NETWORK PLAY FOR UP TO 2 MACHINES », course à deux, chacun voit l'autre) ; Race TV et Initial D 4 Export : adresses prises (« Link: this cabinet's address is … »), mais le duel pas atteint (menus à minuterie, commandes à distance trop lentes : à essayer au volant) ; Initial D 5 Export pas lancé. Le script des bornes passe déjà les clés [Network] par --set |
| 163 | 31/10 | Commit, push, une release, Image borne prévenue | ✅ `adbf179` poussé (clé HASP de 3DX+, traces des Maximum Tune) ; `releases/linuxloader-v3.0.14-ffbedition-20261031-6-njz3-win32.zip` ; Image borne prévenue (voir journal) |
| 162 | 31/10 | Continuer à étudier le code de 3DX+ pour son duel en link | ✅ relié en duel sur les bornes (linktest7, voir journal de la demande 163) ; traces internes du jeu dans le log (`clLogBuf::sync` remplacé, `patch.c`), build `…-linktest5-…` : l'écran du duel s'ouvre sur les bornes mais se valide seul (front de l'accélérateur) ; clé HASP de 3DX+ corrigée (`/proc/bus/usb/devices`), build `…-linktest7-…` (traces des pédales vues par le jeu) envoyé à Image borne (voir journal de la demande 161) |
| 161 | 31/10 | Maximum Tune 3DX+ en link (les deux bornes se disent ID:1) ; un pull ; commit, push, une release si nécessaire | 🔄 3DX+ lit `/tmp/data/etc/testmode.lua` (Maximum Tune 3 : `/tmp/data/testmode.lua`) : le loader y lit TotalMachine pour 3DX+, ses réglages pour les bornes à refaire ; pull des demandes 159 et 160 ; `2d7b304` poussé ; `releases/linuxloader-v3.0.14-ffbedition-20261031-5-njz3-win32.zip` (MinGW : la -4 plus le link DHR / MT3, les demandes 159 et 160, le correctif 3DX+) ; 3DX+ relié ici à deux copies (PCB ID lus, sessions établies, partie lancée), réglages des bornes refaits ; -5 déployée par Image borne, 3DX+ relié sur les bornes au démarrage, le duel (Accepting VS / Buy in race and challenge) vérifié ici ; sur les bornes l'écran du duel n'apparaît pas (getConnectCount < 2 après une première connexion refermée), l'ordre de démarrage n'y est pour rien (mt3dx4), cause pas trouvée, duel en pause (voir journal) |
| 160 | 31/10 | Un fichier journal texte, avec une case dans l'interface (au lancement suivant), à côté de l'exe ou à la racine de WRITE_DIR, le précédent gardé en .old.log ; et les noms de sorties que BFF connaît (`RawLamps` inchangé) | ✅ `LOG_FILE` ([System], coché par défaut) : `linuxloader.log` + `linuxloader.old.log`, case dans À propos ; `LampStart`, `LampView1`, `LampLeader`, `LampDriverL`, `LampDriverR` pour OutRun 2 ; essayé sur Hummer (write-dir, à côté de l'exe, désactivé) ; lampes nommées non essayées (pas d'OutRun 2 ici) |
| 159 | 31/10 | (second retour du testeur d'OutRun 2, version 20261030) OUTPUT TEST → `lampN`, lampe arrière, où est le journal, ressort « progressif » selon le type de borne | ⚠️ lampes : notre table était juste (Start lamp0, View lamp4, pilote G lamp2, pilote D lamp5) ; ses lumières sont branchées autrement dans son outil de sorties ; noms G et D ajoutés ; lampe arrière sur aucune sortie JVS (question posée) ; pas de fichier journal (console seulement) ; ressort présent en DX/SDX, absent en standard : le jeu |
| 158 | 31/10 | Commit et push de la demande 157 ; ce qui reste à faire en link | ✅ commité et poussé sur `dev/ffbedition` ; reste : essais de DHR et MT3 / 3DX+ sur les bornes, Nirin, Initial D 4 Japan, Hummer, Race TV et Initial D 4 / 5 Export à refaire sur les bornes |
| 157 | 31/10 | Le link de Dead Heat Riders et de Maximum Tune 3 / 3DX+ | 🔄 reliés ici à deux copies ; corrections : adresse dans le réseau du PC et pairs traduits (DHR), `ifconfig.txt` au bon endroit, pipes dans `select`, `errno` gardé après `accept` (MT3) ; build `…-linktest4-…` pour Image borne ; commité et poussé à la demande 158 ; sur les bornes : DHR et MT3 reliés, DHR seul sans interférence, 3DX+ pas relié (les deux se disent ID:1) (voir journal) |
| 156 | 31/10 | Commit, push, une release, Image borne pour la déployer | ✅ rien à commiter (`e34fe0f` déjà poussé) ; `releases/linuxloader-v3.0.14-ffbedition-20261031-4-njz3-win32.zip` (MinGW : la -3 plus le filtre 155) ; Image borne prévenue pour le déploiement (voir journal) |
| 155 | 31/10 | Comme windowsloader : avec un dossier d'écriture refusé, des copies temporaires pour les seuls fichiers essentiels, filtre sur les noms (demande relayée par windowsloader) | ✅ `[Paths] TEMP_WRITES` + `writeDirTempWrites` des modules + l'EEPROM et la SRAM du loader ; tout le reste refusé et journalisé (300 chemins) ; neuf jeux essayés dossier refusé : tous démarrent (voir journal) |
| 154 | 31/10 | R-Tuned en link sur les bornes : cab1 ne prend ni pièce ni Start (essais d'Image borne) ; commit, push, release, déploiement par Image borne | ✅ pas le jeu ni le link : depuis 10:17, le loader de racecab1 n'ouvre plus vJoy (un autre programme le tient, à vérifier sur place) ; l'échec d'ouverture d'une manette est maintenant journalisé (`ae1dd5a`) ; `releases/linuxloader-v3.0.14-ffbedition-20261031-3-njz3-win32.zip` ; Image borne prévenue pour le déploiement (voir journal) |
| 153 | 31/10 | Pousser, faire une release, prévenir Image borne | ✅ `b4ae013` poussé ; `releases/linuxloader-v3.0.14-ffbedition-20261031-2-njz3-win32.zip` (MinGW : link 151, dossier d'écriture 152) ; Image borne prévenue (voir journal) |
| 152 | 31/10 | Dossier d'écriture inutilisable : règle du propriétaire commune aux émulateurs (relayée par la session Flycast) ; commit de la 151 d'abord | ✅ `4a20866` (151) commité ; sonde au démarrage, rien écrit dans les dossiers modèles ni gardé, lectures aux endroits habituels, notification de 20 s traduite ; OutRun 2 essayé avec un dossier interdit en écriture, impossible à créer, et normal (voir journal) |
| 151 | 31/10 | Le link pour tous les jeux Lindbergh (avec le Server Box), aussi en local (plusieurs copies sur un PC), et les jeux pas encore marqués link (Namco, Gaelco) ; essais sur les bornes par Image borne | 🔄 link sur un PC (`LOCAL_LINK_ADDRESS`) : OutRun 2, Hummer, Race TV, Initial D 5, R-Tuned et Dead Heat reliés ici ; R-Tuned réparé (SRAM, `bind`) ; moteur Dead Heat : multicast sur la carte du réseau des bornes, `ifconfig.pl` de Maximum Tune 3 ; Gaelco (Ring Riders, Tuning Race, Tokyo Cop) reliés ici : SIGIO émulé, MII, `SOCK_PACKET` ; dossier d'écriture pour les images disque ; Nirin et Initial D 4 Japon (faux Server Box) pas encore ; builds de test `…-20261031-linktest-…` et `…-linktest2-…` pour Image borne ; rien de commité (voir journal) |
| 150 | 31/10 | Une release, prévenir Image borne | ✅ `releases/linuxloader-v3.0.14-ffbedition-20261031-njz3-win32.zip` (MinGW, `8f1a94c` : la -5 plus la correction de la demande 149) ; Image borne prévenue |
| 149 | 31/10 | Boost, GearUp et GearDown sans effet dans les jeux Namco et Gaelco (trouvé par Image borne) : corriger | ✅ `fixPlayerForAction` ne les envoie plus au joueur 2 pour les groupes Dead Heat et Gaelco ; essayé sur Nirin avec vJoy (voir journal) ; commité et poussé |
| 148 | 30/10 | Pull, une release, prévenir Image borne | ✅ pull jusqu'à `5237912` (la fusion 3.0.14 et la -4 de la session d'ORION) ; `releases/linuxloader-v3.0.14-ffbedition-20261030-5-njz3-win32.zip` (MinGW, même code que la -4) ; Image borne prévenue (voir journal) |
| 147 | 30/10 | Commit et push, une release, prévenir Image borne | ✅ rien à commiter (déjà poussé jusqu'à `e2aa045`) ; `dev/release/linuxloader-v3.0.14-ffbedition-20261030-4-njz3-win32-msvc.zip` (MSVC, la première en 3.0.14) ; Image borne prévenue (voir journal) |
| 146 | 30/10 | Pousser la fusion ; `DISPLAY_INDEX` et `SCALING_FILTER` dans Affichage | ✅ fusion poussée (`921bbe8..3c1cdb4`) ; Affichage : « Écran » (les écrans de SDL, nom et résolution, au prochain lancement) et « Agrandissement » (Lisse / Pixels nets, tout de suite), enregistrés avec les autres réglages ; essayé dans le lanceur (un seul écran ici : le choix d'un autre écran n'est pas essayé) |
| 145 | 30/10 | Pull et merge avec upstream | ✅ pull : rien de nouveau ; `lindbergh-loader/linuxloader` `87ffd44` (3.0.14 : passthrough JVS réécrit, `DISPLAY_INDEX`, `SCALING_FILTER`, rechargement de Rambo, shaders Intel/Mesa, NFS, touches du pavé numérique) fusionné dans `dev/ffbedition` (`23e0636`) ; 11 fichiers en conflit résolus ; compile en MSVC, Hummer démarre ; passthrough JVS non essayé (pas de paire COM ni de faux boîtier ce soir), MinGW non recompilé ; poussé (demande 146) |
| 144 | 30/10 | La molette de la souris pour faire défiler les fenêtres ImGui, par exemple les contrôles | ✅ déjà là, rien à changer : essayé avec de vrais crans de molette Windows dans le lanceur (onglet Contrôles) et en jeu (Hummer : onglet Contrôles, page « Lier » du clavier) ; en attente de savoir où elle ne défile pas chez le propriétaire |
| 143 | 30/10 | (retour d'un testeur d'OutRun 2, transmis par le propriétaire) Pédales et chocs bons, mais volant mou (aucun rappel) ; lampes : l'OUTPUT TEST du menu de test donne la lampe « View 3 » pour Driver lamp L et celle de Start pour Driver lamp R ; « Sauter les contrôles » coupe le retour de force et remet à zéro les réglages du menu de test | 🔄 « Sauter les contrôles » ignoré avec la carte servo émulée (voir journal) ; rappel et lampes : en attente du journal FFB du testeur et de la correspondance de son OUTPUT TEST |
| 142 | 30/10 | Une release, prévenir Image borne pour qu'elle mette à jour les bornes | ✅ `emulateurs/releases/linuxloader-v3.0.13-ffbedition-20261030-2-njz3-win32.zip` (deuxième du jour), depuis `8292427` ; Image borne prévenue (voir journal) |
| 141 | 30/10 | Dans le `linuxloader.ini`, un commentaire et la valeur par défaut de chaque réglage, ajoutés automatiquement, seulement quand le fichier n'existe pas | ✅ chaque `CLE = valeur` du fichier neuf est précédée de « # Default: valeur » (la valeur du fichier neuf, « (empty) » si vide), produite par le générateur ; les 8 réglages groupés ont leur propre commentaire ; « Sauvegarder » et les cases qui écrivent tout de suite partent du fichier commenté quand il n'existe pas ; les fichiers existants ne sont pas touchés ; corrigé au passage : sans aucun `linuxloader.ini` sous Windows, le nom du fichier lu était fait d'octets au hasard, et la fenêtre de réglages écrivait un fichier à ce nom dans le dossier du jeu ; MSVC, OutRun 2 en mode agent (voir journal) |
| 140 | 30/10 | (relayée par la session « Windows loader Berstett ») Numéroter les boutons de joystick à partir de 1 dans la page Contrôles, comme Windows et vJoy, avec le même réglage que windowsloader | ⚠️ `[Input] BUTTONS_FROM_ONE = true` par défaut (`false` : les numéros de SDL), `--set` compris ; seul l'affichage change (« Bouton %d » reçoit le numéro + 1), `controls.ini`, la capture et la lecture gardent `JOY0_BUTTON_0` ; case sous les périphériques, écrite tout de suite dans le fichier de réglages lu ; MSVC compile, fichier par défaut vérifié, page pas vue à l'écran (voir journal) |
| 139 | 30/10 | Relire le fichier de suivi, puis corriger les états périmés | ✅ demandes 37, 74, 78, 82 et 95 mises à jour d'après les demandes qui les ont finies ; ordre et numéros manquants du tableau laissés tels quels |
| 138 | 30/10 | Relire le fichier de suivi, puis le mettre à jour | ✅ demandes 133 à 136 marquées commitées et poussées, release du 30/10 ajoutée (137) |
| 137 | 30/10 | Release avec les demandes 133 à 136, prévenir Image borne (non notée sur le moment) | ✅ `emulateurs/releases/linuxloader-v3.0.13-ffbedition-20261030-njz3-win32.zip`, depuis `43ea464` ; Image borne prévenue (voir journal) |
| 136 | 29/10 | Au lancement d'un jeu, que sa fenêtre ait le focus pour recevoir le clavier, en particulier Échap pour quitter | ⚠️ la fenêtre du jeu prend le premier plan pendant la seconde qui suit son affichage (attachée à l'entrée de la fenêtre au premier plan, comme le picker), et le picker et le superviseur lui en donnent le droit (`AllowSetForegroundWindow`) ; lancé comme par un frontend, le jeu a le premier plan ; le cas d'un premier plan verrouillé (touche récente dans le frontend) reste à voir sur la borne (voir journal) |
| 135 | 29/10 | (relayée par la session « Windowsloader sur Orion ») Une case pour activer ou couper OUTPUTS_NETWORK à chaud dans « Sorties et réseau », comme windowsloader | ✅ en jeu, « Envoyer les sorties réseau (OUTPUTS_NETWORK) » démarre ou arrête le serveur aussitôt (cochée : l'état réel), écrit le choix tout de suite dans le fichier de réglages lu et dit où ; états sous la case (actif avec ses clients, port pris, erreur, coupé) ; valeurs gardées serveur coupé ; `menu outputs on|off` en mode agent ; 14 vérifications sur Hummer (voir journal) |
| 134 | 29/10 | (relayée par la session « Windowsloader sur Orion ») En bas de la page Contrôles, « Ce que reçoit le jeu » : les entrées du jeu lancé et leur valeur en direct | ⚠️ section après « Périphériques », en jeu seulement : une ligne par entrée que lit le jeu (sa table JVS), interrupteur « appuyé » ou « - », voie analogique en barre avec sa valeur (0 au maximum de la carte), monnayeur en nombre de pièces ; MSVC compile, pas vue à l'écran (voir journal) |
| 133 | 29/10 | (relayée par les sessions « Refactor BFF (Orion) » et « Windowsloader sur Orion ») Boutons « Ajouter » et « Défaut » sur chaque ligne de la page de liaison des contrôles, comme windowsloader | ⚠️ « Ajouter » : l'entrée capturée rejoint celles du périphérique (grisé quand il n'en a pas) ; « Défaut » : ses entrées d'un `controls.ini` neuf, celles des autres gardées (grisé quand ce sont déjà elles, infobulle « Par défaut : … ») ; MSVC compile, pas vu à l'écran (voir journal) |
| 132 | 28/10 | (signalé par la session windowsloader, confirmé par l'utilisateur sur la borne) Nirin : en course les murs sont parfois transparents | ⏸️ en pause (demande de l'utilisateur) : reproduit ici (RTX 3050) et sur les captures de Racecab1, des polygones de route et de mur noirs, quelques images par tour ; cause non trouvée (une dizaine de pistes écartées, test de champ compris) ; gardé : gluProject/gluUnProject réels (c'étaient des bouchons), variables de shader initialisées à zéro, GL_CLAMP en GL_CLAMP_TO_EDGE, affinité des threads réelle et héritée ; MinGW et MSVC (voir journal) |
| 131 | 28/10 | Support multilingue et traduction de toute l'interface en anglais ; puis gérer les langues par des fichiers .po | ✅ l'interface était déjà en anglais (texte source) avec le français en table ; la table devient `lang/fr.po` (266 textes, gettext), modèle `lang/linuxloader.pot`, `scripts/i18n/update-translations.sh` (xgettext + msgmerge) ; la liste Langue montre Automatique, English et chaque `.po` trouvé ; `lang/` copié à côté de l'exe par CMake et mis dans la release ; MinGW et MSVC, sélecteur vu en auto (français), `en` et une langue de test (voir journal) |
| 130 | 28/10 | Dans la liste des jeux, une colonne pour le link et/ou le FFB ; l'indiquer aussi dans le sélecteur | ✅ `--list-games` : colonnes FFB et LINK (`ffb`, `link` en CSV) ; sélecteur et onglet Options du jeu : « Retour de force » et « Link entre bornes » ; MinGW et MSVC, sélecteur vu à l'écran (voir journal) |
| 129 | 28/10 | Commit et push, une release, prévenir Image borne | ✅ poussé jusqu'à `e961a3e` ; `emulateurs/releases/linuxloader-v3.0.13-ffbedition-20261028-njz3-win32.zip` (première en 3.0.13) ; Image borne prévenue (voir journal) |
| 128 | 28/10 | Une option en ligne de commande qui liste les jeux supportés : nom, nom court (nom de rom), version, exécutable attendu, CRC32 de l'exécutable (le CRC32 seulement indicatif, un autre exécutable n'est pas refusé) | ✅ `--list-games` (tableau) et `--list-games csv` ; les 91 jeux de `gameData.c` ; CRC32 du fichier entier de l'exécutable propre, quand il est connu ; MinGW et MSVC (voir journal) |
| 127 | 28/10 | (relayée par la session « Image borne ») Amorcer le dossier d'écriture d'un jeu depuis un dossier de modèles, pas seulement depuis le dossier du jeu : les NVRAM d'une cabine link (LINK ID, siège) ne peuvent pas vivre dans le dossier du jeu, commun au solo et au link | ✅ `--seed-dir PATH` ou `[Paths] SEED_DIR` (relatif au dossier du chargeur, ou chemin complet), avec un dossier d'écriture seulement : au lancement du jeu, `<seed>\<jeu>` est recopié dans `WRITE_DIR\<jeu>`, sans jamais remplacer un fichier déjà là, une ligne de journal par fichier ; sans l'option rien ne change ; MinGW et MSVC, OutRun 2 ; branche `dev/seed-dir`, non poussée (voir journal) |
| 126 | 28/10 | Merge avec upstream | ✅ `lindbergh-loader/linuxloader` `4ffa095` (3.0.13 : VF5, alignement de pile, GSEvo, pbuffers en FBO, libsegaapi complète, shaders Race TV et Initial D) fusionné dans `dev/ffbedition` (`0b3f5a9`) ; 15 fichiers en conflit résolus ; plantage d'OutRun au départ de la course causé par un correctif d'upstream sur les ELF déjà patchés, corrigé ; MinGW et MSVC, OutRun jusqu'en course ; non poussé (voir journal) |
| 125 | 28/10 | Commit, push, une release, prévenir Image borne | ✅ rien de plus à commiter, déjà poussé jusqu'à `8752305` ; `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261028-njz3-win32.zip` ; Image borne prévenue (voir journal) |
| 124 | 27/10 | D'autres utilisateurs disent que les pédales ne marchent pas : vérifier les axes analogiques dans le menu de test | ✅ le jeu lit bien ses axes (OutRun, INPUT TEST : `00H` à `FFH`, `7FH` à mi-course, volant `00H`/`7FH`/`FFH`) ; par vJoy et `controls.ini`, une pédale qui repose en haut de son axe donne `FFH` au repos, au milieu `7FH`, et sans `controls.ini` l'accélérateur attend l'axe 5 (absent sur vJoy et bien des volants) ; la capture de Tab > Contrôles n'ajoutait jamais `_INVERTED` ni `_SIDE`. Corrigé : la capture prend le mode d'après la position de repos, les barres montrent la pédale telle qu'elle est lue, les liaisons par défaut suivent le BFF (accélérateur Y−, frein Z−) ; vérifié avec vJoy dans INPUT TEST, MinGW (voir journal) |
| 123 | 27/10 | Copier OutRun 2 et essayer en jeu les nouvelles réponses de la servoboard | ✅ démarrage (« Initializing the drive board », pas de faute), démo, course atteinte, DRIVE BOARD TEST MENU (il attend les 4 s de la recherche d'index par `FD`, comme sur la borne) ; mode agent caché, MinGW (voir journal) |
| 122 | 27/10 | Initial D 5 : essayer son test du retour de force (menu de test) | ✅ passe tel quel : « CHECKING.... » environ 21 s, puis le menu ; CENTER, RIGHT et LEFT envoient leurs couples, sens justes ; MinGW et MSVC, mode agent caché ; aucune réponse de la carte n'est attendue, rien à brancher ; Initial D 4 pas essayé (voir journal) |
| 121 | 27/10 | (signalée par la session « Driveboard émulation et force feedback ») La servoboard Sega émulée répond toujours un octet, la vraie quatre après `FA 00 10` ; relire DRIVEBOARD.md (exact, vérifié sur le matériel) et comparer avec l'émulation | ✅ réponses de `driveBoard.c` refaites d'après DRIVEBOARD.md : modes de réponse `FA 00 10`, `14`, `1F`, file de réponses, recherche d'index de 4,05 s, `tcflush` ; rejouées contre les relevés d'une vraie borne, identiques à la limite de la recherche près ; MinGW et MSVC ; Initial D 4 et 5 ne passent pas par là (demande 122) ; jeux de `driveBoard.c` pas relancés, aucune copie locale (voir journal) |
| 120 | 27/10 | Commit et push, puis une release | ✅ poussé jusqu'à `2aab762` ; `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261027-njz3-win32.zip` (voir journal) |
| 119 | 27/10 | (relayée par la session « Driveboard émulation et force feedback ») Choisir le périphérique de retour de force dans Tab > Contrôles > Retour de force : « Automatique » ou un périphérique branché, par son nom ; lui seul reçoit les effets, où que soit lu le volant ; changement en direct ; `[ForceFeedback] FFB_DEVICE`, réglable par `--set` | ✅ `FFB_DEVICE = AUTO` ou le nom SDL du périphérique (nom produit DirectInput sous Windows), comparé sans la casse ni les espaces autour ; Automatique tant qu'il est absent, repris dès qu'il est branché (règle du propriétaire pour tous les émulateurs) ; liste dans Contrôles, changement en direct ; essayé sur vJoy (voir journal) |
| 118 | 26/10 | Nommer les lampes connues dans la liste des sorties, documenter les modes `_POSITIVE_SIDE` / `_NEGATIVE_SIDE` (retour d'un utilisateur d'OutRun 2 : pédales actives au repos, pas de retour de force, lampe Start) | ✅ lampes d'OutRun 2 nommées, guide des contrôles complété ; réponse rédigée pour l'utilisateur (voir journal) |
| 117 | 26/10 | Commencer le link à deux bornes demandé par Image borne : OutRun 2, Hummer, Sega Race TV, Initial D 4 et 5 | ✅ côté loader : sockets non bloquantes par `fcntl`, pas d'erreur `WSAECONNRESET` en UDP, eth0 sur l'adresse de la borne ; réglages par borne transmis à Image borne ; essai à deux bornes à faire par Image borne ; Initial D 4 japonais pas pris en charge (voir journal) |
| 116 | 26/10 | Demander aux sessions sm2-emu, Flycast et Supermodel d'afficher aussi les noms des variables à côté de l'option des sorties réseau, dans le même style, selon le jeu en cours | ✅ consigne envoyée aux trois sessions avec la capture et le code de référence (`drawOutputsList`) |
| 115 | 26/10 | Afficher dans « Sorties et réseau » la liste, avec défilement, des variables que le jeu courant peut émettre et leur type | ✅ tableau Nom / Type / Signification / Valeur sous les ports, en jeu (voir journal) |
| 114 | 26/10 | Ajouter les lampes manquantes : cartes Namco et Gaelco, écritures JVS bit par bit | ✅ les lampes de la carte Kickback des cinq jeux Namco qui en ont une, les sorties et les ports de bits Gaelco, `CMD_WRITE_GPO_BIT` (voir journal) |
| 113 | 26/10 | Quelles sorties lampes sont disponibles pour chaque jeu (port 8000) ? | ✅ réponse : lampes JVS pour les sept jeux Lindbergh, rien pour les Namco et Gaelco, `RawDrive` partout ; trois trous relevés, comblés par la demande 114 |
| 112 | 25/10 | Commit et push, release, prévenir Image borne pour mettre à jour les deux bornes | ✅ rien à commiter (poussé jusqu'à `e67aa54`) ; `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-4-njz3-win32.zip`, la première faite par `release.py` ; Image borne prévenue (voir journal) |
| 111 | 25/10 | L'avertissement quand la copie des réglages dans le dossier d'écriture est plus ancienne | ✅ une ligne WARN au démarrage par fichier, `linuxloader.ini` et `controls.ini` (voir journal) |
| 110 | 25/10 | Ajouter le suffixe des releases du jour (-2, -3…) | ✅ `RELEASE_SUFFIX` écrit dans `version.h` le temps du build de release, dans le titre et `--version` ; la procédure le calcule d'après les zips du jour (voir journal) |
| 109 | 25/10 | Ajouter le journal de diagnostic des axes et des lectures Gaelco, faire une release, prévenir Image borne | ✅ `a121e39` ; `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-3-njz3-win32.zip` ; Image borne prévenue avec la marche à suivre (voir journal) |
| 108 | 25/10 | Commit et push, release, prévenir Image borne pour mettre à jour les deux bornes | ✅ poussé jusqu'à `af2871e` ; `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-2-njz3-win32.zip` ; Image borne prévenue (voir journal) |
| 107 | 25/10 | Dans le titre de la fenêtre de l'émulateur, pour cette branche : la version du build comme le package, et « FFB Edition » | ✅ « Tokyo Cop [tokyocop] - linuxloader-v2.0.0-ffbedition-20261025-njz3 FFB Edition - FPS: 57.34 » (`buildEdition`, `config.c`) ; une release y montre 3.0.12, comme son zip ; le sélecteur aussi (voir journal) |
| 106 | 25/10 | Quand la fenêtre de jeu est trop petite pour ouvrir les paramètres, diminuer la taille de la fenêtre de paramètres et mettre des barres de défilement | ✅ fenêtre de paramètres bornée à celle du jeu et ramenée dedans, onglets défilant dans les deux sens, échelle jusqu'à 80 % de la police ; vu dans le sélecteur à 640×480 et 480×360 (voir journal) |
| 105 | 25/10 | Corriger la recherche de la carte d'Initial D avec le dossier d'écriture, nouvelle release, prévenir Image borne | ✅ `idCardFileExists` passe par `writeDirForRead` ; `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-njz3-win32.zip` (commit `510f4d3`) ; pas essayé ici sur Initial D 4 (disque sous les 30 Go convenus), essai demandé à Image borne sur la borne (voir journal) |
| 104 | 24/10 | Corriger les bugs, faire une nouvelle release pour Image borne | ✅ trois correctifs (dlopen d'un nom nu, racine de l'image Linux, adresse de SEGA Race TV), chacun reproduit avec la release -4 puis corrigé, MinGW et MSVC ; `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-5-njz3-win32.zip` (commit `1c0adde`) ; Image borne prévenue (voir journal) |
| 103 | 24/10 | Diagnostiquer avec Image borne les jeux qui ne marchent pas ou n'ont pas de retour de force sur la borne | ✅ ses journaux `LL_LOG=info` : WMMT3 et 3DX+, Gaelco Championship Tuning Race, Ring Riders et Tokyo Cop échouent seulement avec le dossier d'écriture ; SEGA Race TV meurt à cause de `SRTV_IPADDRESS = 192.168.1.2` du fichier par défaut ; retour de force : câblage bon (joystick 0 = vJoy, mode volant), mesures à zéro sans doute hors course, à refaire avec l'enregistreur `vjoy_driver.py` (voir journal) |
| 102 | 24/10 | Faire la release et prévenir Image borne | ✅ `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-4-njz3-win32.zip` (commit `5b2f467`) ; Image borne prévenue (voir journal) |
| 101 | 24/10 | Corriger le point A de la campagne d'Image borne (SetErrorMode, pas de LoadLibrary sur un fichier ELF) et ajouter la phrase sur le dossier d'écriture dans les fichiers par défaut | ✅ plus de boîte système Windows (le processus et ceux qu'il lance) ; une bibliothèque Linux au nom en `.dll` va directement au chargeur ELF ; les `linuxloader.ini` et `controls.ini` neufs disent que, avec un dossier d'écriture, ce sont les copies de ce dossier qui sont lues (voir journal) |
| 100 | 24/10 | Faire le ménage ; demander à Image borne de retirer les fichiers FFB Plugin des jeux que linuxloader prend entièrement en charge | ✅ copies locales à la Corbeille ; demande transmise ; le propriétaire a dit oui à Image borne, qui a déplacé les fichiers des seize jeux sur les deux bornes (189 éléments sur racecab1, 180 sur racecab2) dans des dossiers `_teknoparrot_off`, avec un manifeste pour tout remettre (`C:\Racecab\Utils\ffbplugin_off.ps1 -Remettre`) |
| 99 | 24/10 | (relayée par Image borne) Axes de vJoy lus en tout-ou-rien sur la borne ; convention du propriétaire : volant sur X, accélérateur sur Y-, frein sur Z- | ✅ deux corrections : quatre liaisons par entrée au lieu de deux, et le mode pédale `_POSITIVE_SIDE` / `_NEGATIVE_SIDE` (repos au centre de l'axe) ; mesuré par vJoy (voir journal) ; nouvelle release |
| 98 | 24/10 | Le processus lancé attend la vraie fin après Test (AttractPlus attend avec `start /WAIT`) ; le menu passe de F10 à Tab, avec un réglage pour le couper ; puis une nouvelle release | ✅ le processus lancé devient un superviseur qui lance le jeu, le menu de test et le jeu à nouveau, chacun dans son processus ; Tab au lieu de F10 (jeu et sélecteur), `[Launcher] SETTINGS_MENU = false` le coupe ; essayé sur OutRun en fenêtre visible (voir journal) |
| 97 | 24/10 | (relayée par Image borne) Build de release pour les bornes | ✅ `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-njz3-win32.zip` (commit `c55db17`) ; changements et comportements à surveiller envoyés à Image borne (voir journal) |
| 96 | 24/10 | Trouver pourquoi Maximum Tune 3 et 3DX+ ne marchent pas en MSVC | ✅ deux causes, corrigées : le mode `rt` d'`fopen` devenait `rtb`, refusé par la bibliothèque C de MSVC (table des cinématiques jamais lue, cinématique de 0 image, caméra nulle) ; et un rival sans personnage recevait un point de départ fait de locales non initialisées. Les deux jeux se jouent en MSVC (voir journal) |
| 95 | 23/10 | Commit ? « Attends d'avoir fait tous les jeux » | ✅ les manques de chaque jeu repris : cartes de Maximum Tune 3DX+ et son jeu sans lecteur ✅, Initial D 5 ✅ (FFB, menu de test, HUD, vJoy), Dead Heat ✅ (course MinGW et MSVC, menu de test, vJoy) ; courses de Maximum Tune 3 et 3DX+ en MSVC corrigées ensuite (demande 96) ; commité depuis |
| 86 | 23/10 | Modes d'affichage « plein écran fenêtré / borderless » et « borderless stretch » | ✅ `DISPLAY_MODE = BORDERLESS` et `BORDERLESS_STRETCH` (noms convenus avec windowsloader et la session Supermodel) ; `FULLSCREEN` devient un vrai plein écran à la résolution du jeu ; vérifié sur OutRun en fenêtre visible |
| 85 | 23/10 | OutRun 2 SP SDX : cabine deluxe, sans doute une carte qui fait bouger la cabine en plus de celle du volant | ✅ carte de mouvement sur le second port série (`/dev/ttyS1`, `EMULATE_MOTIONBOARD`) : dans la description du jeu et dans « Cartes » (`SERIAL_2_PATH`) ; le port s'ouvre sur COM10 (115200 bauds), rien n'y passe pendant l'attract |
| 84 | 23/10 | Dans la description des jeux, la carte d'E/S des contrôles et la carte moteur | ✅ dans le sélecteur et en tête de « Options du jeu » : « Controls on JVS board, Sega 837-14572, JVS 3.0 », « Motor board: Sega-like servoboard », carte de mouvement, Namco N2 et Kickback, carte d'interface Gaelco (libellés de windowsloader, traduits) |
| 83 | 23/10 | Passthrough série des cartes moteur et du JVS dans « Options du jeu », avec le choix d'un port COM ; essais sur COM10 et COM11 (paire virtuelle, partagée avec windowsloader) | ✅ partie « Cartes » (Émulée / Vraie carte sur COMn) ; ports COM sous Windows ; JVS direct porté sous Windows ; OutRun SDX : carte moteur et JVS par COM10, faux boîtier sur COM11 (pièces vues dans le jeu) |
| 82 | 23/10 | Commit et push, puis poursuivre par les jeux | ✅ `9858fbd`, `588769e` poussés ; lecteur-imprimante de cartes de Maximum Tune 3 émulé : carte neuve donnée, écrite, imprimée, enregistrée, relue à la partie suivante (journal) ; fin de course, vJoy et 3DX+ faits à la demande 88 |
| 81 | 23/10 | Page de réglages du jeu en cours dans F10, remplie selon le jeu lancé (lecteur de cartes de MT3, mode Pro de Battle Gear 4 côté windowsloader…) | ✅ onglet « Options du jeu », section `[Game.<nom court>]`, même disposition que windowsloader (convenue avec lui) ; options de MT3 et des jeux Lindbergh ; vérifié sur MT3, MinGW et MSVC |
| 80 | 23/10 | Mettre à jour l'état des jeux dans `gameData.c` | ✅ Dead Heat Riders et Nirin en `WORKING` (« Working » dans le sélecteur) ; Maximum Tune 3 reste `NOT_WORKING` |

## État des jeux (build MSVC, GPU Intel, vJoy)

| Jeu | Démarrage | Partie | Retour de force | Remarques |
|:--|:--|:--|:--|:--|
| OutRun 2 SP SDX | ✅ | ✅ | ✅ RS422 | ressort 8B, amortisseur 86, bosses FB ; couple 84 au centrage seulement |
| Hummer Extreme | ✅ | ✅ | ✅ RS422 | amortisseur 86, vibrations 85 (jusqu'à 50 Hz) |
| Sega Race TV | ✅ | ✅ partie complète | ✅ RS422 | couple 84 jusqu'à ±26 % en course, coupé en attract (80 00 00) |
| Dead Heat | ✅ | ✅ course complète | ✅ carte Kickback → trames servo | son non écouté |

Nouveaux jeux (build MinGW, mode agent, GPU NVIDIA, au 22/10 ; détail dans `BILAN.md`) :

| Jeu | Où il en est | Blocage suivant |
|:--|:--|:--|
| Initial D 4 Export FR | ✅ partie, FFB, menu de service, vJoy | `id4.elf originallllll` (ELF traduit) non essayé |
| Maximum Heat 3D | ✅ partie, FFB, menu de test, vJoy | caméra coupée (pas de `/dev/video0`) |
| Dead Heat Riders | ✅ course, nitro, FFB (carte Kickback), menu de test et test des commandes, vJoy | démarrage d'environ 70 s (contrôle du réseau, caméra absente) |
| Nirin | ✅ course (MinGW et MSVC), menu de test, test des commandes, vJoy | pas de moteur de guidon ; son non écouté |
| Wangan Midnight Maximum Tune 3 | ✅ course (MinGW et MSVC), FFB (carte Kickback), menu de test, SWITCH TEST, son (capture WAV), cartes, vJoy | son non écouté |
| Ring Riders | ✅ course, FFB, menu TEST (GPU NVIDIA) | son émulé ; joué par vJoy |
| Tokyo Cop | ✅ poursuite, FFB, menu de test | son émulé ; joué par vJoy |
| Gaelco Championship Tuning Race | ✅ course, boîte manuelle, FFB, menu Test | son émulé ; joué par vJoy |

## Journal de développement

### Race TV et Cruis'n Blast sur Intel (demande 237)
- **Race TV, décor blanc** : le shader de sommets fait `min( 8, 3 + 3 + 0 )` avec des entiers, qui n'existe qu'à partir de GLSL
  1.30. Un compilateur strict le refuse (193 shaders sur 295 sur la NVIDIA d'ici, forcée sur le chemin Intel : même image
  blanche que la capture de Racecab2) ; l'Intel récent l'accepte. Le HD 4600 le refuse donc sans doute, son journal n'a
  pas été lu. La somme vaut 6 : borne retirée (`srtvVsMesa`).
- **Race TV, route et voitures encore blanches sur le HD 4600 avec la -18** (demande 240) : `glslangValidator` refuse 163 shaders de
  sommets sur les 392 relevés : du code commenté dont les lignes finissent par `\`, sans valeur en GLSL 1.20 même dans un
  commentaire. Sans les commentaires, il n'en refuse plus aucun (restent 30 shaders de fragments, pour `sampler2DRect` et
  l'absence de `#version`, sans rapport). `blankGlslComments` les retire hors NVIDIA. `logRefused` écrit désormais les
  raisons du pilote (« GLSL: shader … refused »).
- Essai de la -18 sur Racecab2 (HD 4600, solo, par Image borne) : Cruis'n Blast 30 à 40 i/s en course, Tuning Race 60,
  Ring Riders 48 à 57, Tokyo Cop 57, images bonnes ; Nirin 60 à l'accueil, course pas atteinte.
- **Race TV, décor noir** (Intel UHD d'ici, caché par le premier défaut sur la borne) : les programmes vp40 de cgc lisent
  `vertex.attrib[2]`, `[3]`, `[8]`..., le jeu donne normale, couleur et textures par les fonctions classiques. NVIDIA confond
  les deux, Intel non. `nvProgramToArb` écrit maintenant `vertex.normal`, `vertex.color`, `vertex.texcoord[n]`.
- **Cruis'n Blast, « An uncaught lockup has occured »** : `pmuser/gamelog.txt` donne `LOCKUP: 1169`, le même ici et sur
  Racecab2 : `imgLoad` (`0x0833b1a0`) essaie chaque texture en `GL_PROXY_TEXTURE_2D` et s'arrête si la taille revient à 0. Ses
  textures grises (textes, carrosseries) sont en LATC, absent des pilotes Intel : envoyées en RGTC (mêmes blocs), canaux
  remis en ordre par `GL_TEXTURE_SWIZZLE` (`latcFormat`). Rien ne change quand le pilote a LATC (NVIDIA).
- Race TV avec `WIDTH = 1920` et `HEIGHT = 1080` fixés : course décalée et coupée, jusqu'à la -18 comprise, sur NVIDIA aussi.
  Corrigé (demande 239). Le jeu recopie 640x480 depuis l'origine de l'écran ; `bridgeglCopyTexSubImage2D` prend à la place
  la zone agrandie, mais seulement si le tampon lu était la fenêtre (0). Quand l'image demandée dépasse la fenêtre, ou en
  agent caché, le jeu dessine dans `fboId` : `blitRedirectFramebuffer(0)` maintenant. 1920x1080 dans une fenêtre aussi
  grande, ou sur un écran plus grand, était déjà bon ; 3840x2160 sur l'écran d'ici ne l'était pas.
- Même demande : en 854x480 (une seule des deux dimensions différente de 640x480), le viewport n'était pas agrandi.

### Luminosité de Cruis'n Blast selon la carte (demande 235)
- `RenderInit` (`0x0831b9d0`) active `GL_FRAMEBUFFER_SRGB` sans condition, les textures étant en sRGB : tout compte sur la
  conversion à l'écriture dans la fenêtre. Le loader ne demande pas de fenêtre sRGB : c'est le pilote qui en donne une
  ou non. Sur la RTX 3050 d'ici (pilote 610.62), la fenêtre convertit, tout en se disant `GL_LINEAR` à
  `GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING`.
- Rendu hors écran (fenêtre plus petite que 1360x768, ou agent caché) : `fboId` est en `GL_RGBA8`, pas de conversion :
  image nettement plus sombre et contrastée. La même carte donne donc les deux images. Copies de l'image par le
  loader : moyennes égales avant et après, pas de seconde conversion ici.
- **Racecab1 (GTX 1050 Ti, 1920x1080, capture d'Image borne, -17) : convertie deux fois.** Gris du bouton PRESS START : 12
  sans conversion, 61 avec une, 138 sur la borne ; une seconde conversion de 61 donne 134. Les copies du loader
  (fenêtre vers `fboId`, puis `fboId` vers la fenêtre) se font avec `GL_FRAMEBUFFER_SRGB` actif : ce pilote y convertit
  encore, celui d'ici non. L'image trop claire vient donc sans doute du loader.
- Reproduit ici (RTX 3050) : `DISPLAY_MODE=BORDERLESS`, image agrandie de 1360x768 à 3072x1920 : gris 135 à 137. À taille
  égale (fenêtre, FULLSCREEN), 61 : ce pilote ne convertit que les copies qui changent la taille. C'est donc l'affichage
  plus que la carte qui fait la différence ; la GTX 1080 de l'utilisateur n'a pas été vue.
- Correction (demande 236, `blitStretching.c`) : `GL_FRAMEBUFFER_SRGB` coupé pendant les copies, rendu ensuite ; et pour ce
  jeu, `fboId` en `GL_SRGB8_ALPHA8` et toujours le rendu hors écran, quelle que soit la fenêtre. Gris 61 à 64 en fenêtre,
  agent caché et BORDERLESS ; menu Tab ouvert puis fermé : pas d'assombrissement.
- Vu en passant, pareil avant la correction : avec `ASPECT_RATIO=4:3_CROP` et `CROP_BARREL`, Cruis'n Blast sort tout blanc.
  Pas cherché ; la luminosité dans ce mode n'est donc pas vérifiée.
- Sur l'Intel UHD d'ici, Cruis'n Blast s'arrêtait seul au démarrage : corrigé à la demande 237.

### Effets NVIDIA des jeux Gaelco sur Intel et AMD (demande 234)
- Les trois jeux dessinent avec NV_register_combiners (1 et 2) ; Ring Riders et Tuning Race aussi avec NV_vertex_program
  (1.0 et 1.1, matrices suivies par `glTrackMatrixNV`). Sans eux : Tokyo Cop sans ses textures justes, Ring Riders
  blanc, Tuning Race noir. `elfLoader/nvEmulation.cpp` garde l'état de ces appels et, avant chaque dessin, lie le
  programme ARB de fragments (un par état des combiners) et de sommets (un par programme et matrices suivies).
- Tuning Race enregistre ces appels dans des listes d'affichage : gardés par liste, refaits à `glCallList`.
- Intel ne calcule pas les coordonnées générées (`glTexGen`, les reflets) sous un programme de fragments, ARB ou GLSL :
  elles restent à 0. Pour ces seuls dessins, la fonction fixe des sommets est refaite en programme ARB (éclairage,
  matière, reflets, matrices de texture).
- Requêtes d'occlusion NV : celles d'ARB à la place.
- Actif seulement pour les Gaelco, et si le pilote n'a pas les extensions ; `LL_NV_EMULATION=1` le force sur NVIDIA, pour
  comparer. Écart moyen par canal avec l'original, sur six images d'attract : 0,00 sur NVIDIA traduit, 0,06 à 0,61
  sur Intel (sur 255), MinGW et MSVC.
- Courses jouées en mode agent sur l'Intel : les trois, mêmes images que la NVIDIA, vitesses proches.
- La fonction `NvOptimusEnablement` reste : les portables à deux cartes gardent la NVIDIA.

### Défauts d'image sur une carte Intel (demande 233)
- **Forcer l'Intel sur un portable Optimus** : copier l'exe et mettre à 0 ses exports `NvOptimusEnablement` et
  `AmdPowerXpressRequestHighPerformance` ; le journal dit alors « GPU VENDOR: Intel ». Les mêmes défauts que Racecab2.
- **Nirin sombre** : les shaders du décor calculent `gl_Color * gl_FrontMaterial.ambient`, et le jeu laisse
  `GL_COLOR_MATERIAL` (AMBIENT_AND_DIFFUSE) actif avec un tableau de couleurs. NVIDIA garde la matière à la couleur
  d'avant le dessin (1,0), Intel lui donne celle des sommets, comptée alors deux fois. Image HDR moyenne en attract :
  0,30 sur NVIDIA, 0,14 sur Intel, 0,295 sur Intel avec `GL_COLOR_MATERIAL` coupé pendant le dessin. Ni le halo, ni
  l'écrêtage des couleurs (`glClampColorARB`) n'y sont pour rien.
- **Tokyo Cop** : `GL_NV_register_combiners` n'existe que chez NVIDIA ; le loader les ignore ailleurs (un
  avertissement au journal). La NVIDIA avec ses combiners coupés donne exactement l'image de l'Intel. Il faudrait les
  traduire en shader (aussi pour Ring Riders, blanc sur Intel, et Tuning Race).

### Écrans d'erreur de Nirin en solo et de Tokyo Cop (demande 229)
- **Nirin** : l'erreur ne vient pas de `-netuse` seul mais d'OPERATION TYPE MULTI (`IS_BATTLE = TRUE`). Avec SINGLE et
  `-netuse`, ni « Network Checking » ni erreur. Sans sauvegarde valide, le jeu prend `data/save/testmode/
  testmode_game.lua` (livré avec lui, en MULTI), pas `clTestModeManager::initialize` (qui sert au retour aux réglages
  d'usine du menu de test). `nirinSingleByDefault` (`linkSettings.c`) : sans `LINK_ID`, si ni `save0` ni `save1` n'ont de
  `testmode_game.lua` valide, les deux sont écrits en SINGLE ; `initialize` passe aussi à SINGLE (octet `0x083250CA`).
  Un réglage déjà sauvé n'est jamais changé : un dossier créé par une version d'avant garde MULTI (à passer en SINGLE au
  menu de test, ou fichier à effacer dans `save0` et `save1`).
- « BACKUP ERROR / SOME BACKUP DATA INITIALIZED » : seulement au premier lancement sans sauvegarde, parti au second.
- **Tokyo Cop** : `ProcesaPlataforma` (`0x080C0268`) attend que la plateforme atteigne sa place (état 4) et, après 1 800
  images, passe à l'erreur (état 8, `bloqueoPlataforma`). Le réglage MOTION SYSTEM du menu de test (`sw` + 0x24 =
  `0x87938a4`, `switch.bin` 0x34 : 0 ON, 1 OFF) la met à l'état 9, arrêtée sans message ; le saut qui le lit est annulé
  (`0x080C027E`) : toujours l'état 9. Les bits 4 à 7 de `RawLamps` (la plateforme) ne bougent donc plus.
- Vérifié : Nirin sans aucune sauvegarde (deux lancements), avec une sauvegarde illisible, avec `LINK_ID=1` (MULTI gardé),
  avec le modèle de link de la borne 1 (fichier inchangé) ; Tokyo Cop en attract et en poursuite, état 9 contre 8 avec la
  -16 ; `regress.py` (Race TV, Initial D 4 et 5, Dead Heat, Nirin, Cruis'n Blast) comme la -16. Tokyo Cop recopié de
  racecab1 dans `games/tokyocop` (149 Mo). Pas relancé : une bataille de Nirin à deux copies.

### Release 3.0.15 -13 du 25/11 (demande 217)
- `43c83c7` (LINK_ID et LINK_CABINETS) et `042b890` (NOTES 213 à 216) poussés. Depuis `042b890`, dans un worktree
  détaché : `version.h` à 3.0.15 avec `RELEASE_SUFFIX "-13"`, MinGW, 55 avertissements. Le scratchpad avait été
  vidé de ses anciens scripts : `pack_release.py` refait à l'identique.
- `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261125-13-njz3-win32.zip`, 18 604 589 octets, SHA-256 du zip
  `dd1efe1003a173801e07c2d4aaee6fcfbec9d5f84d2d2e5cefe8753abdd763f2`, de `linuxloader.exe`
  `6420e5d65235c2e6afbd8fa80da86f200a8c66bb8516cf58560798049a6b0088` ; mêmes 20 fichiers que la -12, seul l'exe
  change.
- Vérifié depuis le zip : `--version`, `--list-games` identique à la -12 ; à partir des modèles cab1, `LINK_ID=2`
  écrit exactement les fichiers cab2 (Race TV, Initial D 4 et 5, Dead Heat, Nirin), `LINK_ID=4 LINK_CABINETS=4`
  exactement ceux d'une quatrième borne (Dead Heat, Nirin) ; Cruis'n Blast et Race TV à 60 i/s. Pas essayé : un
  link entre PC, les bornes.
- La -12 des bornes ignore `--set Network.LINK_ID` et `LINK_CABINETS` sans erreur (vérifié : Race TV garde la
  CABINET ID de cab1) : avec elle, chaque borne doit garder ses propres réglages ; dit à Image borne.
- Question de njz3 : le nombre de bornes est nécessaire pour OutRun 2 (TOTAL MACHINE), Hummer, R-Tuned, Dead
  Heat et Max Heat 3D (TOTAL MACHINES, le même partout), Maximum Tune (TotalMachine), Cruis'n Blast (Network On) ;
  pas pour Race TV, Initial D, Nirin, Gaelco ni Dead Heat Riders (total fixé à 4). C'est le nombre de bornes
  lancées, jamais le maximum : OutRun 2 attend sans fin au-delà, R-Tuned sans doute aussi.
- Image borne prévenue (chemin, empreintes, précautions) ; pose décidée par le propriétaire.
- Retour d'Image borne (25/11, accord du propriétaire) : -13 posée sur les deux bornes, seulement `linuxloader.exe`,
  dans `Emulators\linuxloader` et `linuxloader LINK` (SHA-256 vérifié) ; la -12 sauvegardée dans
  `_sauvegardes\linuxloader-3.0.15-12-avant-13-20261125` (empreinte vérifiée). À sa prochaine pose : le nouveau
  lanceur de link (`LINK_ID`/`LINK_CABINETS` depuis `Utils\set_link.bat`) et `saves_link_cab3` à `cab8`, copies des
  modèles cab1, posées par Build-Config. Pas encore de départ en link : la ligne « Link: … written to … » sera
  cherchée au premier.

### Link à plus de deux bornes (demande 216)
- Demande d'Image borne pour le propriétaire (exemple : Daytona USA 3 à 8 bornes, côté windowsloader) : chaque jeu à
  link jusqu'à son maximum, les clés par borne, où vit l'ID et sa somme, ce qui casse un link plus petit ; réponses
  dans un fichier du dépôt. Recherche par trois sous-agents en lecture seule (Lindbergh ; Namco et Nirin ; Gaelco et
  Cruis'n Blast), à partir des exécutables et des modèles `saves_link_cab1`/`cab2` de `gameassets` ; leurs outils
  et exemples dans le scratchpad (`linkA`, `linkB`, `linkC`).
- Maximums : OutRun 2, Hummer, Race TV, R-Tuned, les Namco, Nirin, Tuning Race et Ring Riders 4 ; Initial D 4 et 5
  par paires de deux sièges ; Tokyo Cop 2 ; Cruis'n Blast 8. Rien dans le loader n'est limité à deux : la limite est
  dans `RunLinuxLoaderLinkGame.cmd` (`_link_cab1`/`2`, `IP_CAB3`/`4` sur .250/.251).
- `src/loader/hardware/lindbergh/linkSettings.c` (`linkSettingsApply`, appelé dans `init.c` avant l'EEPROM et les
  patches) : `[Network] LINK_ID` et `LINK_CABINETS` écrits dans les réglages du jeu, sommes refaites, seulement si
  ça change et si le fichier existe et se vérifie. Blocs SEGA (CRC-32 sans XOR final, chaque bloc deux fois) :
  OutRun 2, Hummer Extreme, Race TV, Initial D 4 Export Rev D, Initial D 5 Export 2.0, R-Tuned ; Namco
  `testmode_game_options.bin` (CRC-16/ARC, total gardé à 4 pour Dead Heat Riders), `testmode.lua` de Maximum Tune
  3 et 3DX+, `testmode_game.lua` de Nirin (CHECK_SUM et somme 16 bits) ; `switch.bin` de Tuning Race et Tokyo Cop
  (somme 32 bits) ; `machineID`/`networked` de Cruis'n Blast (SHA-1, trois copies). Fichier par défaut documenté.
- Vérifié ici (mode agent, modèle cab1 + `LINK_ID=2`) : Race TV, Initial D 4 et 5, Dead Heat, Maximum Heat 3D,
  Maximum Tune 3DX+ et Nirin écrivent exactement les fichiers cab2 ; avec `LINK_ID=4 LINK_CABINETS=4`, exactement
  les exemples cab4 des sous-agents ; Cruis'n Blast : machineID 2 dans les trois copies, SHA-1 juste. Links à
  plusieurs copies sur ce PC (sous-agents) : Dead Heat, Maximum Heat 3D, 3DX+ à 3, Nirin à 4, Cruis'n Blast à 3
  (course à 3 humains). Pas lancés ici : OutRun 2, Hummer, R-Tuned, Tuning Race, Tokyo Cop (dispositions vérifiées
  sur les modèles) ; rien essayé entre PC ni sur les bornes. MinGW et MSVC compilent.
- Pièges : OutRun 2 reste sur « CHECKING NETWORK NOW » si TOTAL dépasse les bornes lancées (lu, pas lancé), R-Tuned
  sans doute aussi ; adresses d'OutRun dans l'ordre des LINK ID ; un seul MAIN pour Race TV ; même total partout pour
  les Namco (attente de 60 s ou 300 s puis link de ceux présents) ; Dead Heat Riders à 3 copies au plus sur un PC.

### Release 3.0.15 -12 du 19/11 (demande 214)
- `dev/ffbedition` poussé (`55a8bdf..525da3c`). Depuis `525da3c`, dans un worktree détaché : `version.h` à 3.0.15
  avec `RELEASE_SUFFIX "-12"`, MinGW (Ninja, Release), 55 avertissements. Worktree retiré ensuite.
- `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261119-12-njz3-win32.zip`, 18 597 660 octets, SHA-256 du
  zip `36f12297ddaeb9a3f248af3d00431edd761b1942ef4f8a610a78a1a8eb021234`, de `linuxloader.exe`
  `c69ff3585211dd79e8405735a880d51b97b54ad8798309bf70421cc4c21a2037` ; mêmes 20 fichiers que la -11, seul
  `linuxloader.exe` change.
- Vérifié depuis le zip extrait : `--version` « linuxloader-v3.0.15-ffbedition-20261119-12-njz3 », `--list-games`
  identique à la -11 ; Cruis'n Blast fenêtre visible, vJoy en volant, sorties réseau lues par un client, course
  volant à fond, fenêtre fermée : « FFB: the effects stopped on vJoy Device », `84 01 00 05` puis « mame_stop » en
  dernier, code de sortie 0 ; Race TV à 60 i/s, aucune DLL en échec. Pas essayé : BackForceFeeder, un vrai
  volant, les bornes.
- Image borne prévenue pour déployer (demande de njz3) : chemin, empreintes, nouveautés, la -11 à sauvegarder ;
  essai proposé sur racecab1 : BFF lancé, Cruis'n Blast en course volant tourné, Échap, le volant relâché, et
  RawDrive 132 1 0 5 puis mame_stop au journal de BFF.
- Retour d'Image borne (19/11, accord de njz3) : -12 posée sur les deux bornes (SHA-256 du zip et de l'exe
  vérifiés, `--version` « linuxloader-v3.0.15-ffbedition-20261119-12-njz3 »), les 20 fichiers de la -11
  sauvegardés dans `_sauvegardes\linuxloader-3.0.15-11-avant-12-20261119` (empreintes vérifiées) ; ini,
  `controls.ini`, lanceurs et dossiers d'écriture inchangés. Pas d'essai sur borne : njz3 fait lui-même celui du
  volant avec BFF. BFF et AttractPlus fermés sur les deux bornes.

### Plantages chez un utilisateur : libgcc_s_dw2-1.dll (demande 212)
- Journal `emulateurs/support/zhomgmyf1/linuxloader.log` : -10 (`20261118-10`), The House of the Dead 4 Rev A,
  `linuxloader.exe` dans `E:\SEGA Lindbergh\hotd4a\elf\` avec son `ll-deps`, vJoy en manette 0, NVIDIA.
  `ll-deps\libgcc_s_dw2-1.dll` ne se charge pas (« Failed to load DLL from path », puis « [EH] WARNING:
  libgcc_s_dw2-1.dll not found ») : les `_Unwind_*` restent introuvables, une exception C++ du jeu l'arrêterait.
  Le jeu finit 48 s plus tard en chargeant le niveau 1, « exit code 0 », sans « Unresolved symbol called » : pas
  une exception ni un plantage Windows (qui aurait un code 0xC...), mais une fin propre (Échap, fenêtre fermée,
  ExitGame, `kill` du jeu sur lui-même : rien de cela n'est au journal au niveau WARN).
- `libgcc_s_dw2-1.dll` importe `libwinpthread-1.dll` ; tous nos zips (-8 à -11) ont les deux dans `ll-deps`.
  Reproduit ici : la -11 extraite dans un dossier à espace, `ll-deps\libwinpthread-1.dll` retiré, Race TV donne
  exactement les mêmes messages (et tourne quand même). Avec le fichier remis : plus aucun. Ici, une
  `libwinpthread-1.dll` 64 bits est sur le PATH (`C:\Program Files\Git\mingw64\bin`), inutilisable par le
  loader 32 bits.
- `symbolResolver.cpp` : un chargement de DLL raté dit son erreur Windows ; pour 126 (`ERROR_MOD_NOT_FOUND`), les
  DLL importées introuvables à côté et ailleurs en 32 bits (`missingImports`, `is32BitDll`), par exemple « it
  needs libwinpthread-1.dll (only a 64-bit one, C:\Program Files\Git\mingw64\bin\libwinpthread-1.dll) ». Vérifié
  sur Race TV avec et sans le fichier. MinGW.
- À demander à l'utilisateur : le contenu de son `ll-deps` (surtout `libwinpthread-1.dll`, un antivirus ?), son
  `controls.ini` ([Common] ExitGame : sans cette ligne, vJoy 11 + 12 ensemble quittent le jeu), et comment le jeu
  s'arrête à l'écran (fenêtre qui se ferme, message ?).

### Arrêt du retour de force à la sortie d'un jeu (demande 211)
- Le plan des demandes 206 et 207, comme windowsloader :
  - `sdlFfbStop()` (`forceFeedback.c`) : une seule fois, de n'importe quel fil ; le fil du FFB prié de partir,
    le verrou du volant pris en 300 ms au plus (sinon « left to its driver » au journal), `SDL_StopHapticEffects`
    puis les effets détruits, le volant ouvert par son nom fermé ; ensuite rien n'est rouvert ni joué
    (`ffbUse`, `sdlFfbRumble`, branchement d'un appareil).
  - `netOutputsServo()` (`netOutputs.c`) : les trames servo de Cruis'n Blast, Dead Heat, Gaelco et Initial D 4
    (`patch.c`) gardent leur dernier couple (84) et sinus (85) ; à l'arrêt du serveur, `84 01 00 05` si le couple
    n'était pas nul, `85 10 00 15` si le sinus ne l'était pas, puis « mame_stop ». Les octets RawDrive des
    cartes Lindbergh, d'un autre protocole, restent tels quels.
  - `ffbStopAtExit()` : le volant, puis le serveur des sorties (`netOutputsEnable(false)`, Winsock gardé pour le
    jeu). Appelé au début de `sdlQuit()` (Échap, fenêtre fermée), par `atexit` enregistré après
    `netOutputsShutdown` (donc avant lui : `exit()` du jeu et du loader), dans `bridgeAbort`, dans `__assert_fail`
    (`gccBridge.cpp`) et avant le `_exit` de l'agent.
- Pas couvert, comme windowsloader : un plantage ou un processus tué de l'extérieur.
- Essayé, Cruis'n Blast fenêtre visible (le volant vJoy ouvert : « Effects sent to vJoy Device »), sorties réseau
  sur un port à part lues par un client, 600 images de course volant à fond (couple `84 00 28` en dernier) :
  - sortie de l'agent (`quit`, `_exit`) : « FFB: the effects stopped on vJoy Device (the game ends) », « the servo
    board's torque and sine set to none before mame_stop », puis le client reçoit `84 01 00 05` et « mame_stop »
    en dernier ; code de sortie 0 ;
  - fenêtre fermée (`WM_CLOSE`, `sdlQuit`) : les mêmes lignes, une seule fois malgré l'`atexit` qui suit.
  - Pas essayé : `exit()`, `abort()` et l'assertion du jeu (lus seulement), un vrai volant, BackForceFeeder.
- MinGW et MSVC (Visual Studio 18 2026) compilent.

### Release 3.0.15 -11 du 19/11 (demande 210)
- Depuis `22a2a20`, dans un worktree détaché : `version.h` à 3.0.15 avec `RELEASE_SUFFIX "-11"`, MinGW (Ninja,
  Release), 55 avertissements comme la -10. Worktree retiré ensuite.
- `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261119-11-njz3-win32.zip`, 18 592 691 octets, SHA-256 du
  zip `694ee6bfbd47578a191ccc0b2e058aebacac6985f8b41ae57b16b7b39659ed03`, de `linuxloader.exe`
  `df93c6382aff8ca72722a0cdf2dc369345268925042a809fdf5104955505734a` ; mêmes 20 fichiers que la -10, `ll-deps`
  repris ; seuls changent `linuxloader.exe`, `lang/fr.po` et `lang/linuxloader.pot` (en LF).
- Vérifié depuis le zip extrait : `--version` « linuxloader-v3.0.15-ffbedition-20261119-11-njz3 », `--list-games`
  identique à la -10 ; Cruis'n Blast, fenêtre visible, menu Tab ouvert 120 images puis fermé : même luminosité
  (71,7 avant, 109 et plus ensuite, comme sans menu) ; test des contacts : View, Tunes, Keypad5 et KeypadHash
  allument leur case ; Race TV à 60 i/s. Pas essayé : le pavé numérique lui-même, MSVC, les bornes.
- Image borne prévenue pour déployer (demande de njz3) : chemin, empreintes, nouveautés, la -10 à sauvegarder ; dans
  le menu de l'opérateur, ViewChange (vJoy 5 du banc) revient maintenant en arrière, descendre par MusicChange
  (Tunes) ou Down ; essai proposé sur les bornes : Tab et le test des contacts.
- Retour d'Image borne (19/11, accord de njz3) : -11 posée sur les deux bornes (SHA-256 du zip et de l'exe
  vérifiés, `--version` « linuxloader-v3.0.15-ffbedition-20261119-11-njz3 »), les 20 fichiers de la -10
  sauvegardés dans `_sauvegardes\linuxloader-3.0.15-10-avant-11-20261119` (empreintes vérifiées) ; ini,
  `controls.ini`, lanceurs et dossiers d'écriture inchangés (MusicChange sur `JOY0_BUTTON_11`, vJoy 12, ViewChange
  sur `JOY0_BUTTON_4`, vJoy 5).
- Essai sur racecab1, Cruis'n Blast en solo par `RunLinuxLoaderGame.cmd` : Tab ouvert puis fermé sur le menu de
  l'opérateur (image fixe), luminance moyenne 103,4 avant et 103,4 après ; légende du menu Scroll Down = Tunes,
  Select = Start, Exit/Back = View, Diagnostics et Switch Tests atteints par Start ; au test des contacts, View
  (vJoy 5), Tunes (vJoy 12) et la touche 5 du pavé numérique (vraie touche, `keybd_event`) allument leur case.
  Captures dans `archives-bornes\20261119\cruisnblast-ll11`. Sortie par Échap, banc retiré de racecab1.
  Pas essayé : racecab2 en jeu (mêmes fichiers par empreinte).

### Cruis'n Blast : boost sur Start, clavier PIN (demande 209)
- Pas de bouton de boost à part : le test des contacts n'en a pas, Start (le bouton START BLAST) en sert. Laissé
  ainsi ; dans Contrôles, l'info-bulle de Start le dit (« Dans Cruis'n Blast, sert aussi de boost »).
- Clavier PIN (comptes des joueurs) : 12 actions `Keypad0`..`Keypad9`, `KeypadStar`, `KeypadHash`, sans joueur,
  d'un nouveau type `JVS_CALL_KEYPAD` (hors de la carte JVS : un masque lu par `sdlInputKeypad()`), reliées pour
  Cruis'n Blast seulement (`remapPerGame`) ; `cruisnBlast.c` les donne aux emplacements 0x167..0x172 du jeu
  (0..9, *, #, d'après le fork d'aderumier). Vérifié au test des contacts, touche par touche : chacune allume la
  sienne et seulement elle.
- Par défaut : le pavé numérique (`KEY_KP_0`..`KEY_KP_9`, `KEY_KP_MULTIPLY`, # sur `KEY_KP_ENTER` et
  `KEY_KP_PERIOD`) dans `[Driving]` d'un nouveau `controls.ini` (`controlIniGen.c`). Un fichier déjà écrit, sans ces
  lignes, les prend aussi (`gKeypadDefaults`, `loadProfileFromIni`) ; la page Contrôles montre leurs lignes avec
  ces touches et ne les écrit qu'une fois changées. Libellés « Clavier PIN n », info-bulle, `fr.po` à jour
  (`update-translations.sh`, 316 messages traduits).
- Pas vérifié : les touches du pavé numérique elles-mêmes (le mode agent tient les actions, pas les touches), la
  page Contrôles à l'écran, MSVC, les bornes.

### Cruis'n Blast : entrées du menu de service et luminosité après Tab (demande 208)
- Test des contacts (Diagnostics > Switch Tests), en mode agent, chaque entrée tenue : Coin Slot 1 et 2, Start,
  Test, Service, Vol + (Up), Vol - (Down), volant et Gas Pedal répondaient ; View et Tunes jamais : le profil
  Driving envoie ViewChange sur `BUTTON_DOWN` (Vol -) et CardInsert sur `BUTTON_UP` (Vol +, en bascule), et rien
  sur `BUTTON_2` et `BUTTON_3`, que `cruisnBlast.c` lit pour View et Tunes. Pas reliés non plus, et laissés :
  DBV (monnayeur à billets) et le clavier du code PIN (comptes de joueurs).
- `remapPerGame` (`sdlInput.c`), Cruis'n Blast : ViewChange sur `BUTTON_2` (View), MusicChange sur `BUTTON_3`
  (Tunes) ; CardInsert, Card1Insert, Left, Right et les actions du joueur 2 (sauf sa pièce, Coin Slot 2) retirées.
  Vérifié : View, Tunes, Vol +, Vol -, Start et Service s'allument au test des contacts ; `inputs` de l'agent et la
  liste « ce que le jeu reçoit » des contrôles n'ont plus que les entrées lues. Toutes ont leur ligne dans
  `[Driving]` de `controls.ini`, donc dans la page Contrôles (Changer de vue, Changer de musique, Haut, Bas).
- Dans le menu de l'opérateur, le jeu prend lui-même Tunes pour descendre, Start pour choisir et View pour revenir
  (comme les boutons rouge, vert et bleu de ses icônes). Sur les bornes, ViewChange (vJoy 5) descendait dans le menu ;
  avec ce changement il y revient en arrière : descendre se fait par MusicChange (Tunes) ou Down.
- Gas Pedal affiche 1.00 (0000) relâché et 0.00 (1023) enfoncé avec l'étalonnage local : pas regardé plus loin.
- Luminosité : reproduite en mode agent fenêtre visible avec une nouvelle commande `menu settings N` (le menu Tab
  ouvert N images puis fermé, `agent.c`, `guiOverlay.cpp`) : moyenne de l'image divisée par deux environ après le
  menu (74 avant, 37 après), rien sans le menu. Ce n'était ni la pause ni les échanges d'images : c'est le dessin du
  menu. Cruis'n Blast active `GL_FRAMEBUFFER_SRGB` ; le menu le coupe pour lui et `glPopAttrib` ne le rendait pas
  sur ce pilote. Rendu à la main après `glPopAttrib` : même luminosité avec et sans menu. Race TV inchangé avec le
  menu (mêmes moyennes avec et sans).
- Constat à part : en mode agent caché (rendu hors écran), les captures de Cruis'n Blast sont environ deux fois plus
  sombres que la fenêtre (le jeu écrit en sRGB dans un FBO qui ne l'est pas) ; pas corrigé.

### Arrêt du retour de force à la sortie d'un jeu (demandes 206 et 207)
- Aujourd'hui (lu dans le code, rien essayé) : Échap et fenêtre fermée passent par `sdlQuit()` (`sdlCalls.c`),
  dont `SDL_Quit` ferme les volants et retire leurs effets, le fil du FFB pas arrêté avant (course possible), puis
  `exit(0)` : `netOutputsShutdown` (`atexit`, `init.c`) envoie « mame_stop ». `exit()` du jeu (`bridgeExit`) :
  « mame_stop » seul, le volant laissé à la fin du processus. `abort()`, `_exit` de l'agent, `TerminateProcess`
  de `gccBridge.cpp`, plantage, kill : rien. `sdlFfbShutdown()` (`forceFeedback.c`) n'est appelé nulle part.
- windowsloader (réponse de Windows loader, son code local pas commité) : crochets `ExitProcess` et
  `TerminateProcess` du processus lui-même (`system.cpp`) ; `wl_controls_ffb_stop()` (`controls.cpp`) :
  `SDL_StopHapticEffects` puis `SDL_CloseHaptic` dans le fil des commandes, 300 ms d'attente au plus depuis un
  autre fil, volant jamais rouvert ; `wl_outputs_stop()` (`outputs.cpp`) : trame `84 01 00 05` (couple nul) avant
  « mame_stop » pour les trames servo qu'il fabrique, rien de plus pour RawDrive ; plantage ou kill : rien ;
  vérifié seulement jusqu'à l'appel, pas sur un volant ni sur vJoy.
- Plan équivalent proposé pour linuxloader :
  - `sdlFfbStop()` : une seule fois, fil du FFB arrêté, verrou du volant pris (attente bornée), effets arrêtés et
    détruits, volant fermé, jamais rouvert (changement de périphérique, branchement) ;
  - couple nul `84 01 00` (et `85 10 00`, vibration coupée) avant « mame_stop » pour les trames servo du loader
    (Cruis'n Blast, Dead Heat, Gaelco) et d'Initial D 4, RawDrive des Lindbergh laissé tel quel ;
  - appelés, volant d'abord, dans `sdlQuit()` avant `SDL_Quit`, à `exit()` (`atexit`), dans `bridgeAbort`, avant
    le `_exit` de l'agent et le `TerminateProcess` de `gccBridge.cpp` ;
  - en option : le processus parent rouvre brièvement le volant après un plantage ou un kill du jeu ;
  - vérification sur le vJoy de ce PC, puis sur les bornes par Image borne avec l'accord de njz3.

### Modèle solo de Cruis'n Blast et `--seed-dir` (demande 205)
- Préparé par Image borne dans `gameassets` (accord de njz3), pas encore sur les bornes :
  `Emulators\linuxloader\saves_single\cruisnblast` (54 fichiers du `Saves\linuxloader_single\cruisnblast` de
  racecab1, sans `errorlog.txt` ni `gamelog.txt`), et `RunLinuxLoaderGame.cmd` avec `--write-dir
  "...\linuxloader_single" --seed-dir saves_single`. `saves` reste le modèle link de la borne (Build-Config).
- Réponse, lue dans `writeDir.c` : le dossier d'écriture n'est pas une copie du dossier du jeu mais une couche
  dessus. `writeDirForRead` prend le fichier de `WRITE_DIR\<jeu>` s'il y est, sinon celui du dossier du jeu ;
  `writeDirForWrite` écrit dans `WRITE_DIR\<jeu>` (le fichier du jeu copié d'abord pour un ajout). `--seed-dir`
  copie seulement, au lancement, les fichiers de `SEED\<jeu>` absents de `WRITE_DIR\<jeu>` (`seedFolder` dans
  `writeDirEnterGame`), sans rien remplacer ni effacer.
  - Jeu sans `SEED\<jeu>` : « seed folder: no …, nothing to seed », comme sans `--seed-dir`.
  - Fichier absent du modèle : lu dans le dossier d'écriture s'il y est, sinon dans celui du jeu.
  - `SEED_DIR` relatif : au dossier de `linuxloader.exe` (`absoluteFolder`), pas au dossier courant ; introuvable,
    « not found » au journal et le jeu démarre quand même.
  - `Saves\linuxloader_single\cruisnblast` existant déjà sur les bornes, le modèle n'y copie rien : il ne sert qu'à
    une image neuve ou un dossier vidé.
- Retour d'Image borne (18/11, accord de njz3) : modèle `Emulators\linuxloader\saves_single\cruisnblast` posé
  dans `gameassets` et sur les deux bornes, `RunLinuxLoaderGame.cmd` avec `--seed-dir saves_single` posé sur les
  deux, l'ancien dans `_sauvegardes\linuxloader-lanceur-avant-seed-solo-20261118` ; `.gitattributes` de
  `gameassets` : `saves_single/** -text`, comme les modèles link. Pas essayé : le modèle ne copie rien tant que
  `Saves\linuxloader_single\cruisnblast` existe.

### Release 3.0.15 -10 du 18/11 (demande 204)
- La fenêtre « Options du jeu » du picker (demande 197) commitée seule, `c4075ec`, et poussée sur
  `origin/dev/ffbedition`. La -10 en est construite, dans un worktree détaché : `version.h` à 3.0.15 avec
  `RELEASE_SUFFIX "-10"`, MinGW (Ninja, Release), 55 avertissements comme la -9. Worktree retiré ensuite.
- `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261118-10-njz3-win32.zip`, 18 590 294 octets, SHA-256 du
  zip `f4a00d88df1b3c22ffb1538cb6406e78a1ef541e097221debfcf7631ff762c7d`, de `linuxloader.exe`
  `9ccb0f4a1ae42b9f0a16bfc458abad38f620e7475e84a99996c02d6a93fd728f` ; mêmes 20 fichiers que la -9, `ll-deps`
  repris de la -9 ; seuls changent `linuxloader.exe`, `lang/fr.po` et `lang/linuxloader.pot` (remis en LF).
- Vérifié depuis le zip extrait, en mode agent caché : `--version` « linuxloader-v3.0.15-ffbedition-20261118-10-njz3 » ;
  `--list-games` identique à la -9 ; Cruis'n Blast à 60 i/s, pièce et Start, choix de la course ; Race TV à
  60 i/s jusqu'à l'écran CRIWARE. Pas essayé : la fenêtre d'options du picker depuis le zip, les autres jeux, les
  bornes.
- Image borne prévenue ensuite (demandé par njz3) : chemin, empreintes, nouveauté ; rien d'urgent, la -9 suffit pour Cruis'n Blast ; si le propriétaire la veut, même procédure que la -9, la -9 sauvegardée. Bornes encore sur la -9.
- Retour d'Image borne (18/11, accord de njz3) : -10 posée sur les deux bornes (SHA-256 du zip et de l'exe vérifiés,
  `--version` « linuxloader-v3.0.15-ffbedition-20261118-10-njz3 ») ; les 20 fichiers de la -9 sauvegardés dans
  `_sauvegardes\linuxloader-3.0.15-9-avant-10-20261118` (empreintes vérifiées) ; ini, `controls.ini`, lanceurs et
  dossiers d'écriture inchangés. Pas essayée en jeu sur les bornes.

### Cruis'n Blast depuis AttractPlus : fichiers et dossiers d'écriture (demande 203)
- Le propriétaire veut lancer Cruis'n Blast par le loader depuis AttractPlus, et retirer du dossier du jeu les
  fichiers ajoutés hors `racefiles.txt` : le plugin FFB (`FFBPlugin.*`, `MetroFramework.dll`, `winmm.dll`,
  `SDL2.dll`), TeknoParrot (`teknoparrot.ini`, `TeknoParrot\`), `fmod.dll` et `fmodstudio.dll`.
- Aucun n'est utilisé par la -9 : le jeu charge `libfmod.so.7` et `libfmodstudio.so.7` de `utils\`
  (`symbolResolver.cpp`). `rawthrills\` (cpuinfo, udev, usbflash), `tmp\`, `eeprom.bin` et `sram.bin` sont créés
  par le loader dans le dossier d'écriture.
- Vérifié ici, la -9 extraite du zip, sur un dossier réduit à ce qu'Image borne garde (`game`, `env`, `g5`,
  `origfiles`, `programs_dec`, `utils` en jonctions, `pmuser`, `*.ppm`, `GeneralPurposeStateMachine.txt`,
  `racecrc.txt`, `racefiles.txt`, `version.txt`), un dossier d'écriture neuf et `--seed-dir` contenant
  `cruisnblast\pmuser\adj\save\net` de `cb_link1` (Network On) : « Link: … 192.168.1.107 », 60 i/s, voiture,
  « Starting race with 1 human(s), 9 AI », course à Londres. Le solo n'attend pas de partenaire avec Network On.
- Une première extraction de la -9 (`z9`, scratchpad) était incomplète, sans `ll-deps` : le zip est intact
  (`unzip -t`, 20 fichiers, comme posé par Image borne), extraction refaite (`z9b`).
- Conseil envoyé à Image borne :
  - copier une fois `Saves\linuxloader_cruisnblast\cruisnblast\`, déjà étalonné et réglé, sans les journaux,
    dans `Saves\linuxloader<CAB_ID>\cruisnblast\` (link, tel quel) et `Saves\linuxloader_single\cruisnblast\` ;
  - pour le solo, Network Off dans le menu, réglé une fois par `RunLinuxLoaderGame.cmd` ;
  - `SEED_DIR` seulement si les dossiers d'écriture sont vidés de temps en temps ;
  - les fichiers retirés déplacés en sauvegarde plutôt qu'effacés (TeknoParrot ne lancera plus le jeu sans eux).
- Fait par Image borne le 17/11, sur les deux bornes et dans `gameassets` :
  - AttractPlus : la ligne retirée des 13 listes TeknoParrot, ajoutée à ArcadeLoaders (LinuxLoader) et à
    ArcadeLoadersMulti (LinuxLoaderMulti) ;
  - une ligne CruisnBlast dans `RunLinuxLoaderGame.cmd` et `RunLinuxLoaderLinkGame.cmd` ;
  - modèles link dans `Emulators\linuxloader\saves_link_cab1|2\cruisnblast` (Network On, ID 1 et ID 2), amorcés
    par `--seed-dir` ;
  - solo : `Saves\linuxloader_single\cruisnblast` posé à la main (Network Off), sans modèle dans l'image : sur une
    image neuve, le premier lancement solo repasse par l'étalonnage ;
  - essayé par les lanceurs, en solo et en link à deux.

### Cruis'n Blast sur les bornes, seul et en link (demande 202)
- Le jeu y était déjà, identique sur les deux bornes : `C:\Racecab\Games\Cruisn Blast 1.25 - Raw Thrills PC
  based` (11,94 Go), lancé par TeknoParrot depuis AttractPlus. Son `game` a la même empreinte que le nôtre
  (`CDB5F6B6…`, le dump déchiffré) ; `game.Backup Original` (`59289CE9…`) est la version chiffrée, que le loader ne
  reconnaît pas. Pare-feu Windows désactivé sur les deux bornes.
- Lancement par Image borne, avec l'accord du propriétaire, depuis `C:\Racecab\Emulators\linuxloader` :
  `linuxloader.exe "...\game" --write-dir C:\Racecab\Saves\linuxloader_cruisnblast`, rien d'écrit dans le dossier
  de TeknoParrot, AttractPlus pas touché.
- Seul sur racecab1 : 60 i/s en 1920x1080, course à Londres, retour de force, sortie par Échap. Au premier lancement
  de chaque borne, étalonnage du volant et du gaz (fait par vJoy : X 1.0 puis 0.0, Y 0.0 puis 0.5, Start entre
  chaque étape). « Serial Number mismatch. audit=99999 Dongle=12648430 » dans `errorlog.txt` seulement (dongle émulé
  0xC0FFEE contre l'audit de TeknoParrot) : rien à l'écran, ne bloque pas le link.
- Menu de l'opérateur : Test tenu 1,5 s l'ouvre (un appui bref ne suffit pas) ; Scroll Down = `Down` de
  `[Driving]`, sur les bornes ViewChange (vJoy 5, aussi sur `BUTTON_DOWN`), appui de 80 ms par ligne ; Test choisit
  ou bascule On/Off ; Service revient. Machine ID affiché de 1 à 8 : « ID 1 » (`val = 0`) sur racecab1, « ID 2 »
  (`val = 1`) sur racecab2 ; Network On des deux côtés. « Machine will reboot after leaving this menu » : pas de
  redémarrage sous le loader, quitté par Échap et relancé.
- Link : « Link: Cruis'n Blast's address is this PC's » 192.168.1.4 (racecab1) et 192.168.1.5 (racecab2) ; chacune
  « Connected to machine id » de l'autre en quelques secondes ; pièce et Start sur racecab1 : « LINKED GAME
  STARTING / Player 1 vs Player 2 » sur racecab2, qui rejoint ; photo « LOOK UP! » (pas de webcam : mire), course
  à Londres, « Starting race with 2 human(s), 8 AI » des deux côtés, PLAYER1 et PLAYER2 au classement des deux ;
  760 et 747 paquets de retour de force ; sortie par Échap des deux côtés.
- Pas fait : lancer Cruis'n Blast par le loader depuis AttractPlus (il y passe toujours par TeknoParrot).

### Release 3.0.15 -9 du 17/11 (demande 201)
- Depuis `30c5982` (Cruis'n Blast 1.25 et son link), construite dans un worktree détaché propre : la fenêtre
  d'options du picker (demande 197, pas commitée) n'y est pas. `version.h` du worktree à 3.0.15 avec
  `RELEASE_SUFFIX "-9"`, MinGW (Ninja, Release), 55 avertissements, aucun dans `cruisnBlast.c` ni dans le code
  du link. Worktree retiré ensuite.
- `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261117-9-njz3-win32.zip`, 18 591 030 octets, SHA-256 du zip
  `1e98e5dd09e7c5db9261c7465df2ebde0cd348417d39b7c053a870de4f9b9f45`, de `linuxloader.exe`
  `0c417015459fde8da281b61a574b0a622ba0537c3753a69b218551e0806f8bcb` ; mêmes 20 fichiers que la -8, `ll-deps`
  repris de la -8. Le checkout du worktree donnait `lang/` en CRLF : remis en LF comme les releases précédentes
  (`fr.po` ne diffère de la -8 que par deux fins de ligne).
- Vérifié depuis le zip extrait, en mode agent caché : `--version` « linuxloader-v3.0.15-ffbedition-20261117-9-njz3 » ;
  96 lignes à `--list-games`, dont `cruisnblast` ; Cruis'n Blast à 60 i/s, pièce et Start, choix de la course ;
  Race TV à 60 i/s jusqu'à l'écran CRIWARE. Pas essayé : les autres jeux, les bornes.
- Image borne prévenue : chemin, empreintes, nouveautés ; Cruis'n Blast n'est pas sur les bornes (12 Go, à copier
  seulement avec l'accord du propriétaire) ; pour le link : Network on et machine ID 0 / 1 dans le menu de chaque
  borne, pare-feu ouvert à `linuxloader.exe` (UDP 46500, TCP 46516, UDP 46532) ; garder la -8 en sauvegarde.
- Retour d'Image borne (17/11, accord du propriétaire, qui a choisi « la -9 seule ») : -9 posée sur les deux bornes
  dans `C:\Racecab\Emulators\linuxloader` (SHA-256 du zip vérifié, 20 fichiers, réglages inchangés, `--version`
  « linuxloader-v3.0.15-ffbedition-20261117-9-njz3 », même `linuxloader.exe` sur les deux) ; la -8 sauvegardée
  dans `C:\Racecab\_sauvegardes\linuxloader-3.0.15-8-avant-9-20261117` (MD5 vérifiés).
- Essai sur racecab1, 1920x1080, au banc vJoy : Dead Heat, Initial D 5 et Race TV en plein écran (60 i/s pour
  Initial D 5 et Race TV), retour de force reçu (35, 32 et 470 paquets), aucune boîte d'erreur, sortie par Échap.
- Pas essayé : racecab2 en jeu (mêmes fichiers par empreinte) ; Cruis'n Blast et son link, le jeu n'étant pas
  copié sur les bornes (12 Go).

### Le link de Cruis'n Blast (demande 200)
- Le fork n'en fait rien. Le jeu a son propre link (g5 : `UNet`, `CNet`, `GNet`) : réglages du menu de l'opérateur
  `networked` (Network on/off), `machineID` (0 à 7, distincts), et en mode dev `netchannel` et `netStaticIP` (on par
  défaut : il écrirait `/etc/network/interfaces` en 192.111.<canal>.<id>, sans effet ici). Sauvés dans
  `pmuser/adj/save/net/<nom>.0/1/2.txt`, trois copies écrites ensemble : 0x14, SHA-1 du texte, sa longueur, le
  texte (`val = …`).
- Le jeu prend son adresse d'eth0 (ioctl), y ouvre un socket UDP 46500, trouve les bornes de son canal
  (« Connected to machine id »), puis l'hôte d'une course écoute en TCP (46516) et les autres s'y connectent.
- Ici à deux copies (`games/cb_link1`, `cb_link2` : jonctions vers `games/cruisnblast`, `pmuser` copié ; machine ID
  0 / 1, Network on, `LOCAL_LINK_ADDRESS` 127.0.0.2 / .3), pilotées ensemble (`cb_duo.py`, scratchpad) : reliées
  dès le démarrage, « Up to 2 can play » ; pièces et Start sur les deux : « JOIN IN NOW! » chez l'autre, « Linked
  Game Starting », choix de la course, voiture, photo échangée, « Starting race with 2 human(s), 8 AI », course à
  Londres, PLAYER1 et PLAYER2 au classement. Rien à changer pour ça.
- Pour deux PC : eth0 restait 127.0.0.1 (le jeu seul). Maintenant, Network on (`cruisnBlastLinked`, le fichier lu par
  le dossier d'écriture), eth0 est l'adresse du PC sur son réseau (`sharedLanAddress`), comme pour Maximum Tune 3.
  Vérifié ici sur une copie seule : « IP is 192.168.1.134 », socket UDP créé. Pas essayé à deux PC.
- Sur les bornes, il faudra : Network on et des machine ID différents dans le menu de chaque borne ; UDP 46500 et
  les ports TCP de l'hôte ouverts au pare-feu pour le loader.

### Cruis'n Blast 1.25 depuis le fork d'aderumier (demande 198)
- Branche `rawthrills` d'aderumier (SPiRiT, CC BY-NC-SA 4.0) : 84 commits, environ 60 jeux (Raw Thrills, IGS, Namco,
  Teamplay, Global VR...), tous pour la version Linux du loader (LD_PRELOAD, X11/GLX, evdev) ; leur guide Windows ne liste
  que des jeux Lindbergh. Choix de l'utilisateur : porter Cruis'n Blast vers notre loader Windows, avec leur code comme
  modèle.
- Le jeu : `\\racecab1\C\racecab\Games\Cruisn Blast 1.25 - Raw Thrills PC based` copié dans `games/cruisnblast` (sans
  le dossier TeknoParrot) ; `game` est le programme tel que l'enveloppe HASP l'a déchiffré en mémoire (CRC du fichier
  0xb919dbd6, celui du fork ; CRC partiel 0xddaf18ba), `game.Backup Original` l'original chiffré.
- Fait (rien de commité) :
  - `gameData.c` : `CRUISN_BLAST` (0xddaf18ba), en `NOT_WORKING` ; `patch.c` appelle `cruisnBlastInstall`.
  - `hardware/rawthrills/cruisnBlast.c` (d'après le fork) : le dongle HASP répondu dans le jeu (`hasp_*`, `Dongle*`, et
    les remplaçants du dump à 0x0804829a/833c/842a), sa mémoire de 128 octets gardée dans `dongle_memory.dmp` ; les
    chemins de la borne (`/pm` = dossier du jeu, `programs_enc` → `programs_dec`, `pmuser`, `/mnt/usbflash`,
    `/etc/udev`) par une réécriture des chemins dans `ConvertPath` (`sharedSetPathRewrite`) ; `/proc/cpuinfo` lu par
    `open` (la vitesse du processeur de ce PC, du registre) ; les cartes de la borne coupées (`Wheel_*`,
    `pmrt_usb_*`, `io_usbdev_init`, `read_thread_func`...) ; le gestionnaire de caméras des pistolets IR
    (`cmgr_thread_main`) arrêté.
  - `libcMoreBridge.cpp` (l'en-tête existait depuis octobre) : les variantes `_chk` de la glibc, les chaînes larges à
    `wchar_t` de 32 bits (`wcstok`, `swscanf`, `fwprintf`...), `iconv`, `uname`, `sysinfo`, `getrlimit`, `mprotect`,
    les tables de montage et de connexion vides, et les alias `__isoc99_sscanf`, `__sysv_signal`...
  - `rawThrillsBridge.cpp` : 22 fonctions OpenGL 3 en cdecl (`glBlitFramebuffer`, blocs d'uniformes, binaires de
    programmes...).
  - ALSA (pour FMOD) : la liste des sorties (`snd_device_name_hint`), `hw_params_sizeof`, `set_rate`, `nonblock`...
  - `clock_gettime` : `CLOCK_MONOTONIC` et les autres horloges (seule `CLOCK_REALTIME` marchait : FMOD échouait).
  - `symbolResolver.cpp` : une bibliothèque Linux chargée une seule fois par fichier (libfmod.so.7 l'était deux fois,
    par le jeu et par libfmodstudio).
  - `elfLoader.cpp` : un programme sans sections (une copie mémoire) a la place de son ancien tas, 256 Mo après lui,
    rendue utilisable : il y garde des pointeurs (le jeu écrivait à 0x0C2503A0).
  - Outils : `LL_FAULTS=1` écrit chaque violation d'accès avec sa pile ; en mode agent le journal n'est plus en
    tampon ; les échecs de compilation et d'édition de liens GLSL sont au journal ; un symbole manquant est écrit en
    WARN, sans boîte d'erreur en mode agent.
- Où il en est : le jeu ouvre sa fenêtre (1360x768), FMOD et ALSA démarrent, les shaders se chargent (le jeu garde ses
  programmes compilés en `.bin`) ; il s'arrête sur 20 ressources `.g5` non chargées (polices, `screen_global`,
  `cameras_basic`, pourtant présentes dans `g5/race/data/g5`), puis `std::bad_alloc`. Restent aussi : le son SDL 1.2
  (`Mix_OpenAudio` : notre SDL 1.2 n'a pas de son), `iconv` à l'emplacement de GOT 0x08a4e00c (pas dans les
  enregistrements de l'enveloppe), les entrées (carte RIO : volant et pédales sur les entrées GUN0 X/Y du moteur), le
  retour de force (`Wheel_Set`), la résolution (`ParseCommandLineArgs`).
- Suite (16/11, soir) :
  - Les ressources ratées et le `std::bad_alloc` : l'espace d'adressage du processus (32 bits, 4 Go) est plein, 3,8 Go
    engagés : 341 Mo d'images (DLL), 3 Go privés en 231 blocs de 4 à 16 Mo. Le `malloc` du jeu n'en tient que 137 Mo,
    ses `mmap` presque rien ; il a donné 1,2 Go au pilote OpenGL (700 Mo de textures compressées, 256 Mo de tampons,
    205 Mo de textures). C'est le pilote OpenGL 32 bits de NVIDIA qui en garde des copies dans le processus, environ
    2,5 fois. Sous Linux, sur la borne d'origine, la même chose tient.
  - Essayé : Zink (l'OpenGL de Mesa sur Vulkan, `LL_ZINK=1`, le code existait, désactivé) ; avec les corrections GLSL du
    fork (sortie `out_Bloom` à côté de `gl_FragData`, listes d'initialisation, `GL_ARB_gpu_shader5`, `#version 120`),
    tous les shaders passent, mais la mémoire manque encore plus tôt (vers 7 s ; « NVVM compilation failed » aussi).
  - Corrigé en chemin (servent à tous les jeux) : les piles des fils POSIX étaient engagées en entier
    (`_beginthreadex` sans `STACK_SIZE_PARAM_IS_A_RESERVATION`) : réservées, au plus 32 Mo ; la place de l'ancien tas
    ramenée à 64 Mo.
  - Outils ajoutés : `LL_ALLOCS=1` (allocations de 4 Mo et plus, `mmap` de 1 Mo et plus, données données au pilote
    OpenGL), une carte de l'espace d'adressage au journal à `abort()` et au premier `malloc` raté.
  - Le jeu va jusqu'à sa course de démo (Madagascar) avant d'être à court. Pistes : faire charger moins au jeu ;
    un rendu dans un processus 64 bits à part ; voir comment TeknoParrot, qui fait tourner ce jeu sur les bornes, s'y
    prend.
- Suite et fin (17/11) :
  - TeknoParrot (`ElfLdr2\BudgieLoader.exe`) est aussi un processus 32 bits (msys, `regal32.dll`, `TPGfx.dll`) : code
    fermé, pas regardé de plus près.
  - La vraie cause : 2,7 Go en 184 segments de 15 Mo du tas du CRT, appelés par `SDL_malloc` (trouvé en interceptant
    `NtAllocateVirtualMemory`, `LL_ALLOCS=1`, et un exe lié sans `-s`). FMOD ouvre sa sortie ALSA non bloquante et
    écrit sans arrêt ; notre `snd_pcm_writei` mettait tout dans la file du flux SDL3, sans limite ni `-EAGAIN`.
    Corrigé (`alsa2sdl.c`) : au plus la taille du tampon, `-EAGAIN` en non bloquant, l'attente sinon ; sans
    périphérique, la file vidée au rythme du son. Le pilote OpenGL n'y était pour rien (les 2,5 fois étaient ce tas).
    L'essai de Zink reste possible (`LL_ZINK=1`, avec les corrections GLSL du fork pour ce jeu), pas nécessaire.
  - Commandes (`cruisnBlast.c`, d'après le fork) : `io_rio_loop` accroché (MinHook), les entrées du moteur
    (`io_get_input_analog`, `io_get_input_digital`, `io_input_analog_update`, le drapeau de `io_new_data_present`)
    nourries de l'état JVS du loader : `ANALOGUE_1` volant (0x173), `ANALOGUE_2` accélérateur (0x174), `ANALOGUE_3`
    ou `BUTTON_1` frein, `BUTTON_2` vue, `BUTTON_3` musique, `START`, `SERVICE`, `TEST`, Haut/Bas (volume et menus),
    les deux monnayeurs (une impulsion de 80 ms par pièce).
  - Retour de force : `Wheel_Set(force)` en trames 80/81/83/84 du modèle de la carte servo (comme les Gaelco) ;
    menus : un quart du centrage demandé (0x08babbac), course : la force du jeu et ses effets allumés (0x09c28504).
  - Son SDL 1.2 (`sdl12Bridge.c`, pour le SDL_mixer du jeu, ses sons de menu) : de vrais `SDL_RWops` sur nos fichiers,
    `SDL_LoadWAV_RW` (PCM), `SDL_BuildAudioCVT`/`SDL_ConvertAudio` (SDL3), `SDL_OpenAudio` avec le callback du jeu sur
    un flux SDL3, pause, verrou, `SDL_MixAudio`.
  - Picker : `game` ajouté aux noms de programmes ; le jeu en `WORKING`.
  - Vérifié en mode agent (caché) : premier lancement, calibrage du volant (gauche 1023, droite 0) et des pédales, menu
    Diagnostics ; puis attract « PRESS START », deux pièces, Start, l'écran de la photo (sans caméra : une mire),
    course à Londres à 147 km/h, 60 i/s, forces constantes de 0,6 à 0,94 envoyées au volant. Pas essayé : la fenêtre
    affichée et le plein écran, un vrai volant, le son à l'oreille, les bornes.
  - Pas de régression : Dead Heat, Nirin, Maximum Heat 3D (eux aussi en SDL 1.2), Race TV, Initial D 4 Export,
    Maximum Tune 3DX+ à 60 i/s (Nirin 55) avec leurs images. MinGW et MSVC compilent.
- Pas de régression vue : Race TV, Dead Heat, Initial D 4 Export et Maximum Tune 3DX+ à 60 i/s avec leurs images.

### Options du jeu depuis le picker (demande 197)
- Demandé par njz3 via la session Windows loader Berstett, sur le modèle de windowsloader (`3800c6a`). Ici la table des
  options (`config/gameOptions.c`) et la page « Options du jeu » (`guiGameOptions.cpp`) étaient déjà dans le même exe
  que le picker : rien à déplacer.
- Picker (`picker.cpp`) : sur la fiche d'un jeu reconnu, le bouton « Options du jeu (O) », la touche O ou Y à la
  manette ouvrent une fenêtre avec la page du menu en jeu (mêmes options, mêmes aides), dans un enfant
  `ImGuiChildFlags_NavFlattened` (le clavier et la manette passent des options aux boutons). Les réglages sont ceux du
  jeu, lus comme lui (`loadGameConfigFile`, `config.c`) : le fichier avec lequel le picker le lance (`linuxloader.ini`
  du dossier du jeu, `<nom court>.ini` ou `<dossier>.ini` à côté du loader, sinon `linuxloader.ini` du loader), sa
  section `[Game.<nom court>]` par-dessus les clés générales ; ceux du picker sont gardés à part pendant ce temps et
  remis à la fermeture. « Sauvegarder » écrit `[Game.<nom court>]` (options et cartes) dans ce fichier ; « Fermer »,
  Échap ou B ferment sans sauvegarder (sauf si une liste est ouverte, qui les prend) ; tant que la fenêtre est ouverte,
  Entrée, les flèches et les tuiles ne lancent ni ne changent le jeu, Tab n'ouvre pas les réglages. La page, en mode
  picker, n'écrit pas « (au prochain lancement) » à chaque option mais une ligne « Pris en compte au prochain lancement
  du jeu. ». L'aide du picker cite O. Trois textes traduits (`fr.po`, catalogue refait par `update-translations.sh`).
- Dossier d'écriture (demandé ensuite par njz3, via la même session) : le picker trouve le fichier comme le jeu
  (`mainShared.c`, `writeDir.c`, `config.c`) : le fichier de lancement (celui que le picker passe par `-c`, sinon
  `linuxloader.ini` du loader) ; s'il a un `[Paths] WRITE_DIR` (relatif au dossier du loader), le `linuxloader.ini` à
  la racine du dossier d'écriture ; puis `<nom court>.ini` à côté d'un `linuxloader.ini` s'il existe. Copie pas encore
  faite : les valeurs sont lues dans le fichier de lancement, et la copie en est faite à la première sauvegarde, comme
  au lancement du jeu ; le fichier d'origine n'est alors jamais modifié. Un dossier d'écriture qui ne peut pas être
  écrit (vérifié comme au lancement, `writeDirUsable` : le dossier fait, un fichier écrit puis effacé) : le jeu lirait
  les fichiers d'origine, la fenêtre les lit aussi, « Sauvegarder » est grisé et la fenêtre dit « Rien n'est
  sauvegardé : le dossier d'écriture ne peut pas être écrit. ». La fenêtre affiche le fichier lu et écrit, et le
  dossier d'écriture. Quatre textes traduits. Ouvrir la fenêtre fait le dossier d'écriture s'il n'existe pas (comme un
  lancement).
- MinGW et MSVC compilent ; picker ouvert dans un dossier à part : le bouton et l'aide s'affichent, en français. La
  fenêtre elle-même n'a pas été essayée : SDL ne prend ni les touches ni les clics envoyés à une fenêtre sans le focus,
  et je n'ai pas pris le focus du bureau. À essayer à la main.

### Release 3.0.15 -8 du 14/11 (demande 196)
- Depuis `edef2f0` (la -7 et la correction d'Initial D en rendu hors écran). MinGW, 53 avertissements :
  `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261114-8-njz3-win32.zip`, 18 558 264 octets, SHA-256 du zip
  `600b61be6664da580e6c6893f64f529b13bc6684e56e0d76a88c1a0c559adfec`, de `linuxloader.exe`
  `00e7d32cadd1aca2d95e0ba2edd73c73b4092623dd3bac2fcff5776ddb5370ec` ; mêmes 20 fichiers que la -7, seul
  `linuxloader.exe` change.
- Vérifié depuis le zip (mode agent caché, donc hors écran) : `--version` « linuxloader-v3.0.15-ffbedition-20261114-8-njz3 » ;
  Initial D 4 Export, 4 Japon et 5 Export, 40 s chacun à 60 i/s, images comme fenêtre visible (avec la -7 : noires) ;
  Dead Heat 120 s, captures comme la -7 ; Race TV avec `FFB_CONSTANT_GAIN = 50` et `FFB_DAMPER_GAIN = 200` : couple
  0,1467 pour 0,2933, damper 0,0926. Deux premières mesures de Dead Heat à 36 et 44 i/s : la charge du PC (GPU pris par
  une autre session), refaites dans l'autre ordre, -7 et -8 à 59 à 60 i/s. Pas essayé : un vrai écran en 1024x768, les
  bornes.
- Essai d'Image borne (14/11, accord du propriétaire) : -8 posée sur les deux bornes, la -7 gardée dans
  `_sauvegardes\linuxloader-3.0.15-7-avant-8-20261114`, aucun réglage changé. Racecab2, bureau en 1024x768, écran
  Philips seul, lancé comme AttractPlus, environ 60 s de conduite par vJoy puis Échap :
  - Initial D 4 Export Rev D, Initial D 4 Rev B, Initial D 5 Export 2.0 : image (luminosité de l'écran 51 à 54, 0 avec
    la -7), 60 i/s, 63 effets FFB reçus par vJoy, sortie par Échap ;
  - Dead Heat (52 i/s, comme la -7) et Race TV (60 i/s) : comme avant ;
  - mode d'écran resté en 1024x768, aucune boîte d'erreur.
- En 640x480 (racecab2, racecab1 occupé ; `SetCRT31_640x480p`, puis retour en 1024x768), même essai : Initial D 4
  Export Rev D, 4 Rev B et 5 Export 2.0 s'affichent (luminosité de l'écran 36 à 42, 0 avec la -7), 60 i/s, 32 effets
  FFB, sortie par Échap, mode resté en 640x480, aucune boîte d'erreur.
- Pas encore fait : la confirmation à l'œil du propriétaire sur l'écran Philips.

### Initial D noir sous 1360x768 (demande 195)
- Signalé par Image borne : sur les deux bornes, écran Philips seul en 1024x768 (et 640x480 le 12/11), Initial D 4
  Export Rev D, Initial D 4 Rev B et Initial D 5 Export 2.0 tournent à 60 i/s et quittent par Échap, mais leurs
  captures sont noires ; les 13 autres jeux du loader s'affichent ; en 1920x1080 (octobre), Initial D s'affichait.
- Cause : un écran (ou une fenêtre) plus petit que l'image du jeu, 1360x768 pour Initial D, fait passer au rendu hors
  écran (`blitStretch`, « Offscreen rendering ») : le jeu dessine dans `fboId`, que `blitPresent` met à l'échelle de
  la fenêtre ; les `glBindFramebuffer(EXT)` du jeu vers la fenêtre (0) sont redirigés vers `fboId`. Initial D rend
  par des pbuffers GLX, émulés par des FBO (`pbufferEmu.c`, depuis le 28/10) ; quand il revient à la fenêtre,
  `pbufferBindDrawable` faisait `glBindFramebuffer(GL_FRAMEBUFFER, 0)` lui-même, sans la redirection : la scène allait
  dans la vraie fenêtre, effacée par la copie de `fboId`, resté noir. C'est aussi pourquoi le mode agent caché (toujours
  hors écran) donnait des captures noires pour Initial D 4 et 5. Pas une régression de 3.0.15 : la 20261103 l'a aussi.
- Correction : `pbufferBindDrawable` rend la fenêtre par `blitRedirectFramebuffer(0)` (inchangé quand le jeu dessine
  dans la fenêtre).
- Vérifié en mode agent caché (le même rendu hors écran) : Initial D 4 Export, 4 Japon et 5 Export, captures de
  1360x768 comme fenêtre visible (avant : luminosité 0,0 ; après : 9 à 244 selon la scène). Sans la correction, en
  fenêtre de 1024x768 et 640x480 avec `WIDTH`/`HEIGHT` à cette taille, Initial D 4 Export s'affiche (pas de hors
  écran) : réglage de secours possible sur les bornes. MinGW et MSVC. Pas essayé : un vrai écran en 1024x768 (pas de
  changement de mode d'écran ici), les bornes.

### Release 3.0.15 -7 du 12/11 (demande 193)
- Depuis `40b80ef` (fusion d'upstream 3.0.15), numéro 3.0.15 d'upstream. MinGW, 53 avertissements :
  `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261112-7-njz3-win32.zip`, 18 558 278 octets, SHA-256 du zip
  `e3aabe69413f6db98ebbbdf77fe50124e4e16c50c0a1b0bd45a9f2222f00b520`, de `linuxloader.exe`
  `bf6137f7d32b1c2e901cd7e4c69037913430b568ebba292f48d75797aefcf18f` ; mêmes 20 fichiers que la -6, seul
  `linuxloader.exe` change. Même code que le build `-mergetest` de la demande 192 (seul le nom change).
- Vérifié depuis le zip (mode agent caché) : `--version` « linuxloader-v3.0.15-ffbedition-20261112-7-njz3 » ; Race TV,
  60 s de partie avec `FFB_CONSTANT_GAIN = 50` et `FFB_DAMPER_GAIN = 200` : couple 0,1441 pour 0,2882 demandé, damper
  0,0926 ; Dead Heat 120 s à 59,97 i/s, captures comme la -6 (noires pendant le démarrage, puis l'attract). Pas
  essayé : le ressort et le sinus, un volant. Pas déployée sur les bornes, qui ont toujours la 20261103.

### Build de test de la fusion pour racecab1 (demande 192)
- Depuis `40b80ef` (fusion d'upstream 3.0.15, poussé). MinGW, 53 avertissements :
  `emulateurs/releases/linuxloader-v3.0.15-ffbedition-20261112-mergetest-njz3-win32.zip`, 18 558 280 octets, SHA-256
  du zip `4c55b4a56f2eaf3d13e1583a965559cf6929cf79c561c0bfe1fe9c9557086726`, de `linuxloader.exe`
  `aa7519e86e46037e7043a964762ab4a83e28884f7529a7c571cf79f7462ab97d` ; mêmes 20 fichiers que la -6, seul
  `linuxloader.exe` change. Numéro 3.0.15 (celui d'upstream), suffixe `-mergetest` : build de test, pas une release.
- Vérifié depuis le zip : `--version` « linuxloader-v3.0.15-ffbedition-20261112-mergetest-njz3 » ; Race TV en mode agent,
  60 s de partie : couple 0,1698 (celui des trames du jeu), damper 0,0463, comme la -6.
- Demandé à Image borne, sur racecab1 seulement et avec l'accord du propriétaire, en gardant la version actuelle :
  démarrage et attract de Race TV, Initial D 4 et 5 Export, Dead Heat (webcam), OutRun 2 ; une partie au volant ; les
  gains `FFB_CONSTANT_GAIN = 50` et `FFB_SPRING_GAIN = 0` ; le mode Chihiro d'OutRun 2 s'il est utilisé.
- Résultat d'Image borne (12/11, accord du propriétaire limité à l'attract) : build décompressé à part
  (`C:\Temp\ll-test\ll`), installation et racecab2 pas touchées, chaque jeu lancé comme `RunLinuxLoaderGame.cmd` (même
  `--write-dir`), version installée puis build de test, capture vers 85 s. Comparé à la version installée, qui est la
  20261103 (ni la -5 ni la -6 n'ont été posées sur les bornes) :
  - Race TV, Initial D 4 Export, Initial D 5 Export, OutRun 2 SP SDX : attract, 60 i/s des deux côtés, même son
    (FAudio 2 canaux, 48 kHz) ; OutRun 2 de la borne n'est pas la version Chihiro.
  - Dead Heat : attract, 44 à 58 i/s (installée) et 46 à 53 (test) ; la DV20 donne des images noires dans les deux
    (luminosité 0, salle ou webcam).
  - Journaux : rien de nouveau ; la même erreur GL `0502` de `predrawFilterShader` dans OutRun 2 des deux côtés ; le
    build de test ajoute « The game's program ended (exit code 0) ». Les deux versions préviennent que les ini du
    dossier d'écriture sont plus vieux que ceux du dossier du loader (pas lus).
  - explorer.exe relancé par Windows à l'Alt+F4 d'Initial D 5 avec la version installée, pas avec le build de test.
  - Pas essayé : une partie au volant, les gains du FFB.
  - Journaux et mosaïque des captures copiés par Image borne dans son scratchpad (`ll_test`) ; sur la borne,
    `C:\Racecab\_a_supprimer-20261112\Temp\ll-test`.

### Merge d'upstream 3.0.15 (demande 191)
- `upstream/main` de `87ffd44` (3.0.14) à `96334eb` (3.0.15, 5 commits) : `mmap64` (VF5 Terminal), sémaphores pour
  segaboot, Rambo (réticules, gris sur AMD / Intel, `glFinish` après les textures compressées sur Intel ARC), VF5
  (stage RUINS), GSEvo (réticules), HOD4 Special (films), horloge CPU de HOD4 au-dessus de 4,29 GHz, mode Chihiro
  d'OutRun 2, `EEPROM_PATH` enfin utilisé, `WIDTH` ou `HEIGHT` seul en `AUTO` calculé au format natif, retour aux
  appels EXT des framebuffers quand le pilote refuse les autres (NVIDIA 341.92, 9600GT, After Burner Climax), icône de
  la fenêtre sous Windows, `SDL_GL_SetSwapInterval(0)` avec le limiteur d'i/s, CI et scripts ; `libs/lib32ID.tar`
  (35 Mo) ajouté.
- Conflits, les deux côtés gardés :
  - `CMakeLists.txt` : nos sources de la fenêtre de réglages, avec le chemin d'upstream de l'icône
    (`src/loader/resources/icon.rc`) ; le nôtre, `src/icon.rc`, n'existait plus : nos exe n'avaient pas d'icône.
  - `config.c` : le `AUTO` d'un seul côté d'upstream, puis notre résolution interne (`AUTO` reste 0).
  - `configIni.c` : le nôtre (`iniOut`, `WRITE_DIR`...), avec les nouveaux commentaires d'upstream.
  - `ipcBridge.cpp` : nos sémaphores System V, et `semtimedop` d'upstream (succès immédiat).
  - `eeprom.c`, `baseBoard.c` : notre `writeDirFopen`, avec la vérification d'upstream ; `eepromSettings.c` :
    celui d'upstream (le fichier ouvert par `initEeprom`, plus `eeprom.bin` rouvert).
  - `libcBridge.cpp` (pas en conflit mais compilait mal) : le `mmap64` d'upstream (décalage 64 bits complet, même
    place des arguments sur la pile) à la place du nôtre, qui ignorait la moitié haute.
  - `glHooks.cpp` : notre fichier est en LF, la base et upstream en CRLF ; refusionné en LF, 5 vrais conflits : nos
    includes plus `windows.h` ; `glBindFramebufferEXT` garde notre redirection hors écran (Chihiro compris) ;
    `glProgramStringARB` : Initial D par ses patchs de shaders (nous), puis la copie terminée d'upstream pour Intel et
    Rambo ; `glGetUniformLocationARB` d'upstream (-1) ; `glVertex3d`, `glIsBuffer`, `glGetBufferParameteriv`, ajoutés
    des deux côtés, gardés une fois (les nôtres).
  - `blitStretching.c` : le nôtre (rendu hors écran, formats, cylindre), avec le retour aux appels EXT d'upstream
    (`fboBind`, `fboBlit`, `fboCreate` qui fait aussi notre tampon de profondeur et de stencil, `fboBindChecked`) ;
    `blitRedirectDefaultFramebuffer` d'upstream gardé pour le shim Linux `glStackAlign.c` (sans effet sous Windows,
    où le hors écran le fait) ; la première copie sautée aussi en mode Chihiro.
  - `sdlCalls.c` : nos tailles de fenêtre (`blitWindowedSize`) à la place du `windowedWidth` d'upstream.
- MinGW et MSVC compilent (icône compilée). Mode agent : Race TV (gains du FFB : couple à 50 %, 0,1647 pour 0,3293),
  Dead Heat avec la webcam, Initial D 4 et 5 Export fenêtre affichée, images comme la -6, 60 i/s. Pas essayé : la
  compilation Linux, OutRun 2 (Chihiro), Rambo, VF5, HOD4, After Burner Climax (pas sur ce PC), les bornes.

### Release 3.0.14 -6 du 10/11 (demande 190)
- Depuis `d49aebc` (la -5 et les gains par effet du FFB). MinGW, 54 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261110-6-njz3-win32.zip`, 18 440 316 octets, SHA-256 du zip
  `b473baf09660e8e2fdf7d3df0136e518148a5746c82d90f72ea60913470dec9a`, de `linuxloader.exe`
  `05991738adc730afbee40c9b6d860a4d455f4ede0a5331a2a7020dbe409e452f` ; mêmes 20 fichiers que la -5, seul
  `linuxloader.exe` change.
- Vérifié depuis le zip (mode agent caché) : `--version` « linuxloader-v3.0.14-ffbedition-20261110-6-njz3 » ; Race TV,
  60 s de partie avec `FFB_CONSTANT_GAIN = 50` et `FFB_DAMPER_GAIN = 200` : couple 0,0823 pour 0,1647 demandé, damper
  0,0926 (0,0463 à 100 %) ; Dead Heat 120 s à 60 i/s avec la webcam de ce PC, captures comme la -4 et la -5. Pas
  essayé : le ressort et le sinus, un volant, les bornes.

### Un gain par effet du FFB (demande 189)
- `[ForceFeedback]` : `FFB_CONSTANT_GAIN`, `FFB_SPRING_GAIN`, `FFB_DAMPER_GAIN`, `FFB_SINE_GAIN`, en pourcentage, 100 par
  défaut, 0 (ou négatif) coupe l'effet. Chacun multiplie la sortie de son effet après le gain `83`, le plafond `81` et
  `FFB_STRENGTH` (`boardEffects`, `forceFeedback.c`) ; le couple comprend les pages jouées par `FB` (les chocs
  d'OutRun) ; le gain du ressort multiplie sa raideur et sa saturation ; celui du damper vaut aussi pour la friction qui
  le remplace sur un volant sans damper. Les jeux qui imitent la même carte (Dead Heat, Gaelco) passent par là aussi.
  Au-delà de 100, chaque effet reste borné à la pleine échelle du volant. Lus au démarrage du jeu ; pas dans la fenêtre
  F10 ; écrits dans l'ini que le loader génère.
- Vérifié en mode agent, Race TV, une partie de 60 s : à 100 %, le pic du couple constant (0,2419) est celui des trames
  du jeu (couple `84` de 47, gain 83, plafond 64) ; avec `FFB_CONSTANT_GAIN = 50`, 0,1955 pour un couple de 0,3911,
  la moitié ; `FFB_DAMPER_GAIN = 200` : damper 0,0463 → 0,0926. Ni Race TV, ni Dead Heat, ni Initial D 4 Export n'ont
  envoyé de ressort ou de sinus pendant ces parties : ces deux gains ne sont pas vus en jeu. Pas essayé sur un volant.

### Release 3.0.14 -5 du 10/11 (demande 188)
- Depuis `3b589c1` (avertissements GL répétés limités, phrase sous la zone morte de la direction, traductions). MinGW,
  54 avertissements : `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261110-5-njz3-win32.zip`, 18 439 282 octets,
  SHA-256 du zip `02eddb9bf86df1a654a4a6539b68ba30109d71f0f7fb898b8e2c02b86a2b6eb0`, de `linuxloader.exe`
  `93ba6cd1206acd85a425a2d868f5bdf9d16131d6a6d1ee5461000c06e002ed95` ; mêmes 20 fichiers que la -4 (`ll-deps` identique,
  seuls `linuxloader.exe`, `lang/fr.po` et `lang/linuxloader.pot` changent).
- Vérifié depuis le zip (mode agent caché) : `--version` « linuxloader-v3.0.14-ffbedition-20261110-5-njz3 » ; Race TV
  40 s et Dead Heat 120 s (webcam de ce PC) à 60 i/s. Dead Heat reste presque noir ses 60 premières secondes, de la même
  façon avec la -4 (mêmes proportions de noir aux douze captures). Pas essayé : OutRun 2 SP SDX (pas sur ce PC), donc
  l'effet de la limite sur le ralentissement de la GTX 1080 ; la phrase à l'écran ; les bornes.

### Release 3.0.14 -4 du 10/11 (demande 185)
- Pull de `708d0fd` (demandes 181 à 183, faites sur l'autre PC : fin du jeu et plantage dans le journal, étapes du son,
  périphérique au-dessus de 48 kHz). Mêmes sources que la -3 de ce jour (`…-20261110-3-njz3-win32-msvc.zip`, MSVC, sur
  `E:\Arcade\emulateurs\dev\release`) ; celle-ci en MinGW, comme les releases des bornes, 54 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261110-4-njz3-win32.zip`, 18 439 051 octets, SHA-256 du zip
  `b7c293dde785ad3c975f68403ef72536f65f8fd726736f9bfcca2b163aa7359d`, de `linuxloader.exe`
  `ba0f16bd7eb90b1d1e7afb9c37237f206da1d84cbc2abb8bbed2e65847bb5ba1` ; mêmes fichiers que celle du 03/11 (`ll-deps` et
  `lang` identiques).
- Vérifié depuis le zip (mode agent caché, 40 s) : `--version` « linuxloader-v3.0.14-ffbedition-20261110-4-njz3 » ; Race
  TV (périphériques du son dans le journal, 48 kHz) et Dead Heat (webcam de ce PC) à 57-60 i/s, images non noires.
  Pas essayé : le chemin des plantages, un périphérique au-dessus de 48 kHz, les bornes.

### Le son au-dessus de 48 kHz (demande 183)
- Troisième journal d'antonioeves (release -2) : périphérique par défaut Realtek en 6 canaux à 192 000 Hz, mastering voice
  créée, puis 0xC0000005 avant la fin de `SEGAAPI_Init`. La réverbération de FAudio, sur les quatre emplacements d'effet,
  est refusée au-dessus de 48 000 Hz (`FAUDIOFX_REVERB_MAX_FRAMERATE`). Reproduit en forçant la mastering voice : 6 canaux
  à 96 et 192 kHz plantent, à 48 kHz le jeu démarre. Le rapport `CRASH:` ne sort pas pour ce plantage (ni chez lui, ni
  ici), seule la ligne du superviseur ; raison non cherchée.
- `3e7e9e4` (`libsegaapi.c`) : si le périphérique 0 dépasse 48 kHz, la mastering voice est créée à 48 kHz (une ligne le
  dit) ; FAudio ouvre son flux SDL à cette fréquence et SDL convertit. Essayé avec la fréquence du périphérique simulée à
  192 kHz (le jeu démarre), pas sur un vrai périphérique à 192 kHz. Contournement pour lui sans nouvelle version : format
  par défaut 24 bits, 48 000 Hz dans les propriétés de ses haut-parleurs.
- Release MSVC de zéro depuis `3e7e9e4` :
  `E:\Arcade\emulateurs\dev\release\linuxloader-v3.0.14-ffbedition-20261110-3-njz3-win32-msvc.zip`, 17 342 815 octets ;
  SHA-256 du zip `9fac455b4ecaffd16e356f1736eb6c774e8edf25453989aa4f55c8f5c4b27c2e`, de `linuxloader.exe`
  `a9c492ab16bf9b8b442075cb5a93ac130bf8d457317806e4eff182814cb3f356`. Depuis le zip : `--version` et vrai lancement de
  Hummer SBST jusqu'à `RESOLUTION`. Seul l'exe change par rapport à la -2.
- Windows loader Berstett prévenue (cet utilisateur n'y démarre pas non plus les jeux) : cause, correctif et contournement ;
  à vérifier de son côté, message remis mais lecture non confirmée.

### Second journal d'antonioeves, plus de messages (demande 182)
- Son second journal (build du 03/11, `LL_LOG=debug`, DEBUG_MSGS) : cette fois SBST, autre dossier, Fanatec détectée. Le
  jeu s'arrête après `Transferring control to main()`, sans autre ligne ; le premier journal (MDX) s'arrêtait au même
  stade. Sur le SBST de ce PC, mêmes symboles et bibliothèques manquants, et la ligne suivante est `[segaapi] init`.
- Piste non confirmée : le son. Le retour de `FAudio_CreateMasteringVoice` n'est pas vérifié, la voix nulle plante à la
  ligne suivante. Non reproduit : avec `SDL_AUDIO_DRIVER` sur un pilote inexistant, le jeu continue normalement. Autres
  différences non testables ici : son ELF est propre, pas le nôtre ; sa build du 03/11 est en MinGW.
- `4ccffb0` : `SEGAAPI_Init` écrit chaque étape sur stderr (FAudioCreate, périphériques audio, mastering voice) ; l'entrée
  dans le `main()` du jeu et son retour passent en avertissements, visibles au niveau par défaut.
- Release MSVC de zéro depuis `6c16223` plus ces deux fichiers, le contenu de ce commit :
  `E:\Arcade\emulateurs\dev\release\linuxloader-v3.0.14-ffbedition-20261110-2-njz3-win32-msvc.zip`, 17 342 912 octets ;
  SHA-256 du zip `2613b48c04d131c5f6d49245b772d598aad17adba9191658ac1045d80ecd5bcb`, de `linuxloader.exe`
  `802afc20ba513d955bf54043bc9373203e3de24865812f2c0822d6d8fd8e739e`. Depuis le zip : vrai lancement de Hummer SBST (les
  nouvelles lignes et la ligne de fin du superviseur dans `linuxloader.log`), 300 images en agent caché. Seul l'exe change
  par rapport à la release précédente du jour. Le plantage de l'utilisateur n'est pas reproduit ici.

### Hummer Extreme MDX chez un utilisateur, la fin du jeu dans le journal (demande 181)
- Son journal (release du 03/11) : jeu reconnu (SBTL, DVP-0083, ELF sans avertissement « not Clean »), puis plus rien
  après la bannière, avant `[segaapi] init`. D'après lui, une fenêtre qui se ferme tout de suite. La version MDX n'a
  jamais été essayée sous Windows ici (pas de copie sur ce PC ; windowsloader n'en parle pas).
- Écarté, sur SBST seulement : le correctif Windows `INT 80` (`bridgeGettid`), présent pour SBST et absent pour SBTL
  (SBST sans lui fait ses 600 images en agent caché) ; aucun appareil à retour de force avec son `FFB_DEVICE` (vrai
  lancement, mêmes lignes `FFB:` que lui, le jeu va jusqu'à `RESOLUTION` ; le mode agent caché ne passe pas par ce
  code). Sa Fanatec n'était pas détectée pendant ce lancement.
- `mainW.cpp` (`36fd28f`) : le superviseur écrit comment finit le programme du jeu, à tout niveau de journal (code de
  sortie, et sa signification pour une exception ou une erreur Windows). Une exception que rien ne traite est décrite
  avant la fin du processus (`SetUnhandledExceptionFilter`) : type, adresse lue, écrite ou exécutée, module Windows et
  décalage (sinon le code du jeu), fil, registres, 12 adresses de code sur la pile ; écrit directement sur le handle
  d'erreur, le fil fautif pouvant détenir les verrous du runtime C.
- Essais par le superviseur, arrêtés juste avant le jeu (code de test retiré ensuite) : écriture invalide, exécution à
  une adresse nulle, division par zéro, sorties 3 et 0. Un vrai débordement de pile ne laisse plus de pile pour le
  rapport : seule la ligne du superviseur reste, en « access violation ».
- Release MSVC de zéro depuis `36fd28f`, la première de linuxloader du 10/11 :
  `E:\Arcade\emulateurs\dev\release\linuxloader-v3.0.14-ffbedition-20261110-njz3-win32-msvc.zip`, 17 342 460 octets ;
  SHA-256 du zip `ad4256241dc1c60c3de9694bfe8bda9b6d07bcbaf9a3059c076f159fd5f9a34b`, de `linuxloader.exe`
  `79f4f3213a0803b863ba36ae9bd951f03d07b7f037278e7bf3212e6e8aad85ed`. Depuis le zip extrait : `--version` → « Build:
  linuxloader-v3.0.14-ffbedition-20261110-njz3 FFB Edition » ; Hummer SBST en agent caché : 600 images, pièce → 1 crédit,
  33,2 ms par image. Image borne non prévenue (release pour cet utilisateur).

### Release 3.0.14 du 03/11 (demande 180)
- `3ee5c83` poussé (demandes 178 et 179). Release MinGW, première du jour donc sans suffixe, 54 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261103-njz3-win32.zip`, 18 436 895 octets, SHA-256 du zip
  `708011000ab61799d27c54b7b0a950a6bc2eda0be7b5bb2ae4d6a65554f69c39`, de `linuxloader.exe`
  `1a4ef5f4109042e11545103074115977ef710bb2dd368b942b53d38bbef199a1` ; mêmes fichiers que la -4 (`ll-deps` et `lang`
  identiques). Par rapport à elle : la caméra muette 3 s revient à sa prochaine image.
- Vérifié depuis le zip : `--version` « linuxloader-v3.0.14-ffbedition-20261103-njz3 » ; Maximum Heat 3D joué jusqu'à
  la course et Dead Heat 100 s d'attract avec la webcam de ce PC, ses images tout du long (2 491 à 150 s), en 2D. Le
  silence de la borne n'a pas pu être provoqué ici.
- Avant (Image borne, -4 sur racecab1 seule, accord du propriétaire, -3 gardée) : Dead Heat et Maximum Heat 3D montrent
  l'image de la DV20 (NV12 640x480 30 i/s, luminosité 133 / 255), l'écran de prise de vue de Maximum Heat 3D avec le
  plafond ; le silence de 103 s ne s'est pas reproduit. Les deux webcams seules, sans jeu (MediaCapture, une photo
  1280x720 toutes les 30 s pendant 2,5 min) : vivantes tout du long ; quelques photos aux couleurs cassées (chroma
  décalée, une sur racecab1, deux sur racecab2), de la caméra ou de son pilote (`linktest-logs\camera-light`).
- Crédits effacés par Image borne avec `lindbergh_credits.py --set 0` (accord du propriétaire, anciens fichiers dans
  `C:\Racecab\_sauvegardes\linuxloader-credits-avant-20261103`) : dossiers link et solo, modèles de l'image, sur les
  deux bornes et dans le dépôt de l'image. Initial D 4 Export et 5 Export en link sur les deux bornes : attract 95 s,
  « CREDIT(S) 0 », aucune partie commencée seule (`linktest-logs\credits-vides`).
- Déployée par Image borne sur les deux bornes (accord du propriétaire ; -4 et -3 gardées dans `C:\Racecab\_sauvegardes`).
  Caméra, salle éclairée, solo, `LL_LOG=info` : Dead Heat et Maximum Heat 3D montrent l'image de la DV20 sur les deux
  bornes (luminosité 141 sur racecab1, 114 à 116 sur racecab2 ; « CAMERA LIVE » de Dead Heat, écran de prise de vue de
  Maximum Heat 3D tout son compte à rebours). Aucun silence de 3 s en quatre parties : celui de la -3 (109,9 s) ne
  s'est pas reproduit (`linktest-logs\camera-light`, `*-camdh5-*`, `*-cammh5-*`).

### Les crédits d'Initial D 4 / 5 Export, et la caméra de Maximum Heat 3D (demandes 178 et 179)
- **Crédits** : dans le `sram.bin` d'`id4-exp-rev-d` et `id5-exp-20`, un enregistrement de 0x60 octets en `0x4000` :
  octet `0x0C` les crédits, `0x20` le compteur des pièces ; CRC32 sans XOR final de `0x4004..0x405F` en `0x4000`
  (petit-boutiste) ; quatre copies identiques (`0x4000`, `0x4080`, `0x3FF00`, `0x3FF60`). L'enregistrement « Credit »
  d'`eeprom.bin` n'est que le réglage des pièces, le même partout. À partir de 2 crédits ces jeux ouvrent seuls la
  question de la licence : d'où les parties commencées seules (modèle de cab1 d'Initial D 5 : 5 crédits). La licence
  « AAAAAA » est la carte émulée (`InidCrd000.crd`), lue quand le jeu la demande. Outil
  `linktest-logs\tools\lindbergh_credits.py` : lecture, ou `--set N` (les quatre copies et leur CRC, relu ensuite ;
  rien d'écrit si un CRC est faux, si les copies diffèrent ou si le fichier n'est pas de ces jeux). Essayé sur une copie
  du modèle de cab1 : 20 octets changés, Initial D 5 démarre sur son attract, « CREDIT(S) 0 ». Image borne les efface sur
  les bornes (dossiers link, modèles, solo), accord du propriétaire.
- **Caméra, la lumière allumée** (Image borne, racecab1 seule, release -3) : Dead Heat montre à « CAMERA LIVE »
  l'image de la DV20 (l'intérieur de la borne) : le noir du 01/11 était la salle éteinte. Maximum Heat 3D : la caméra
  donne ses images dès 6,4 s, puis à 109,9 s « gives no more pictures, the emulated one from now on », à peu près à
  l'arrivée de l'écran de prise de vue : cadre noir (`linktest-logs\camera-light`). Le loader passait à l'image fixe
  pour le reste de la partie dès 3 s sans image. Maintenant (`cameraSource.cpp`) : 3 s sans image, l'image fixe le temps
  du silence (« gives no picture for 3 s, the emulated one until it gives them again »), la caméra dès sa prochaine
  image (« gives its pictures again, after N ms without ») ; seules l'absence d'image dans les 10 s du départ ou la fin
  de la lecture laissent l'image fixe pour de bon. Ici, Maximum Heat 3D joué jusqu'à la course avec la webcam du PC :
  pas de silence, pas de changement ; la cause du silence sur la borne n'est pas connue (la durée dira s'il revient).
  MinGW et MSVC compilent.

### Les séquences VS de Race TV, Initial D 4 Export et Initial D 5 Export (demande 176)
- Image borne (demande 175) : sur les bornes, aucun des trois n'a atteint de course commune depuis le 31/10, les menus
  à minuterie allant plus vite que les commandes à distance ; il demandait la séquence exacte de chaque VS pour l'envoyer
  d'un bloc par vjoyd.
- Ici, deux copies reliées (`LOCAL_LINK_ADDRESS` 127.0.0.2 / .3), release 20261101-4, réglages link des bornes
  (`scratchpad\link\cab1`, `cab2`), pilotées ensemble image par image : `duo.py` (serveur TCP 47100, les deux copies
  avancent ensemble pour que le link ne gèle pas, captures côte à côte) et `duoc.py` (scratchpad). Captures et
  journaux de commandes dans `linktest-logs\vs-sequences`.
- **Race TV** : cab1 Start → SELECT MODE (10 s) ; volant à gauche (MULTI-PLAYER), accélérateur → « WAITING FOR
  CHALLENGERS… » sur les deux, 10 s pour entrer, « JOIN NOW! » chez cab2 ; cab2 Start → « ENTRIES 2/2 », « 2PLAYERS
  GAME! » ; voiture, pilote et vote de la course se valident seuls à la fin de leur minuterie ; course à deux, 1P et 2P.
- **Initial D 4 Export** : ses menus ne suivent pas le volant (il arrive au jeu, 0 à 1023, le retour de force répond)
  mais les entrées Up / Down du loader ; Start = OK. Deux crédits ouvrent seuls la question de la licence ; puis Start
  ×7 (sans licence, infos, « Do not Issue », marque, modèle, couleur, boîte AT) jusqu'à MODE DE JEU, Down ×2
  (In-store Battle), Start : « Found a opponent. » sur les deux, cab2 choisit la course, bataille PLAYER1 / PLAYER2
  (écart −15 m / +15 m). Un Start de trop au menu du mode choisit Legend of the Streets.
- **Initial D 5 Export** (écrans japonais) : mêmes commandes ; deux crédits, Start (持っていない), la licence émulée
  « AAAAAA » est lue quand même (« アクセス中 », « オフラインプレイ »), Start ×4 (marque, modèle, couleur, boîte),
  ゲームモード, Down ×2 (店内対戦), Start : « 挑戦者現る! », AAAAAA VS AAAAAA, cab1 choisit la course, course
  (ADVANTAGE −9,0 m / +8,9 m). Avec le modèle de cab1, la copie 1 commence une partie seule dès le démarrage (licence
  lue, au choix de la marque 30 s après) : cause pas cherchée.
- **Sur les bornes** (Image borne, 03/11 de 11:15 à 11:48, release 20261101-3 de l'image, lanceur
  `RunLinuxLoaderLinkGame.cmd`, BFF arrêté, à distance) : les trois en course commune avec ces séquences.
  - Race TV : comme décrit, crédits déjà là (7 et 4) ; sans le volant à gauche, chaque borne court seule (Championship).
  - Initial D 4 Export : les deux bornes commencent seules (crédits des modèles) et suivent leurs menus aux minuteries ;
    Down, Down, Start envoyés dès MODE DE JEU (vjoyd n'avait pas Haut / Bas, ajoutés par Image borne). Bornes à 7 s
    d'écart au menu du VS, appariées quand même ; ici cab1 choisit la course. Course côte à côte, ADVANTAGE +0,0 m.
  - Initial D 5 Export : cab1 commence encore seule (licence AAAAAA) ; cab2 deux pièces et Start ; sur chacune, dès la
    liste des marques, Start ×4, Down, Down, Start ; « 対戦相手を検索中 » puis « 挑戦者現る! », cab2 choisit la course,
    départ des deux.
  - Journaux et photos : `linktest-logs\sega-racetv-vs`, `id4exp-vs`, `id5exp-vs`.
- Pas mesuré : combien de temps une borne attend l'autre au menu du VS d'Initial D (ici choisi dans la même seconde).
- En mode agent caché (`--agent`), les captures d'Initial D 4 et 5 sont noires, même d'une copie seule ; avec
  `--agent-show` elles sont justes (`DUO_SHOW=1` pour `duo.py`). Les « captures noires » d'Initial D 5 et 4 japonais
  des essais précédents viennent sans doute de là.

### La caméra noire sur les bornes, et la release 3.0.14 -4 du 01/11 (demande 171)
- Image borne (release -3 déployée sur les deux bornes avec l'accord du propriétaire, -2 gardée dans
  `C:\Racecab\_sauvegardes\linuxloader-20261101-2-avant-20261101-3`) : Maximum Heat 3D net en 2D partout et toujours
  relié (marqueurs P1 / P2) ; la caméra « DV20 USB CAMERA » s'ouvre (« 640x480 for the game's 640x480 », « gives its
  pictures », plus rien ensuite) mais l'écran de prise de vue de Maximum Heat 3D, ses portraits et le « CAMERA LIVE »
  de Dead Heat sont noirs, sur les deux bornes (`linktest-logs\maxheat3d-link-3`, `deadheat-camera`). Essai à 20:25,
  salle probablement sombre ; la même webcam donnait une image à Daytona 3 sous windowsloader le 31/10.
- Pas de quoi trancher depuis ces logs : `cameraSource.cpp` dit maintenant (`689b8a1`) :
  - les types d'image de la caméra (`LL_LOG=info`), et en avertissement celui lu (« read as MJPG 640x480 30.0 fps ») ;
  - la luminosité de ses images telles qu'elles arrivent, avant le YUYV du jeu (moyenne et maximum de R, G, B), en
    avertissement à la première image, 5 s après, puis chaque minute : un maximum à 0 dit des images noires, une
    moyenne basse avec un maximum plus haut une salle sombre ;
  - `LL_CAMERA_BMP=<fichier>` : une de ses images enregistrée là, 5 s après la première (BMP 32 bits).
- Release MinGW, 54 avertissements : `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261101-4-njz3-win32.zip`,
  18 437 135 octets, SHA-256 du zip `6029b2657cbcbaa909ece7ab64e68f437e0ca488302509eeace7f0f5dd52c1bd`, de
  `linuxloader.exe` `7e16db17f99f024dd4a4ecd79c0ad3c30fd3a16b20e81a4923bfce114c89e913` ; mêmes fichiers que la -3
  (`ll-deps` et `lang` identiques). Vérifié depuis le zip : `--version` « …-20261101-4-njz3 » ; Maximum Heat 3D,
  `CAMERA = AUTO` : la webcam de ce PC « read as NV12 640x480 30.0 fps », luminosité 109 / 255, BMP juste.

### Release 3.0.14 -3 du 01/11 (demande 170)
- `2714677` poussé (demande 169 : Maximum Heat 3D en 2D, caméra de Dead Heat et Maximum Heat 3D). Release MinGW, 54
  avertissements : `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261101-3-njz3-win32.zip`, 18 430 410 octets,
  SHA-256 du zip `69eab41f8ad89071fc3e4bf7639d8dc17b4cc31dbccd3879cfb7b9b4d1236e43`, de `linuxloader.exe`
  `f6ca59d5f09a6b19f6730a83472b6b9157991b0c8b7f0c1c6ae6f7772f51320e` ; mêmes fichiers que la -2 (`ll-deps`
  identiques, mieux compressés). Par rapport à elle : le 2D de Maximum Heat 3D et la caméra.
- Vérifié depuis le zip : `--version` « linuxloader-v3.0.14-ffbedition-20261101-3-njz3 » ; Maximum Heat 3D,
  `CAMERA = PICTURE` et l'image de test : « drawn in 2D », image nette, l'image de test à l'écran de prise de vue
  (156 images données) et en portrait P1 en course ; Dead Heat, `CAMERA = AUTO` : la webcam de ce PC à « CAMERA
  LIVE », trois fois en 200 s d'attract.
- **R-Tuned relié sur les bornes** (Image borne, release -2) : au premier essai chaque borne courait seule. Les
  `sram.bin` lus, ceux des dossiers d'écriture `Saves\linuxloader_link_cabN\r-tuned`, disaient LINK ID 1 et 1 borne
  sur les deux (`0xc011` / `0xc019`) ; les modèles de `saves\r-tuned` étaient justes (1 / 2 et 2 / 2, CRC valides).
  Les fichiers lus dataient d'une partie du 31/10 à 22:02 : `--seed-dir` ne remplace jamais un fichier déjà là.
  Avec l'accord du propriétaire, anciens fichiers gardés (`C:\Racecab\_sauvegardes\rtuned-sram-avant-20261101`),
  modèles recopiés par-dessus : une course commune à Hong Kong, P1 et P2 au classement sur les deux écrans, l'une dans
  l'aspiration de l'autre (`linktest-logs\rtuned-link2`). Les sept jeux essayés en link par Image borne courent
  ensemble.

### Maximum Heat 3D en 2D, et la caméra de Dead Heat et Maximum Heat 3D (demande 169)
- Demandes du propriétaire (Image borne) : l'image de Maximum Heat 3D est illisible sur les bornes (rayée, doublée),
  et les portraits des joueurs de Dead Heat et Maximum Heat 3D sont noirs. Les deux jeux recopiés du partage de
  racecab1 (`games\deadheat` 2,5 Go, `games\maxheat3d` 3 Go). Image borne : Maximum Heat 3D relié sur les bornes
  (« P2 » / « P1 » vus en course), son menu de test n'a aucun réglage 3D/2D.
- **Maximum Heat 3D en 2D** : `data/csv/monitor_3d.csv` (`USE_3D TRUE`, `TYPE LINE_BY_LINE`) le dessine pour l'écran
  3D de sa borne, chaque œil une ligne sur deux. `[Game.maxheat3d] STEREO_3D` (case « Stereoscopic 3D » de la page
  du jeu, décochée par défaut) : sans elle, `clMonitor3D::Use3D` répond non (`maximumHeat3dFlat`, `patch.c`) et le
  jeu dessine en 2D. Vérifié : attract net sans elle, rayé et doublé avec.
- **La caméra** : les deux jeux lisent une webcam UVC par V4L2 avec le code `nmUVCCamera` de Namco (`/dev/video0`
  O_RDWR | O_NONBLOCK ; QUERYCAP, CROPCAP, S_CROP, S_FMT 640x480 YUYV, REQBUFS d'au moins 2, QUERYBUF + mmap, QBUF,
  STREAMON, puis DQBUF / QBUF à chaque image, EAGAIN sans image). Le loader coupait `USE_CAMERA_DEVICE`
  (`deadHeatIo.c`). Fait, Windows seulement :
  - `v4l2Camera.c` : le périphérique (descripteur `0x7D000000`), branché dans `sharedOpen`, `sharedIoctl`,
    `sharedClose`, `bridgeMmap` / `bridgeMunmap`. Les tampons font une page de plus qu'une image : `nmUVCCamera`
    refuse un tampon de 0x96000 octets ou moins (ce que `DH_CAMERAFIX` de dh_emu contournait).
  - `cameraSource.cpp` : les images, comme la caméra de Daytona 3 de windowsloader (sa description, pas son code) :
    `[Game.<nom>] CAMERA` = AUTO (défaut, la première caméra du PC), PICTURE (toujours l'image fixe), OFF (pas de
    caméra, comme avant) ou le nom exact d'une caméra ; `CAMERA_PICTURE` = un JPG ou PNG (WIC, mis à 640x480, Fant ;
    sans lui, du noir). La webcam par Media Foundation (chargé à la demande), son format natif 640x480 s'il existe,
    en RGB32 converti en YUYV. Une caméra absente, qui ne s'ouvre pas, ne donne rien en 10 s au départ ou plus rien
    pendant 3 s : l'image fixe, pour la suite. Messages « camera: … » en avertissements (le lanceur des bornes les
    garde).
  - `USE_CAMERA_DEVICE` mis à 1 pour ces deux jeux, sauf `CAMERA = OFF`. Les clés `CAMERA` / `CAMERA_PICTURE` sont des
    textes : dans le fichier de réglages seulement, pas sur la page du jeu.
- Vérifié ici (build MinGW, mode agent) :
  - Maximum Heat 3D, `CAMERA = PICTURE` et une image de test : l'écran de prise de vue la montre (155 images
    données), puis elle sert de portrait P1 en course.
  - Dead Heat, `CAMERA = AUTO` : la webcam de ce PC (« Integrated Webcam », 640x480 natif), « CAMERA LIVE » de
    l'attract avec son image, couleurs et sens justes.
  - Pas essayé : les webcams des bornes, le link avec la caméra, une caméra débranchée en cours de partie. MSVC
    compile ; Linux inchangé (caméra coupée comme avant).

### Release 3.0.14 -2 du 01/11 (demande 168)
- `1e97a9f` poussé (3DX+ : deux clés HASP sur le bus USB, traces des clés en avertissements ; voir la demande 167
  pour la cause). Release MinGW, 53 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261101-2-njz3-win32.zip`, 19 055 036 octets, SHA-256 du zip
  `f7f2950f4bfa4f485adf9d4e4ec067c5a26461dadeb412ea5b104910194a5594`, de `linuxloader.exe`
  `626d857d71e6acbf43cb117635b746d1445d9fed89e37a5b98766a0d483ac06c` ; mêmes fichiers que celle du matin
  (`ll-deps` identiques). Par rapport à elle : le correctif des clés de 3DX+.
- Vérifié depuis le zip : `--version` « linuxloader-v3.0.14-ffbedition-20261101-2-njz3 » ; 3DX+ à deux copies
  reliées, 150 s d'attract, `clHasp2 status 0` et « HASP error sent to the link: no » sur les deux ; Nirin à deux
  copies, bataille engagée (`member 1100`). `games\mt3dx` recopié du partage de racecab1 (5,7 Go) pour ces essais.
- Déployée par Image borne sur les deux bornes (accord du propriétaire, celle du matin sauvegardée). 3DX+ relié par
  le lanceur de l'image, 3 min 30 d'attract : **plus de cadre « USB DONGLE ERROR »** (contrôlé à 60, 120, 180 et 190 s sur racecab2, 60 et 120 s sur racecab1),
  « 2 Cars in linked play » sur les deux, logs « clHasp2 status 0 » et « HASP error sent to the link: no » sur les
  deux, sans autre ligne de clé ; `%TEMP%\linuxloader-usb-devices.txt` à 301 octets (`linktest-logs\mt3dx-image3`).

### Release 3.0.14 du 01/11 (demande 167)
- `0ffc628` poussé (Nirin : `-netuse`, traces de la bataille). Release MinGW, première du jour donc sans suffixe,
  53 avertissements : `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261101-njz3-win32.zip`, 19 053 721 octets,
  SHA-256 du zip `920357ae2e87afa4d1465bad3fceb8c16d8af4a938f28bfc706b33ca2bd619e0`, de `linuxloader.exe`
  `126be5c98cc1a1e03112f5b622a4ef623edeefd756a09c3cc9b7bdaf1aee534f` ; mêmes fichiers que la -6 (`ll-deps`
  identiques). Par rapport à la -6 : le link de Nirin et ses traces.
- Vérifié depuis le zip : `--version` « linuxloader-v3.0.14-ffbedition-20261101-njz3 » ; Nirin à deux copies, challenger
  en pleine course : « New Challenger! », sélection de course commune, course à 4 (3/4 avec « 1P » chez le challenger).
  Les autres jeux de la -6 (Maximum Tune, OutRun 2…) ne sont plus sur ce disque (demande 166) : pas refaits, le
  reste du code est celui de la -6.
- Installée par Image borne sur les deux bornes (accord du propriétaire, -5 sauvegardée), 3DX+ ajouté à son link
  (`RunLinuxLoaderLinkGame.cmd`, graines `tmp\data\etc\testmode.lua`). Essai de l'image (`linktest-logs\mt3dx-image`) :
  adresses et « 2 Cars in linked play » sur les deux, S/N sur les deux, mais le cadre « USB DONGLE ERROR » sur racecab2
  seul. Fichier `%TEMP%\linuxloader-usb-devices.txt` complet sur les deux (vérifié par Image borne) ; relancé, le cadre
  passe sur racecab1 : il vient et va, sur l'une ou l'autre (`linktest-logs\mt3dx-image2`).
- Cause, reproduite ici (3DX+ recopié du partage de racecab1, deux copies reliées, build MinGW) : vers 60 s d'écran
  titre, `clHasp2` passe à `status -100 handle -1`, la copie envoie « erreur de clé » au link
  (`clNet::setHaspError`), l'autre l'affiche aussi (`clCoinDispThread`, bit 4). `clSeqTitleThread::run`, en link
  (`clWorkSpace::getEvPlay`), recompte toutes les 32 images les clés de `/proc/bus/usb/devices`
  (`clHasp::getCount`, ses lignes « Product=HASP ») et ferme `clHasp2` s'il y en a moins de deux : la borne en a deux
  (`clHasp`, `clHasp2`), le fichier n'en listait qu'une.
- Correctif (pas commité) : `filesystemShared.c` liste deux clés ; le fichier est réécrit une fois par exécution, avant
  sa première lecture, par un fichier du processus renommé dessus (`MoveFileExA`), lu tel quel si une autre copie
  empêche le renommage. `patch.c` : `mt3HaspTraceInstall`, l'état des clés (`clHasp2::operator bool`) et l'erreur
  envoyée au link, en avertissements à chaque changement (le lanceur de l'image ne garde que ceux-là). Vérifié : deux
  copies reliées 150 s, `clHasp2 status 0` de bout en bout, « HASP error sent to the link: no », pas de cadre.
- Le build MSVC Debug plante, lui, au démarrage du link de 3DX+ (deux copies, après `doStartUdp`), avec ces
  changements (pas essayé sans) ; les releases sont MinGW, pas étudié.

### Nirin en link (demande 165)
- Le réseau de Nirin ne démarrait jamais : `main` ne met `0x89256c8` à 1 que si un argument contient « netuse »
  (options `-full`, `-window`, `netuse`, `-nolog`, `-nodongle`, `-testdrive`) ; sans lui, pas de `clNetwork`
  (`0x892571c`), pas de `clBattle::create` (`clSeqControl`), et `clSeqMainThread::initSeq` n'appelle
  `clNetwork::reset(PCB_ID - 1, …, IS_BATTLE)` que pour ceux-là. La borne lance `exec ./a.elf -netuse` (`exec/init`),
  le loader `exec/a.elf` sans argument. `mainW.cpp` : Nirin lancé sans argument reçoit `-netuse`.
- Ici à deux copies (`LOCAL_LINK_ADDRESS`, `IP_CAB1` à 4 = 127.0.0.2 à .5, `save0/testmode/testmode_game.lua` PCB_ID
  1 / 2, IS_BATTLE) : « Network Checking » « PCB ID 1 : 127.0.0.2 : MINE », « PCB ID 2 : 127.0.0.3 : LINK » ; paquets
  de 480 et 8 octets vers le port UDP 10001 de chaque adresse, reçus des deux copies ; attract normal.
- Premier essai, rien d'engagé : une copie reste sur « Accept challengers? », l'autre affiche « Rival Entering! » puis
  chacune court seule. `./build/log.txt` (option `-nolog`) n'est écrit que par les builds debug et release du jeu, pas
  par celui des bornes (« master ») : le loader trace la bataille lui-même. `nirinBattleUpdate` (`patch.c`, après
  `clBattle::update` à `0x080DD510`) écrit à chaque changement le mot d'état de chaque borne (`+0x2C` pour soi, `+0x56C +
  0x10 * n` pour les autres : n° de borne bits 0-1, entrée 2-4, challenger 5, scène 6-10, maître 12, accepte 13), la
  course de chacune (`+0x550`), les membres de la bataille, la connexion de chaque emplacement de `clNetwork` et les
  drapeaux d'incursion de `clWorkSpace`. Le challenger compte 2 s les bornes qui acceptent
  (`clSeqIncursionSelectThread::waitBattle`) avant d'abandonner.
- Les traces : **les deux copies étaient la borne 0** (`me 0`), chacune écrasait l'état de l'autre. Les fichiers de
  `save0/testmode` portent une somme de contrôle binaire, 2 octets en tête et en fin (`GenerateCheckSum` : somme 16 bits
  des octets signés entre les deux, petit-boutiste), en plus de `CHECK_SUM` (somme des valeurs). Ma graine `PCB_ID = 2`
  gardait celle de `PCB_ID = 1` (`11 1c` au lieu de `13 1c`) : `clTestModeManager::dataLoad` la refusait et réécrivait
  les valeurs d'usine. Rien à corriger dans le loader : sur les bornes, PCB_ID se règle au menu de test, qui écrit la
  bonne somme. Un réglage à la main doit recalculer ces 2 octets.
- Graine corrigée, copie 2 mettant ses pièces 3 200 images après la copie 1 (en pleine course) : **bataille engagée**.
  Copie 2 « Challenge rivals? Versus play available », YES, « Player 1 / You, Please wait » ; copie 1 « New
  Challenger! » ; sélection de course commune (You / 2P, 2nd Metropolitan Belt Line), course à 4 (les deux joueurs et
  deux COM, 1/4 avec « 1P » chez la copie 2, « 2P » chez la copie 1). Traces : `member 1100`, maître la borne 1
  (`1208`), même course (`course 2 2`), scènes qui avancent ensemble. Script `try_nrnbattle.py` (scratchpad).
- Pour les bornes : `-netuse` (ce correctif), `PCB_ID` 1 et 2 et `IS_BATTLE` au menu de test, `[Network]`
  `IP_CAB1` / `IP_CAB2` (les adresses que `nirinGetIPString` rend au jeu).
- **Relié sur les bornes** (Image borne, release 20261101-2, dossiers d'écriture `linuxloader_link_cab1/2`,
  `LL_LOG=info`) : menu de test PCB ID 1 / 2, OPERATION TYPE MULTI ; racecab1 court (« Challenger wanted! »),
  racecab2 « Challenge rivals? » YES, sélection de course commune (You / 2P, 1P / You), même course à 4 (2 joueurs, 2
  COM), le marqueur 1P sur la moto de racecab1 chez racecab2. Traces `me 0` / `me 1`, `member 1100`
  (`linktest-logs\nir2`). Rien d'anormal ; avec `LL_LOG=info` les logs font 33 à 41 Mo (traces de `sendto` /
  `recvfrom` à chaque paquet) : à ne pas garder en service. Image borne l'ajoute au lanceur de link de l'image.

### Release 3.0.14 -6 du 31/10 (demande 163)
- `adbf179` poussé (demande 162 : la clé HASP de 3DX+ par `/proc/bus/usb/devices`, les traces des Maximum Tune et de
  leurs pédales de menu). Release MinGW, `RELEASE_SUFFIX` « -6 », 53 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261031-6-njz3-win32.zip`, 19 053 317 octets, SHA-256 du zip
  `8be3cd09ad72e322d3997b11baa3ddd7ed53fe90358b92433a94e7017a7b9cc0`, de `linuxloader.exe`
  `833015150f8cc5702dc75637ff724a7c51b3f55dd61bef6631f64dfb8eaef35f` ; mêmes fichiers que la -5 (`ll-deps` identiques).
  Même code que le build de test linktest7. Par rapport à la -5 : la clé HASP de 3DX+ (plus de « USB DONGLE ERROR »,
  S/N sur le titre), les traces du jeu et des pédales de menu dans le log (Maximum Tune 3 et 3DX+).
- Vérifié depuis le zip : `--version` « …-20261031-6-njz3 » ; Maximum Tune 3 à deux copies (« LINK COUNT 2 », HASP) ;
  3DX+ à deux copies, duel jusqu'à la rampe de départ ; OutRun 2 en mode agent avec un dossier d'écriture : 60 FPS.
  Image borne prévenue.
- Essai d'Image borne avec linktest7 (même code que la -6, `linktest-logs\mt3dx7`) : **3DX+ relié en duel sur les
  bornes.** cab1 « Accepting VS », cab2 « Buy in race and challenge » YES, « Select a course » 1P / 2P, Nagoya Speed
  Ring, départ et course ensemble (1/2 et 2/2, chacun voit la GT-R de l'autre). Plus de cadre « USB DONGLE ERROR ».
  L'écran du duel qui « se fermait seul » venait de ses appuis : les traces des pédales ont montré l'écran de
  transmission validé par son compte à rebours, puis l'appui suivant tombé sur l'écran du duel (« Refusing ») ; sa
  direction à distance arrivait aussi après les 10 s. Fait en une seule commande vJoy, le duel passe. Le Start de
  Maximum Tune 3 : même chose (Start lance la partie, l'accélérateur valide les menus).

### Maximum Tune 3DX+ en link, et la release 3.0.14 -5 (demande 161)
- Essais d'Image borne (journal de la demande 157) : 3DX+ prend bien l'adresse de chaque PC, mais les deux bornes se
  disent ID:1. Son exécutable (copie de racecab1 dans `games\mt3dx`, sans `_teknoparrot_off`) lit
  `/tmp/data/etc/testmode.lua`, `bookkeeping.lua` et `cardbackup.lua` (Maximum Tune 3 : `/tmp/data/…`) : le
  `testmode.lua` posé dans `tmp\data` n'était lu que par le loader, le jeu gardait ses valeurs par défaut.
  `maximumTuneLinked` lit `tmp\data\etc\testmode.lua` pour 3DX+. Ses clés diffèrent un peu de celles de Maximum
  Tune 3 (`NormalWinsAndRemains`, `CoinChute`, `NormalFreePlay`, `ScreenColorLevel`) : ses réglages pour les bornes sont à
  refaire à partir du fichier qu'il écrit lui-même.
- Pull de `dev/ffbedition` (demandes 159 et 160 d'une autre session, en avance rapide) ; `build-msvc` à reconfigurer
  (nouveau `src/loader/log/logFile.c`).
- `2d7b304` poussé. Release MinGW, `RELEASE_SUFFIX` « -5 », 53 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261031-5-njz3-win32.zip`, 19 052 524 octets, SHA-256 du zip
  `5ad9268d2de331a832509a3a70b1f3c3aedad3c16a0df16b0f8f5b90c540f972`, de `linuxloader.exe`
  `b51a8fd9b4e1420e6b79c346d424d1acabdd66062b3fd4df0cbd9cf6d9acb8c8` ; mêmes fichiers que la -4. Par rapport à la -4 :
  le link de Dead Heat Riders et de Maximum Tune 3 (157, relié sur les bornes), les voyants d'OutRun 2 et le fichier
  journal (159, 160), le correctif 3DX+.
- Vérifié depuis le zip : `--version` « …-20261031-5-njz3 », Maximum Tune 3 à deux copies : « 2 Cars in linked play »
  sur les deux (50 FPS à deux). 3DX+ pas encore essayé (copie en cours).
- 3DX+ à deux copies ici (build `build-msvc`, `tmp/data/etc/testmode.lua` écrit avec ses clés : PcbId 0 / 1,
  TotalMachine 1) : la seconde copie se dit d'abord maître (« マスター 4 -> 1 », son PCB ID lu) puis prend la première
  (« マスター 1 -> 0 ») ; sessions TCP établies dans les deux sens, pas d'écran « Could not read Ghost Battle data »,
  attract « 1P 2P available » sur les deux ; 2 pièces et Start : « Select brand » sur les deux. Les coupures « receive
  error 104 » viennent de la fin de l'essai (la première copie quitte). 3DX+ n'écrit `testmode.lua` qu'en sortant du
  menu de test (au premier lancement : `bookkeeping.lua` et `cardbackup.lua` seulement). Ses traces « [net] LINK
  COUNT » ne passent pas par syslog (rien dans les logs). Réglages des bornes refaits dans
  `linktest-logs\seeds-namco\cabN\mt3dx\tmp\data\etc\testmode.lua` ; course reliée pas essayée (menus à parcourir).
- Essais d'Image borne avec la -5 installée (`linktest-logs\mt3dx2`) : -5 déployée sur les deux bornes
  (`C:\Racecab\Emulators\linuxloader`, la -4 sauvegardée) ; 3DX+ relié au démarrage (« マスター 4 -> 0 » / « 4 -> 1 »
  puis « 1 -> 0 », sessions TCP vers 192.168.1.4 et .5, attract « 1P/2P play available », pas de « Ghost Battle »), le
  lien tenu tout l'essai (seule coupure à 285 s, quand cab1 quitte). Chaque borne a joué son histoire seule : dans 3DX+
  le volant choisit, l'accélérateur valide (Start ne fait que lancer la partie), et l'écran « Please select challenge
  mode » (après la transmission) reste par défaut sur « Refusing VS ». Il n'y a pas de duel dans le menu des modes : une
  borne choisit « Accepting VS », l'autre, pendant sa course, reçoit « Buy in race and challenge » (adversaire « GUEST
  GT-R ») et choisit YES. Vérifié ici à deux copies : « A new challenger! » puis « Select a course » 2P sur la première,
  « Please wait! Waiting on other player(s) » sur la seconde ; la course à deux pas vue (essai arrêté au choix du
  circuit). Procédure envoyée à Image borne (`linktest-logs\mt3dx3`).
- Essai d'Image borne (`linktest-logs\mt3dx3`) : sur cab1, pas d'écran « challenge mode », directement « Select game
  mode ». Dans `mseqPlay`, le bloc du duel (`seqJoinModeSelectWait`, puis `seqJoinSelect` si une autre borne accepte,
  sinon `seqJoinModeSelect`) ne passe que si `clNet::getConnectCount()` ≥ 2 (la borne elle-même et l'autre, compté par
  `clNet::updateClient`). Sur les bornes, dans les deux essais, la première connexion de cab1 vers cab2 est refermée
  aussitôt par cab2 pas encore prêt (« End of file » chez cab1, « disconnecting / error 125 » chez cab2), puis rétablie :
  cette session ne semble pas comptée. Ici, la copie qui accepte s'était connectée une fois l'autre prête. Essai demandé à
  Image borne en démarrant cab2 d'abord (`linktest-logs\mt3dx4`) ; reproduction ici remise (carte graphique prise par
  la session Hikaruloader).
- `mt3dx4` (cab2 démarrée 80 s avant cab1) : toujours pas d'écran du duel, et plus d'« End of file » : l'hypothèse de
  l'ordre de démarrage tombe. Ici, la seconde copie lancée 4 s après la première : écran du duel présent. Ce que le code
  montre : `clNet::connect` (serveur) cherche l'adresse distante dans la table des bornes (`+0x1480 + 8·i`, la sienne
  en `+0x4`) et marque la borne connectée (`+0x1484 + 8·i`), sinon ferme la session (les « accepted / disconnecting /
  stop » vus sur les bornes) ; `updateClient` compte chaque session client i en marche dont la borne est marquée. cab1 a
  pourtant accepté sa propre connexion et celle de cab2. Reste à voir `seqJoinModeSelectWait` (requête au maître,
  retour 0x24 qui saute le duel) et les écarts entre le chemin LAN du loader et celui d'un seul PC. Le jeu écrit
  `tmp/ping-targets.txt` (pour `etc/pinger.pl`, que rien ne lance) ; ses traces internes (`[mseqEntry]…`) passent par
  un flux qui n'arrive pas dans les logs. Une fois ici, « [lan] server error Permission denied » sur les deux copies
  (port 50765 libre ensuite, pas dans les plages réservées), passé au lancement suivant. Duel 3DX+ en pause chez Image
  borne.
- Suite (demande 162, « continue à étudier le code du jeu pour le link ») : la piste du MAC tombe (les deux bornes ont
  le même, `00:D0:F1:00:00:01`, mais `clNet::setInterfaceAddress` ne garde d'`ifconfig.txt` que l'adresse et le masque).
  Le flux de traces de `clMain` passe par `clLogBuf::sync`, qui coupe les lignes et les jette dans cette version :
  `mt3LogBufInstall` (`patch.c`) le remplace pour Maximum Tune 3 et 3DX+, et les traces du jeu arrivent dans le log en
  INFO, « Maximum Tune: … » (démarrage `[seqBoot] PCBn CONNECTED`, `[net] LINK COUNT 2`, écrans `４－１０．乱入モード選択
  画面`…). Ici, après la transmission : `[seqEntry] カードなし`, `[net.s] 乱入選択要求 0`, `[mseqEntry] 乱入可能グループ
  bit:0`, puis l'écran du duel. Build de test `releases/linuxloader-v3.0.14-ffbedition-20261031-linktest5-njz3-win32.zip`
  (SHA-256 `b5b1d30eb33d398504945538344ab44fb0cf8b156803154be692c5ba287822a8`, exe
  `a03979234c6f6e7c9cffb522b6a5412d317fbec8b5ce482db40c58bd184a9603`, mêmes fichiers que la -5, traces vérifiées depuis
  le zip) envoyé à Image borne pour comparer sur les bornes (`linktest-logs\mt3dx5`).
- Résultats `mt3dx5` / `mt3dx6` (linktest5) : les traces de cab1 sont celles d'ici jusqu'à l'écran du duel
  (`４－１０．乱入モード選択画面`), qui se ferme seul 2,3 s plus tard (`[seqMain] 乱入設定 0`, « Refusing »). Dans
  `clSeqJoinModeSelectThread::run`, le choix se valide au compte à rebours (10 s, 1/60 par image) ou par
  `clMenuInput::chkSW(0x10)` : l'accélérateur qui passe au-dessus de 0,7 (`clMenuInput::exec`, front montant) ;
  `setEnable` note l'état de la pédale à l'ouverture, un accélérateur tenu ne compte pas. Donc l'axe d'accélérateur des
  bornes est repassé au-dessus de 0,7 dans ces 2,3 s : à voir avec Image borne (sa façon d'appuyer, vjoydffb qui écrit
  aussi dans vJoy). Ici, l'écran reste jusqu'au choix.
- Le cadre « USB DONGLE ERROR » vu sur cab1 : vrai défaut, déjà là avec la -5 (« [seqMain] HASP ERR feature failed »
  partout, S/N en tirets). 3DX+ (`clHasp` et `clHasp2`, 12 endroits) cherche lui-même « Product=HASP » dans
  `/proc/bus/usb/devices` avant chaque usage de la clé ; Maximum Tune 3 passe par `clHasp::isAvail`, déjà remplacé.
  `/proc/bus/usb/devices` est maintenant un fichier du dossier temporaire du PC (`linuxloader-usb-devices.txt`, une
  clé HASP HL, `filesystemShared.c`, `fopen` et `fopen64`) ; `namcoHasp.c` répond en plus à `hasp_get_sessioninfo`,
  `hasp_free` et `hasp_get_size` (`clHasp2::open`). Ici : « HASP: login to feature 0xFFFF0000 », « [seqMain] HASP CLOCK
  … », S/N sur le titre.
- Build de test `releases/linuxloader-v3.0.14-ffbedition-20261031-linktest6-njz3-win32.zip` (SHA-256
  `caea3697985884b3d8456f0c230e1269f87a87b1ca6a62d5a8b5e63579d40364`, exe
  `ca278d518e4063b9bfb256d741527c7aa92a501766033a8d4f9c5ad806f8e10b`, mêmes fichiers que la -5). Vérifié depuis le zip :
  Maximum Tune 3 à deux copies « 2 Cars in linked play » et S/N ; 3DX+ à deux copies, Accepting VS sur l'une, « Buy in
  race and challenge » YES sur l'autre, puis les deux au choix commun de la rampe et de l'heure (« Waiting on other
  player(s) »). Le `ll-deps` de mon dossier d'emballage a de nouveau disparu (vers 22:02, cf. demande 157) : le premier
  zip linktest6 en manquait, refait depuis la -5. Envoyé à Image borne avec la marche à suivre (`linktest-logs\mt3dx7`).
- Image borne : un seul programme écrit vJoy (pas de BFF ni de pédale), accélérateur sur l'axe Y côté négatif, une
  pression = Y à 0,0 pendant 600 ms puis 0,5. Rejoué ici (36 images à fond puis relâché, rien ensuite) : l'écran du
  duel reste ses 10 s et ne se ferme qu'au compte à rebours ; la différence est donc dans le chemin SDL / vJoy des
  bornes. Trace ajoutée (`patch.c`, `clMenuInput::exec` accroché par `trampolineHook`) : « Maximum Tune: menu pedals,
  accelerator X, brake Y » à chaque passage d'une pédale par 0,7 (valeurs de `clInputDevice`, +0x30 / +0x34) et « menu
  input, accelerator (decide) / brake (cancel) » à chaque choix. Build `…-linktest7-…` (SHA-256 du zip
  `d7039d04ad14d0a60a2010ba4ee7ce0a3ba6584c36547c855a8ec58eadfc573b`, exe
  `81f92bfc6f4a7d17166b0c3216989369d626e3979df9164cef5d61427d6ec808`, mêmes fichiers que la -5, à la place de la
  linktest6 que l'Image borne n'avait pas encore installée) ; vérifié depuis le zip, le duel à deux copies jusqu'à
  `９－４－１．スタートランプ決定画面` et `１－１．時間帯選択画面`.

### Fichier journal et sorties nommées (demande 160)
- `[System] LOG_FILE` (vrai par défaut) : les lignes de la console d'un lancement de jeu aussi dans
  `linuxloader.log`, à côté de `linuxloader.exe`, ou à la racine du dossier d'écriture quand il y en a un (le dossier
  du loader n'est alors jamais écrit) ; dans le dossier temporaire de Windows s'il ne peut être fait là. Celui du
  lancement précédent devient `linuxloader.old.log`. Texte brut : les couleurs (séquences ANSI) retirées, lignes en
  CRLF ; en tête, la version, la date et la ligne de commande. Arrêté à 100 Mo (une ligne le dit, la console continue).
- `log/logFile.c` : le processus que lance le front end ou le lanceur (le superviseur de `mainW.cpp`) fait passer sa
  sortie et celle des processus du jeu (jeu, menu de test, jeu à nouveau) par un tube ; un fil la recopie dans la
  console (ou là où elle allait : fichier ou tube d'un front end) et dans le fichier. Ce que le jeu a écrit avant
  de planter est gardé (le tube est lu par un autre processus). Les processus du jeu écrivent sans tampon quand leur
  sortie est un tube. Pas en mode agent (sa sortie est son protocole).
- Le choix est lu par le superviseur dans le `linuxloader.ini` que lira le lancement (celui du dossier d'écriture
  s'il existe), `--set System.LOG_FILE=…` par-dessus. Case « Écrire le journal dans un fichier (LOG_FILE) » dans
  Tab > À propos : enregistrée aussitôt dans ce fichier (comme la case des sorties réseau), avec le chemin du journal.
- Premier essai raté : `_dup2` fermait le handle de la sortie standard que gardait le fil de copie, Windows donnait
  son numéro au tube, et le fil réécrivait dans ce qu'il lisait : 6 Go en quelques secondes puis blocage, fenêtre
  de Hummer figée. Le fil a maintenant sa propre copie du handle (`DuplicateHandle`), et le plafond de 100 Mo.
- Essais sur Hummer, lancé comme par un front end puis quitté par Échap : avec `--write-dir` (le journal à sa racine,
  `.old.log` au deuxième lancement), sans (à côté de l'exe), et `--set System.LOG_FILE=false` (aucun fichier). La
  case dans le lanceur écrit `LOG_FILE = false` puis `true`. La sortie de Hummer par Échap finit parfois en violation
  d'accès (0xC0000005) : déjà le cas avec la release d'hier (2 fois sur 2), sans rapport.
- Sorties réseau : en plus de `RawLamps` et des `lampN`, inchangés (une borne d'origine pilotée par BFF en JVS ne
  doit rien perdre), OutRun 2 envoie `LampStart` (lamp0), `LampView1` (lamp4) et `LampLeader` (lamp2 ou lamp5), noms
  de Supermodel que les scripts de BFF placent comme sur une borne Model 2/3, et `LampDriverL` / `LampDriverR`. Le
  testeur peut refaire son mapping sur `RawLamps`/`lampN`, ou se servir des noms. Listés dans Tab > Sorties et réseau.
- `iniParser.h` a sa garde `extern "C"` (inclus maintenant par `config.h`, aussi en C++).
- MSVC compile ; MinGW non recompilé ; les lampes nommées non essayées en jeu (pas d'OutRun 2 sur ce PC).

### Second retour du testeur d'OutRun 2 (demande 159)
- OUTPUT TEST du menu de test, avec la 20261030 : Start → `lamp0`, View change → `lamp4`, Driver lamp L → `lamp2`,
  Driver lamp R → `lamp5`. C'est la table de la demande 118 : les noms étaient justes. Chez lui, `lamp4` allume le
  carré rouge de la vue 1, `lamp2` le carré jaune de la vue 4, `lamp5` le bouton Start rond jaune, et `lamp0` rien :
  le branchement de ses lumières dans son outil de sorties est à refaire (Start sur `lamp0`, vue sur `lamp4`).
  « Lampe de pilote » devient « Lampe de pilote G » (`lamp2`) et « D » (`lamp5`) dans Tab > Sorties et réseau.
- TAIL LAMP : aucune `lampN` ne bouge. Elle ne passe par aucune des 20 sorties JVS ; peut-être par la carte servo
  (`RawDrive`) ou une autre carte. Demandé : regarder `RawDrive` et `RawLamps` pendant TAIL LAMP ON/OFF.
- Journal : le loader n'écrit aucun fichier, tout va à la console (le jeu tourne dans un second processus qui en
  hérite). Pour le garder : depuis une invite de commandes, `linuxloader.exe "…\jeu.elf" > journal.txt 2>&1`.
  Un fichier journal écrit par le loader lui-même est proposé au propriétaire.
- Ressort : en type de borne DX puis SDX (menu de test), un rappel faible au centre qui croît avec l'angle, et plus
  rien en dérapage ; la veille, en standard, aucun. Un ressort est par nature proportionnel à l'angle, et c'est le
  jeu qui envoie (ou non) la commande de rappel à la carte servo selon le type de borne et la glisse : le modèle de
  la carte suit ce qu'il reçoit. Explique le « volant mou » de la demande 143 (borne en standard). Conseil : DX
  (SDX attend aussi la carte de mouvement). Les réglages du menu de test ont l'air de rester (type de borne gardé
  d'un jour à l'autre), à confirmer.
- MSVC compile ; pas d'essai en jeu (pas d'OutRun 2 sur ce PC).

### Link de Dead Heat Riders et de Maximum Tune 3 (demande 157)
- Analyse par deux sous-agents (désassemblage), copies des jeux de racecab1 dans `games\deadheatriders` et
  `games\mt3` (sans les archives ni l'image disque).
- **Dead Heat Riders** (essais d'Image borne : multicast reçu, mais LINKED= 1) : son groupe est borné à 91..99
  (`clTestMode::loadGameOptionsParam`), TOTAL forcé à 4 par son menu GAME OPTIONS (qui ne montre que PCB ID), H = PCB0
  + 10·TOTAL + 1 : 192.168.91.41 / .42, hors du /24 des PC, donc le statut de l'autre borne est jeté comme chez Maximum
  Heat 3D. En plus `clNet::isResionCheck` (absent de Dead Heat et de MH3D) n'accepte une source que si les deux
  derniers chiffres de son dernier nombre sont ≤ 4 : 192.168.1.5 (racecab2) jamais. Corrigé : `namcoLinkAddress`
  (ex-`maxHeatAddress`) déplace aussi l'adresse de DHR dans le réseau du PC quand TOTAL ≥ 2 ; `networkBridge.cpp`
  apprend des paquets de statut de l'autre borne (36 octets, type 0x1903, PCB0 en +0x1a, TOTAL en +0x1b) son adresse de
  jeu, la donne comme source au jeu (`fromThisPc`) et la ramène à celle du PC pour ses envois et connexions
  (`toThisPc`). Ici à deux copies (PCB 1 / 2, TOTAL 2) : « LINKED= 2 », choix de la moto, photo, départ de la même course
  ensemble. Seul : boot de 60 s (il attend 4 machines), attract « LINKED= 1 », comme avant.
- **Maximum Tune 3 / 3DX+** (aucun multicast reçu, « eth0 0.0.0.0 ») : lancé sans argument, il tourne en mode DEBUG de
  Namco (`seqMain(argc == 1)`), sans `sudo ifconfig` : il lit `/tmp/ifconfig.txt` que `perl etc/ifconfig.pl` écrit.
  Trois défauts du loader :
  1. `sharedNamcoIfconfig` écrivait `/tmp/ifconfig.txt` à la racine du disque : le `/` de `/tmp/` est retiré comme
     ailleurs (dossier `tmp` du jeu). Sur un link (`TotalMachine` ≥ 1 dans `tmp/data/testmode.lua`, soit 2 machines ou
     plus), son adresse est celle du PC (`sharedLanAddress`) ; seul, comme avant.
  2. Son boost::asio (`select_reactor`, réveillé par un `pipe`) attendait dans un `select` que le loader rendait vide dès
     qu'un descripteur n'était pas un socket : aucun envoi. `socketSelect` prend les pipes (`pipeSocketSelect` :
     `PeekNamedPipe` pour eux, `select` Winsock pour les sockets, par tranches d'1 ms).
  3. Après un `accept` réussi, `errno` restait à EBADF (`_get_osfhandle` sur les descripteurs libres, dans
     `sharedSocketFdNew`) ; son asio ne lit que `errno` : chaque connexion fermée aussitôt, le serveur jamais réarmé.
     `osHandleOf` garde `errno`.
  Ici à deux copies (`testmode.lua` : PcbId 0 / 1, TotalMachine 1) : boot « PCB ID:1 OK / PCB ID:2 OK », puis « 2 Cars
  in linked play » sur les deux titres, aussi depuis le zip. Ses réglages : menu de test GAME OPTIONS (mode DEBUG : PCB
  ID, TOTAL MACHINE, GROUP ID ; Service choisit, Test valide), `tmp/data/testmode.lua` sans CRC. 3DX+ : même moteur,
  pas essayé (pas de copie).
- Sans régression ici (dossier d'écriture normal, 2 pièces, Start) : OutRun 2, Dead Heat, Dead Heat Riders, Maximum Tune
  3, Hummer, Race TV, R-Tuned, Ring Riders, Tuning Race, Tokyo Cop (57 à 60 FPS).
- Build de test MinGW `releases/linuxloader-v3.0.14-ffbedition-20261031-linktest4-njz3-win32.zip`, SHA-256
  `e641b6efcc77c5258cf61d30a768ec694dd8cdca7df4f87293722d8119583f51`, exe `5fb684632520180d9bdc8e07451b2426931aa7658813cc8a54d5d156741289c6` ;
  réglages des deux bornes dans `linktest-logs\seeds-namco` ; protocole envoyé à Image borne (dont DHR seul sur les
  deux bornes avec le même PCB ID, qui se voient maintenant sur le réseau).
- À 11:13:01, tous les dossiers `ll-deps` de mon espace de travail (`%TEMP%\claude\…\scratchpad`) ont été effacés en
  60 ms par un autre programme (pas le loader, qui n'efface que ses `linuxloader-nosave-*`) ; le premier zip linktest4
  en manquait, refait depuis la -4. Les releases et les builds du dépôt sont intacts.
- Essais d'Image borne sur les bornes (linktest4, logs et photos dans `linktest-logs\dhr3`, `mt3b`, `mt3dx`,
  `dhr-solo`) :
  - Dead Heat Riders relié : lignes « Link: » attendues (.41 / .42), « LINKED= 2 » sur les deux, même ville, même
    grille (8TH / 7TH).
  - Maximum Tune 3 relié : « 2 Cars in linked play », rampe de départ choisie à la majorité, course « 2/2 » / « 1/2 »,
    chacun voit la voiture « GUEST » de l'autre. Hors link : avec 2 crédits, Start (vJoy 4, `P1_Start`) ne lance pas
    la partie, accélérateur plus View (vJoy 5) oui ; à voir.
  - Maximum Tune 3DX+ pas relié : les deux logs ont bien « Link: Maximum Tune's address is this PC's » (.4 / .5) et le
    multicast, mais les deux bornes se disent ID:1 (cab1 : ID:2-4 NG puis « Could not read Ghost Battle data » ; cab2 :
    les quatre « チェック中… ») : 3DX+ ne prend pas son PCB ID dans `tmp/data/testmode.lua` (PcbId 1 sur cab2), ou le
    lit ailleurs. Pas de copie du jeu ici pour le vérifier.
  - Dead Heat Riders seul sur les deux bornes, PCB ID 1 par défaut : chacune joue seule, sans gel. Les deux se donnent
    .41, et l'autre borne est montrée au jeu sous .41, sa propre adresse : il l'ignore.

### Release 3.0.14 -4 du 31/10 (demande 156)
- Arbre propre, `e34fe0f` déjà poussé. Release MinGW, `RELEASE_SUFFIX` « -4 », 50 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261031-4-njz3-win32.zip`, 19 041 101 octets, SHA-256 du zip
  `d4367a92702fddb558a735450225634017dbb393b400953d8951c6781f2b638e`, de `linuxloader.exe`
  `0857a903189bedd5a0167cedc701e0de5a8381b265e072ae193beda5b580f724` ; mêmes fichiers que les précédentes. Par
  rapport à la -3 : le filtre des fichiers essentiels (155, `TEMP_WRITES`).
- Vérifié depuis le zip : `--version` « …-20261031-4-njz3 », 97 « # Default: » (`TEMP_WRITES` en plus), 91 jeux,
  OutRun 2 en mode agent avec un dossier d'écriture : 60 FPS. Image borne prévenue pour la déployer (le propriétaire
  l'a demandé ; la -3 n'avait pas été déployée).

### Dossier d'écriture refusé : seuls les fichiers essentiels en copie (demande 155)
- Demande du propriétaire, relayée par windowsloader (son commit `58e47e3`) : avec un dossier d'écriture refusé, des
  copies dans `%TEMP%` seulement pour les fichiers jugés essentiels, toute autre écriture refusée ; les mêmes moyens
  que windowsloader.
- Le filtre (`writeDir.c`, `essential`) porte sur le nom du fichier (le dernier élément du chemin), sans la casse,
  `*` et `?`, motifs séparés par « ; ». Il réunit `[Paths] TEMP_WRITES` (`linuxloader.ini`, ou `--set
  Paths.TEMP_WRITES=…` ; vide par défaut, commenté dans le fichier d'exemple : 97 « # Default: »), ce que déclare le
  module d'un jeu (`writeDirTempWrites("…")`, aucun pour l'instant : pas de jeu essayé qui en ait besoin), et les
  fichiers du loader : l'EEPROM et la SRAM (`EEPROM_PATH`, `SRAM_PATH`, par `mainW.cpp`), `hasp.bin` et
  `ifconfig.txt` (Namco, relus par le jeu).
- Le reste est refusé : `fopen`/`open`/`creat` en écriture rendent une erreur (EACCES), comme `mkdir`, la suppression
  d'un fichier et `rename` vers un nom non essentiel ; le log nomme chaque chemin refusé une fois, jusqu'à 300 (« write
  folder refused: file … not written »), pour savoir quoi mettre dans `TEMP_WRITES`.
- Essayé ici avec un dossier interdit en écriture (icacls), 2 pièces et Start : OutRun 2, Dead Heat, Nirin, R-Tuned,
  Hummer, Race TV, Ring Riders, Tuning Race, Tokyo Cop démarrent et vont à leurs menus, 57 à 60 FPS, avec seulement
  l'EEPROM et la SRAM en copie (plus `ifconfig.txt` pour Dead Heat) ; refusés par exemple les fichiers de
  `save0/testmode` de Dead Heat, les `planner/*.dat` de Nirin (143), `tmp\warning` de R-Tuned, les `switch.bin` des
  Gaelco. Rien de modifié à côté de l'exe ni dans les jeux. `--set Paths.TEMP_WRITES=*_param.dat; find.txt` sur Nirin :
  28 fichiers en copie, 117 refusés. Hummer a montré deux fois « The CALIBRATION SETTING has not been set correctly »,
  puis plus (dossier refusé ou non) : intermittent, pas lié. Dead Heat attend ses PCB 2 à 4 avec ou sans refus (les
  réglages de son dossier local).

### R-Tuned sur les bornes, et la release 3.0.14 -3 (demande 154)
- Essais d'Image borne (linktest3, SRAM de `linktest-logs\seeds-rtuned`) : les deux bornes échangent leurs paquets
  (0xa4 puis 0xd8, plus de 10 000 de chaque côté) et se voient au salon, mais cab1 ne prend jamais son Start (rt2 à
  rt4), puis ni pièce ni Start même en attract. Refait ici à deux copies avec les mêmes SRAM et la même séquence
  (Start sur la copie 2, puis sur la copie 1 pendant le compte à rebours) : la copie 1 entre, les deux arrivent
  ensemble au choix de la voiture. SRAM échangées (rt5) : contrôle réseau bloqué, normal (l'adresse vient de
  `IP_CAB<LINK ID>`) ; SRAM et `IP_CAB1`/2 échangés (rt6) : le problème suit la machine cab1, pas le LINK ID 1.
- Cause dans les logs : à partir de rt2 (10:17), cab1 trouve vJoy par son GUID mais ne l'ouvre pas (ni « SDL
  CONTROLLER 0 » dans l'en-tête, ni « Haptic opened », retour de force par le repli rumble) ; tous les essais de cab1
  jusqu'à mt3 (10:06), avec le même exe, l'ouvraient. Probablement un autre programme qui tient vJoy sur racecab1
  (un loader resté en vie, l'outil de retour de force) : à vérifier sur place par Image borne. `SDL_OpenJoystick` /
  `SDL_OpenGamepad` en échec ne laissaient aucune trace : `sdlInput.c` écrit maintenant « Controller of P1 (…) not
  opened: <SDL_GetError> » (`ae1dd5a`, poussé ; le cas d'échec n'a pas pu être provoqué ici).
- Release MinGW de `ae1dd5a`, `RELEASE_SUFFIX` « -3 », 51 avertissements :
  `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261031-3-njz3-win32.zip`, 19 040 388 octets, SHA-256 du zip
  `99e0ddbc662d627058da887bb8e43d49011e4bb1f80de1f2df2b782497de2d40`, de `linuxloader.exe`
  `d076b7e3037027a88ef9535a82392fd0de8094d978fa2ab864b67770e5aa523f` ; mêmes fichiers que les précédentes. Vérifié
  depuis le zip : `--version` « …-20261031-3-njz3 », 96 « # Default: », 91 jeux, OutRun 2 en mode agent 60 FPS.
  Image borne prévenue pour la déployer sur les bornes.

### Release 3.0.14 -2 du 31/10 (demande 153)
- `4a20866` (151) et `b4ae013` (152) poussés sur `dev/ffbedition`. Arbre propre, HEAD `b4ae013` ; `version.h` mis le
  temps du build à 3.0.14 avec `RELEASE_SUFFIX` « -2 » (deuxième release du jour), puis remis par `git checkout` ;
  MinGW de zéro dans un dossier neuf, 51 avertissements.
- `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261031-2-njz3-win32.zip`, 19 040 295 octets ; SHA-256 du zip
  `053ea8e563b368c430d75ddc8ae4876f8f8ec09ed4c487d8abc66b3d751e62ed`, de `linuxloader.exe`
  `344e9601a073fe6ae9914a176bd2ad6df7eb99d73d272a23777895513067c254` ; `ll-deps` et `lang/` comme la release du matin
  (mêmes fichiers, `ll-deps` identiques ; `fr.po` avec les deux textes de la notification). Par rapport à elle : le
  link (151) et le dossier d'écriture refusé (152).
- Vérifié depuis le zip extrait dans un dossier vierge : `--version` → « Build: linuxloader-v3.0.14-ffbedition-
  20261031-2-njz3 FFB Edition » ; `--create config` → 96 « # Default: » ; `--list-games` → 91 jeux, link « yes » pour
  les Gaelco et le moteur Dead Heat ; OutRun 2 en mode agent avec un dossier d'écriture : 60 FPS, pièce ; Ring Riders à
  deux copies sur ce PC : 57 FPS chacune. Image borne prévenue.

### Dossier d'écriture inutilisable (demande 152)
- Règle du propriétaire pour tous ses émulateurs (relayée par la session Flycast ; Supermodel et Flycast l'appliquent) :
  si `--write-dir` / `WRITE_DIR` ne peut pas servir, ne jamais écrire dans les dossiers modèles (à côté de l'exe, le
  dossier du jeu), les écritures sont perdues, la lecture des fichiers habituels reste permise ; pas de fichier de log,
  même temporaire ; une notification de 20 s au démarrage, texte imposé. Avant : W impossible à créer → le loader
  écrivait dans le dossier du jeu ; W en lecture seule → utilisé sans contrôle.
- `writeDirSettings` crée W puis y crée, écrit et efface un fichier sonde (`usable`) ; `writeDirEnterGame` fait de même
  pour `W\<jeu>`. Si l'un échoue : log_error avec la raison (« it cannot be made (error 3) », « a file cannot be
  created in it (error 5) »), le dossier est « refusé » (`writeDirRefused`). Alors : pas de copie des réglages ni de
  graines, le dossier courant reste celui du jeu, les lectures prennent les fichiers habituels ; un fichier écrit va
  dans une copie à lui (`shadowOf`) dans `%TEMP%\linuxloader-nosave-<pid>`, faite depuis l'original quand le mode le
  garde (r+, a), relue jusqu'à la fin de la partie et effacée ensuite (`atexit`, et au lancement suivant les dossiers
  des processus finis : la sortie de l'agent passe par `_exit`). Il le fallait : le loader écrit l'`eeprom.bin` au
  démarrage (adresse IP, région) et s'arrêtait sur « Error setting the new IP address » quand l'écriture échouait, et
  des jeux relisent ce qu'ils écrivent (`ifconfig.txt` de Namco). `mkdir`, `remove`, `rename` sans effet sur le
  disque (rename recopie dans la copie de la cible). Aussi refusés : les dossiers `tmp` du démarrage, les GUID des
  manettes dans `controls.ini`, l'enregistrement des réglages et des contrôles par le menu Tab.
- Notification : `overlayInit` affiche 20 s en haut à gauche « Cannot write to the write folder », le chemin de W, puis
  « Nothing is saved: the settings and the game saves are read from the usual folders and not written. » (en
  français par `lang/fr.po` selon `LANGUAGE`, `guiWriteFolderNotice`). La surcouche de messages fait maintenant
  plusieurs lignes, coupées à la largeur de l'écran du jeu (`TTF_RenderText_Blended_Wrapped`, 512 caractères) ; la
  commande `screen` de l'agent la montre (ce que voit le joueur).
- Essayé avec OutRun 2 en mode agent : W interdit en écriture (icacls), W sous un fichier (impossible à créer) et W
  normal. Les deux premiers : le jeu tourne (60 FPS, pièce), notification à l'écran, rien de modifié à côté de l'exe
  ni dans le dossier du jeu, dossier de copies du lancement précédent effacé. Le normal : comme avant
  (`linuxloader.ini`, `controls.ini`, `eeprom.bin`, `sram.bin` dans W), pas de notification. MSVC et MinGW compilent.
- Pas de fichier de log du loader de toute façon (console seulement). Le fichier d'OpenAL (`%TEMP%\linuxloader-
  alsoft.ini`, Namco N2) et les commandes explicites (`--create config`, le sélecteur de jeux) ne changent pas.

### Link pour tous les jeux, et sur un seul PC (demande 151)
- Demande : le link de tous les jeux Lindbergh qu'on a (avec le Server Box d'Initial D japonais, sans ALL.Net), aussi
  en local, et le link des jeux pas encore marqués (Namco, Gaelco). Les essais sur les bornes reviennent à Image
  borne. Jeux Lindbergh à link absents d'ici et de racecab1 (Harley, Too Spicy, Virtua Tennis 3, Virtua Fighter 5,
  Initial D 5 japonais, After Burner Climax) : laissés de côté (choix du propriétaire). Copiés depuis racecab1 dans
  `games\` : R-Tuned, Initial D 4 japonais, Hummer Extreme, Race TV, Initial D 4 et 5 Export, Dead Heat ; et les
  sauvegardes link des deux bornes (`Saves\linuxloader_link_cab1` et `_cab2`) dans le scratchpad. Analyse des
  exécutables de R-Tuned, Initial D 4 japonais, des jeux Namco et des Gaelco par quatre sous-agents (désassemblage).
- **Link sur un PC** : `[Network] LOCAL_LINK_ADDRESS` = l'adresse de la copie (127.0.0.2, 127.0.0.3...), une copie du
  loader par borne, chacune son dossier d'écriture. Elle est l'eth0 du jeu (avant l'adresse qu'un jeu Namco se donne),
  `OR2_IPADDRESS` et `SRTV_IPADDRESS` ; `IP_CAB1` à 4 et `ID_IP_SEAT_1`/2 listent les adresses des copies. Le pont
  réseau lie à l'adresse de la copie les sockets liées à toutes les adresses (ou à une adresse de broadcast) et celles
  qui envoient sans être liées ; refuse comme sur un réseau le `bind` à l'adresse d'une autre copie (Hummer essaie
  chacune) ; envoie un broadcast (x.x.x.255) ou un multicast (224/4, groupe pris sans Winsock) à chacune des adresses
  127.0.0.2 à 9, celle de l'envoyeur comprise : le loopback de Windows n'en transporte pas (vérifié). MAC d'eth0 propre
  à chaque copie. Essayé ici, deux copies en mode agent, NVRAM link des bornes :
  - OutRun 2 : diffusions de 1248 octets reçues des deux copies, partie à deux, même course (1P rouge, 2P jaune) ;
  - Hummer : plus d'Error 1303, paquets entre les deux ; Race TV : MAIN « Network Initialize… Success » puis
    « 2 PLAYERS GAME CAN BE HELD » ; Initial D 5 Export : paquets de 1024 octets entre les sièges (captures noires) ;
  - R-Tuned : course à deux à Hong Kong (P1/P2) ; Dead Heat : « LINKED= 2 », menus en même temps.
- **R-Tuned** : la SRAM (LINK ID en `0xc011`, nombre de bornes en `0xc019`, CRC32 sans XOR final de
  `[0xc004, 0x1c000)` en `0xc000`, doublée en `0x1c000`) est lue maintenant à travers le dossier d'écriture ;
  `rtunedBind` passe par le pont réseau (il appelait le `bind` de Winsock avec le numéro de socket du jeu) et met
  2 s de délai de réception (le `recvfrom` du fil de réception attend sinon pour toujours à la fin du link : `alarm`
  ne fait rien ici) ; gardes pour LINK ID 0 et patches réseau coupés. UDP 10600 en unicast, rien à régler de plus que
  le menu de test (LINK SETTING) et `IP_CAB1`/2.
- **Jeux Namco** : Dead Heat, Maximum Heat 3D, Dead Heat Riders, Maximum Tune 3 et 3DX+ ont le même moteur :
  multicast 225.0.0.1:50765 et TCP 50765, l'adresse du jeu = `ifconfig eth0 192.168.GROUP.H` (menu de test, GAME
  OPTIONS : PCB ID, TOTAL MACHINES, NET GROUP ; `testmode_game_options.bin`, CRC-16/ARC des quatre entiers au début et
  à la fin). Entre bornes : le groupe est pris, et les envois partent, sur l'adresse du PC qui est dans le /24 du jeu
  (NET GROUP = 1 pour le réseau 192.168.1.x des bornes), plus sur la carte que choisit Windows (celle du VPN de
  TeamViewer) ; `ifconfig.pl` reconnu sous toutes ses formes (Maximum Tune 3 : `perl etc/ifconfig.pl > /tmp/…`,
  laissé sans réponse jusqu'ici : jamais de link). Les cinq jeux marqués « link » dans la liste des jeux.
- **Nirin** (pas encore) : ses quatre adresses (`clConfig::getIPString`, `0x08084B80`) sont `IP_CAB1` à 4 avec les
  patches réseau, `su -c 'ifconfig eth0 …'` reconnu ; en local, `PCB_ID` 1/2 et `IS_BATTLE` dans
  `save0\testmode\testmode_game.lua` (`CHECK_SUM` = somme des valeurs), son réseau ne démarre pas (une seule socket,
  pas de `ifconfig`) : à chercher.
- **Initial D 4 japonais** (pas vérifié) : le VS passe par le Server Box du magasin (UDP 13346, paquets « IDBP » de
  0x210 octets) ; le loader le joue : il répond à la recherche d'un siège (0x0e, broadcast vers 192.168.37.255) comme
  le serveur (0x0f, depuis 127.0.0.1), à ses signes de vie (0x10), et passe sa demande d'appairage (4) à l'autre
  siège (`ID_IP_SEAT_1`/2, ou les copies) ; les sièges se parlent ensuite directement. eth0 = son `ID_IP_SEAT` ;
  patch de `tickWaitDHCP` en tête de fonction (`0x082cb6bf`). Siège : EEPROM `0x102F` (bloc de 0x70 octets en
  `0x1000`, CRC32 inversé, doublé en `0x1070`). En local, deux copies avec A1/A2 : son réseau ne démarre pas (pas
  d'envoi), captures noires : à voir à l'écran sur une borne.
- **Gaelco** : les trois jeux en link, essayés ici à deux copies (jeux copiés de racecab1 dans `games\` : `home\`,
  `etc\` et les fichiers de la racine de l'image, `lib\` et `bin\` vides pour que le loader reconnaisse l'image).
  - **SIGIO** : Tuning Race et Ring Riders ne lisent leurs données (et n'envoient leurs accusés) que dans un
    gestionnaire SIGIO, sur les sockets mises en `O_ASYNC` par `fcntl`. Le loader garde ce gestionnaire
    (`sigaction(29)`), note les sockets `O_ASYNC` (`F_GETFL` les rend) et l'appelle quand l'une a des données : depuis
    les appels que le jeu fait sans cesse (`time`, `gettimeofday`, `clock_gettime`, les sommeils, `poll`, `select`,
    `recvfrom`, `sendto`, au plus toutes les 250 µs), et depuis un fil à lui qui attend ces données pendant que le jeu
    attend ailleurs (l'échange d'images) ; un appel à la fois, jamais depuis le gestionnaire lui-même.
  - `SOCK_PACKET` (type 10) : une socket UDP à la place, pour les ioctls (MAC, adresse d'eth0) ; MII : `SIOCGMIIPHY`
    et `SIOCGMIIREG` répondent un câble branché (BMSR `0x782D`) ; `IP_MTU_DISCOVER` accepté sans le passer à Winsock
    (son option 10 y est `IP_MULTICAST_TTL`).
  - MAC : par copie en local (dernier nombre de l'adresse), et entre bornes les deux derniers octets de l'adresse du
    PC sur son réseau (la carte qui mène à Internet) : Ring Riders numérote ses bornes dans l'ordre des MAC.
  - Entre bornes, le broadcast vers le .255 de la Base IP (90.0.0.255 tel que les bornes sont livrées ; Ring Riders
    toujours celui-là) va au broadcast du réseau du PC : Windows l'enverrait à sa passerelle. Pas essayé sur borne.
  - **Tokyo Cop** : ses commandes d'interface 8 et 9 lisent et écrivent aussi des ports (`params[0]` ≥ 0x100) :
    l'esclave attend le retour de trame sur 0x3DA (`wait_vsync_raw`) et décale le sien par le CRTC (0x3D4,
    `setScanLines`) ; le loader y répondait comme à un registre des commandes (0x80, bit 3 jamais levé) : l'esclave
    restait bloqué dès la première synchro. Le port 0x3DA est lu maintenant comme par `inb`, les écritures ignorées.
  - Réglages : `switch.bin` (`/home/save0` et `save1` de l'image) : en-tête de 16 octets (`cd ab 34 12`, 0, ?, somme
    des octets signés des données), puis `Switch::sw`. Tuning Race : mode link (0, 1 à 4) en +0x5c des données, Base IP
    en +0x80 (entier, 90.0.0.232 = `0x5a0000e8`), menu de test Link ; Tokyo Cop : mode (0, 1 maître, 2 esclave) en
    +0x28, l'esclave se connecte à +0x34 (adresse du maître), menu de test Link settings ; Ring Riders : rien à régler.
  - Essais ici, deux copies : Ring Riders « cable 02 », les deux MAC listées, choix du pilote en même temps (« 1up
    SELECTING » sur l'autre), course à deux, 57 FPS chacune ; Tuning Race « LINK NOW!! » puis « LINKED!! », témoins
    1Up et 2Up, chaque copie voit l'autre dans `maskMaquinasLinkadas`, 60 FPS ; Tokyo Cop maître et esclave reliés
    (`linkStablished`, PLAYER 1 et PLAYER 2), course à deux, 57 FPS. « MOTION SYSTEM ERROR! » de Tokyo Cop : aussi en
    jeu seul (la plateforme), pas lié au link. Les trois jeux marqués « link » dans la liste des jeux.
- **Dossier d'écriture et images disque** (défaut trouvé avec les Gaelco) : les chemins absolus d'une image Linux
  hors du dossier de l'exécutable (`/home/save0/switch.bin`) passaient à côté du dossier d'écriture : le jeu lisait et
  écrivait dans l'image elle-même (sur les bornes, le partage des jeux). Ils vont maintenant dans
  `WRITE_DIR\<jeu>\linuxroot\…`, lus d'abord là puis dans l'image (`writeDirImageRoot`).
- **Maximum Heat 3D** (trouvé aux essais d'Image borne : « ID:2 CHECKING... », LINKED= 1 malgré le multicast reçu
  des deux côtés) : son groupe est borné à 32..63 (`clTestMode::loadGameOptionsParam`, 1 devient 32), son adresse
  192.168.G.H avec H = 105 + 10·TOTAL + PCB ID − 1 (`setInterfaceAddress`) ; `clNet::receive<clProtocolStatusData>`
  jette un statut venu d'un autre /24 que son eth0, et l'IP de l'autre borne est reconstruite par son /24 plus l'octet
  bas de la source. Celle-ci étant l'adresse du PC (192.168.1.x), rien ne passait. Le loader met son adresse, sur un
  link (TOTAL ≥ 2), dans le réseau du PC (192.168.32.125 → 192.168.1.125, `maxHeatAddress`), comme Dead Heat avec NET
  GROUP 1 ; le groupe du jeu ne change pas. `arping.txt` absent = pas de conflit de PCB ID (le laisser absent). Pas
  essayé ici (pas de copie, un seul PC).
- Sans régression en jeu seul (mode agent) : OutRun 2, R-Tuned, Dead Heat, Nirin (60 FPS, pièces) ; Ring Riders,
  Tuning Race et Tokyo Cop (57, 60 et 57 FPS).
- Build de test MinGW pour Image borne : `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261031-linktest-njz3-
  win32.zip`, SHA-256 `78013734c5f791c64b67009f744a83df74448e17db3fd33c0f1b6c8316564d0a`, exe
  `ba4e607a78d1eb841ce033f135aaee95d33a8edd79e5a0cd3f4843fcd71f0b8c` ; `--version` « …-20261031-linktest-njz3 »,
  96 « # Default: », OutRun 2 vérifié depuis le zip.
- Second build de test, avec les Gaelco et le dossier d'écriture des images : `…-20261031-linktest2-njz3-win32.zip`,
  19 036 351 octets, SHA-256 `b4f206185620c3cea736925e9fbb95cd8dff970b5364fc4b6389a185b68e1131`, exe
  `5dbec2d17489f6c672302e13e55c4cce35982f986921fc26223142e60226bc7b` ; mêmes fichiers que le premier, `--version`
  « …-20261031-linktest2-njz3 », 96 « # Default: », Ring Riders à deux copies depuis le zip (57 FPS chacune). Pour
  Image borne : `emulateurs\linktest-logs\tools` (`namco_options.py`, `gaelco_switch.py`) et
  `linktest-logs\seeds-gaelco\cab1|cab2` (Tuning Race link 1/2, Tokyo Cop maître/esclave vers 192.168.1.4). Rien de
  commité.
- Troisième build, avec Maximum Heat 3D : `…-20261031-linktest3-njz3-win32.zip`, 19 037 122 octets, SHA-256
  `4530f3ca32ab42d3bcb11c0a39c65651f17386c4ff1f559503b20e442fd96a72`, exe
  `72d2be9d36261bd3acc24c0d72b0482df23bb175e2b180db2f5088aec59d41ea` ; Tuning Race à deux copies depuis le zip
  (60 FPS) ; `sharedLanAddress` vérifié ici (192.168.1.134 choisie parmi les cartes VPN et virtuelles).

### Release 3.0.14 du 31/10 (demande 150)
- Arbre propre, HEAD `8f1a94c` (= origin) ; `version.h` mis le temps du build à 3.0.14, sans `RELEASE_SUFFIX`
  (première release du jour), puis remis par `git checkout` ; MinGW de zéro dans un dossier neuf, les 52
  avertissements de la -5, aucun dans `sdlInput.c`.
- `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261031-njz3-win32.zip`, 18 390 510 octets ; SHA-256 du zip
  `9523e5e13f4edd7919920b6f1ccc7d5729bc48508019b0d9af7678be3d8323af`, de `linuxloader.exe`
  `2022987227ce4cf7da51b42faf2b732000dcf988c98f62c21be38d0a186e5450` ; `ll-deps` et `lang/` comme la -5. Par
  rapport à la -5 : Boost, GearUp et GearDown dans les jeux Namco et Gaelco (demande 149).
- Vérifié depuis le zip extrait dans un dossier vierge : `--version` → « Build: linuxloader-v3.0.14-ffbedition-
  20261031-njz3 FFB Edition » ; `--create config` → 95 « # Default: » ; `--list-games` → 91 jeux ; OutRun 2 en mode
  agent caché : 60 FPS, pièce, retour de force (centrage). La correction 149 n'est pas rejouée avec cet exe (le mode
  agent ignore les manettes, voir 149). Image borne prévenue.

### Boost et vitesses dans les jeux Namco et Gaelco (demande 149)
- Trouvé par Image borne : dans Dead Heat, Dead Heat Riders, Maximum Heat 3D, Nirin, Maximum Tune 3 et 3DX+ (carte N2
  de Namco) et dans les jeux Gaelco (vu sur Tuning Race), les boutons de `Boost`, `GearUp` et `GearDown` du
  `controls.ini` (boutons 7, 9 et 10 de vJoy) n'arrivent pas au jeu. `fixPlayerForAction` (`sdlInput.c`, code
  d'origine) envoie toujours ces trois actions au joueur 2, la convention des jeux Sega, alors que `remapPerGame` les
  met sur le joueur 1 pour ces deux groupes (`deadHeatIo.c` et `gaelcoIo.c` ne lisent que le joueur 1) ; le groupe
  Dead Heat met même celles du joueur 2 à « rien ».
- Corrigé : pour `GROUP_DEAD_HEAT` et `GROUP_GAELCO`, le joueur du `controls.ini` est gardé (une clé sans `P2_` donne le
  joueur 1). Les autres jeux ne changent pas.
- Le mode agent ne le voyait pas : `set` pose l'action directement, et `pollEvents` jette les événements des
  périphériques. Essayé avec un exe de test qui laissait passer ceux des manettes (modification retirée ensuite) :
  Nirin, `controls.ini` du build, vJoy 1 (`GearUp = JOY0_BUTTON_8`, `GearDown = JOY0_BUTTON_9`) ; avant la correction
  les boutons du joueur 1 restent à 0, après ils passent à 128 puis 64 (ses boutons 3 et 4, montée et descente). Pas
  essayé sur un jeu Gaelco (pas de copie locale) ni sur une borne.

### Release 3.0.14 du 30/10, -5 (demande 148)
- Pull : `2755d46..5237912`, la fusion avec upstream 3.0.14, Écran et Agrandissement (145, 146) et la -4 faite en MSVC
  sur ORION (147). Le code est celui de la -4 (seul `NOTES.md` a changé depuis `e2aa045`) : la -5 en est le build
  MinGW, à la demande du propriétaire, dans `emulateurs/releases` sur BERSTETT.
- `version.h` mis le temps du build à 3.0.14 avec `#define RELEASE_SUFFIX "-5"`, puis remis par `git checkout` ; MinGW
  de zéro (MSYS2 `C:\msys64\mingw32`, Ninja, Release) dans un dossier neuf. 52 avertissements, tous dans du code
  d'upstream ou d'avant ; `'scale' is used uninitialized` (`sprSetPrintFont`, `patchResolution.c`) est une fausse
  alerte de GCC (la variable est initialisée, lue par un cast de pointeur).
- `emulateurs/releases/linuxloader-v3.0.14-ffbedition-20261030-5-njz3-win32.zip`, 18 390 508 octets ; SHA-256 du zip
  `206805990d8e39b9d760be13d2aaef68a19ecfe2601db284a72b9aca303b5493`, de `linuxloader.exe`
  `6b0057f33dfff7de9577ad02dd1559b7e86e821771303480b87d258a7d4cbc61` ; `ll-deps` (16 fichiers, `zink/` compris) repris
  de la -2 ; `lang/` du build (`fr.po` à 285 textes). Pas de `controls.ini` dans le zip (comme les autres builds MinGW,
  à la différence de la -4).
- Vérifié depuis le zip extrait dans un dossier vierge : `--version` → « Build: linuxloader-v3.0.14-ffbedition-
  20261030-5-njz3 FFB Edition » ; `--create config` → 95 « # Default: », avec `DISPLAY_INDEX`, `SCALING_FILTER` et
  `BUTTONS_FROM_ONE` ; `--list-games` → 91 jeux ; OutRun 2 en mode agent caché : 60 FPS, pièce prise, retour de force
  (centrage) ; l'erreur GL 1282 de `predrawFilterShader` était déjà là avec la -2. Les autres jeux ne sont pas relancés
  ici. Image borne prévenue.

### Release 3.0.14 du 30/10, -4 (demande 147)
- Arbre propre, HEAD `e2aa045` (= origin) ; `version.h` mis le temps du build à 3.0.14 (le changelog d'upstream) avec
  `#define RELEASE_SUFFIX "-4"` (quatrième release du jour), puis remis par `git checkout` ; MSVC de zéro
  (`msvc-x86`, `--clean-first`).
- `E:\Arcade\emulateurs\dev\release\linuxloader-v3.0.14-ffbedition-20261030-4-njz3-win32-msvc.zip`, 17 313 834
  octets ; SHA-256 du zip `1653df13c28acbe13384f9cff3ec9763c2edfaa4f9d7aaf6a9018526c361945d`, de `linuxloader.exe`
  `f6e129e10e8fd4105b8a0d7542188a090b7d1d9ed38d8341022bbcb337572733`. Par rapport à la -3 de 19h38 : l'exe et les
  deux fichiers de `lang/` changent ; `ll-deps` (16 fichiers, `zink/` compris) et `controls.ini` identiques.
- Vérifié depuis le zip extrait dans un dossier vierge : `--version` → « Build: linuxloader-v3.0.14-ffbedition-
  20261030-4-njz3 FFB Edition » ; `--create config` → 95 « # Default: », avec `DISPLAY_INDEX` et `SCALING_FILTER` ;
  Hummer en agent caché : écran titre, pièce → CREDIT(S) 1, 33,1 ms par image, comme la -3 mesurée juste avant.
- Image borne (Berstett) prévenue : chemin sur ORION et `\\ORION\E$\…`, empreintes, nouveautés depuis la
  20261030-2 (option « sauter les contrôles » d'OutRun, fusion 3.0.14, Écran et Agrandissement), ce qui n'est pas
  vérifié. Message remis, lecture non confirmée (session à distance).

### Écran et filtre d'agrandissement dans Affichage (demande 146)
- « Écran » (`DISPLAY_INDEX`) : les écrans dans l'ordre de SDL, « 1: PHL 325E1 (2560 x 1440) » ; la fenêtre du jeu
  s'ouvre sur celui choisi au prochain lancement (`getTargetDisplayID` d'upstream) ; « Écran 3 (non branché) » pour
  un numéro au-delà. « Agrandissement » (`SCALING_FILTER`) : Lisse (LINEAR) ou Pixels nets (NEAREST), relu à chaque
  image, l'image suit en jeu. Les deux écrits par « Sauvegarder » dans `[Display]`.
- La zone des onglets a maintenant une largeur fixée : la largeur visible moins une barre verticale, 480 au moins.
  Laissée à ImGui, elle gardait pour les textes coupés la largeur d'avant l'arrivée d'une barre verticale : textes
  coupés au bord et barre horizontale (l'onglet Affichage, plus long de deux lignes, dépasse dans le lanceur).
- Essayé dans le lanceur : la liste des écrans (un seul ici), « Pixels nets » choisi puis enregistré
  (`SCALING_FILTER = NEAREST`, `DISPLAY_INDEX = 0`, avec leur « # Default: »).

### Merge avec upstream 3.0.14 (demande 145)
- `lindbergh-loader/linuxloader` `87ffd44` fusionné (`23e0636`, poussé) : passthrough JVS réécrit (PR #41),
  `DISPLAY_INDEX` (écran du jeu), `SCALING_FILTER` (LINEAR/NEAREST), bouton de rechargement de Rambo en JVS émulé,
  shaders GSEvo et OutRun pour Intel/Mesa, viewport d'After Burner Climax sous Windows, `stat64` pour les partages
  NFS, touches du pavé numérique (`KEY_KP_7`, `KEY_KP_PLUS`...) et gâchettes de manette sur des boutons.
- Conflits : configuration (la nôtre, plus `DISPLAY_INDEX` et `SCALING_FILTER`, aussi dans le `linuxloader.ini`
  commenté) ; affichage (notre `blitPresent`, le filtre appliqué à sa copie et à l'image courbée) ; passthrough JVS ;
  lecteur de cartes (notre chemin par le dossier d'écriture, avec le `stat64` d'upstream sous Linux) ; `jvs.c` (les
  deux fonctions) ; After Burner Climax (le détour en double commenté comme upstream).
- Passthrough JVS : la réécriture d'upstream est prise (lecture synchrone, plus de fil de lecture ni de trame vide
  au bout de 200 ms). Son côté Windows n'était pas branché (`initBaseboard` réservé à Linux, un `read()` sur un
  HANDLE) : il ouvre maintenant le port COM par `serialPort.c`, comme les autres cartes (115200 8N1, VMIN 0,
  VTIME 1). À essayer sur une vraie carte ou la paire COM avec le faux boîtier.
- Page Contrôles : une touche du pavé numérique capturée s'écrit `KEY_KP_PLUS`, plus `KEY_Keypad +` (le `+`
  sépare les entrées), et s'affiche sous le nom de SDL ; le `controls.ini` généré prend les mêmes noms.
- `DISPLAY_INDEX` et `SCALING_FILTER` dans la page Affichage : demande 146.

### Molette de la souris dans ImGui (demande 144)
- Déjà prise en charge : le backend SDL3 d'ImGui reçoit `SDL_EVENT_MOUSE_WHEEL` dans le lanceur et en jeu
  (`guiOverlayProcessEvent`), et rien ne la bloque (pas de `NoScrollWithMouse`). Essayée avec des crans envoyés
  par `SendInput` sous le curseur : l'onglet Contrôles du lanceur, et en jeu sur Hummer l'onglet Contrôles et la
  page « Lier » du clavier défilent. Elle ne fait rien hors d'une zone qui défile (boutons du bas, ligne du haut de
  la page des liaisons) ni en mode agent (souris ignorée).

### Retour d'un testeur d'OutRun 2 (demande 143)
- Pédales réglées, retour de force émulé identique à TeknoParrot pour l'herbe, le gravier, les chocs et les frôlements,
  mais aucun rappel : le volant est mou. Lampes : en jeu, en vue 4, le carré rouge et le carré jaune allumés, Start
  éteint en attract ; l'OUTPUT TEST du menu de test allume avec « Driver lamp L » la lampe qu'il a prise pour View 3,
  et avec « Driver lamp R » celle de Start. Cocher « Sauter les contrôles au prochain lancement » : plus de retour de
  force, et les réglages du menu de test (difficulté, type de borne, 15 stages) remis à zéro.
- « Sauter les contrôles » (`SKIP_OUTRUN_CABINET_CHECK`, code d'upstream) : avec la carte servo émulée, le contrôle de
  l'actionneur (`0x08105d88`) est déjà remplacé par `return 1` ; la case n'ajoutait que celui du volant
  (`0x08103eaa`), fonction que le mode émulé corrige d'un octet (`0x0810401b`) : elle fait partie du démarrage de la
  carte, et la sauter laisse le volant sans retour de force. L'option est maintenant ignorée avec la carte émulée
  (ligne de journal), son aide et le commentaire du `linuxloader.ini` neuf disent qu'elle sert à une borne sans
  carte servo. La remise à zéro des réglages n'est pas expliquée sans le jeu (pas de copie d'OutRun 2 sur ce PC) :
  à confirmer chez le testeur qu'elle disparaît avec l'option.
- Rappel : le modèle de la carte suit 8B (force), 87 (centre) et 88 (marche/arrêt), vus en course en mode agent ;
  l'effet `SDL_HAPTIC_SPRING` n'est créé que si le périphérique le déclare, sans repli. Demandé au testeur : les
  lignes « FFB: » de son journal (« Wheel mode (constant=… spring=…) », « Cannot create/update effect ») et le
  périphérique qui reçoit les effets.
- Lampes : les noms de la liste des sorties viennent de la lecture du jeu (demande 118) ; l'OUTPUT TEST fait foi.
  Demandé au testeur : pour chaque lampe de l'OUTPUT TEST, le `lampN` qui passe à 1 dans Tab > Sorties et réseau.
- MSVC compile ; pas d'essai en jeu.

### Release 3.0.13 du 30/10, -2 (demande 142)
- `release.py` n'existe plus (le dossier de travail de sa session a été vidé) : procédure refaite à la main, telle que
  décrite aux demandes 110 et 129. Arbre propre, HEAD `8292427` (= origin) ; `version.h` mis le temps du build à
  3.0.13 avec `#define RELEASE_SUFFIX "-2"` (une release du jour déjà dans `emulateurs/releases`), puis remis par
  `git checkout` ; build MinGW de zéro (MSYS2 `C:\msys64\mingw32`, Ninja, Release) dans un dossier neuf, sans
  avertissement dans les fichiers changés depuis la release du matin.
- `emulateurs/releases/linuxloader-v3.0.13-ffbedition-20261030-2-njz3-win32.zip`, 18,4 Mo ; SHA-256 du zip
  `443274ba2aa213f179667ca1a7e26b85d04b34c212505f342ee9b5fa275386aa`, de `linuxloader.exe`
  `7a30f095976c1b80565f6e2056132e7437f0e44bf2214adf8c4213be9724bcae` ; `ll-deps` repris tel quel de la release du
  matin (le build ne le produit pas) ; `lang/` du build (`fr.po` à 278 textes, en LF). Contenu en plus de la release du
  matin : boutons numérotés à partir de 1 (140), commentaires et valeurs par défaut du `linuxloader.ini` neuf et nom du
  fichier de réglages quand il n'y en a aucun (141).
- Vérifié depuis le zip extrait dans un dossier vierge : `--version` → « Build: linuxloader-v3.0.13-ffbedition-
  20261030-2-njz3 FFB Edition » ; `--create config` → 93 lignes « # Default: » ; `--list-games` → 91 jeux ; OutRun 2 en
  mode agent caché avec cet exe : 60 FPS, pièce, menu du nombre de pilotes, retour de force (centrage). Les autres jeux
  ne sont pas relancés ici. Image borne prévenue (chemin, empreintes, nouveautés, focus de la demande 136 à regarder).

### Commentaires et valeurs par défaut du linuxloader.ini neuf (demande 141)
- Coût : nul à l'exécution (fichier lu une fois, lignes `#` et `;` sautées par `iniParser.c` ; 16,6 Ko au lieu de
  14,4) ; `iniUpdate` garde les commentaires. Le coût est la maintenance, d'où la valeur par défaut tirée du code.
- `createDefaultIni` (`configIni.c`) écrit d'abord en mémoire (`iniOut`, à la place des `fprintf`), puis
  `writeWithDefaults` met « # Default: valeur » au-dessus de chaque ligne `CLE = valeur` : la valeur écrite par le
  générateur, celle de `setDefaultValues` quand elle en vient ; « (empty) » pour une valeur vide ou `""`. Le
  commentaire reste quand la valeur change. Les lignes en commentaire (`#ANALOGUE_1 = …` d'EVDEV) n'en ont pas.
- Les réglages qui partageaient un commentaire en ont chacun un : `CROP_BARREL`, `BARREL_CENTER`, `BARREL_RADIUS`,
  `ID_IP_SEAT_1` et `_2`, `OR2_IPADDRESS` et `OR2_NETMASK`, `IP_CAB1` à `IP_CAB4`, `2SPICY_IP_CAB1` et `_2`.
- Seulement quand le fichier n'existe pas (consigne du propriétaire) : `--create config`, et `settingsUpdate`
  (`guiCommon.cpp`), qui crée le fichier par défaut avant d'y écrire, pour « Sauvegarder », « Sauvegarder pour ce
  jeu », la case OUTPUTS_NETWORK et la case des boutons. `controls.ini` garde `iniUpdate` seul. Les fichiers
  existants, ceux des bornes et du dossier d'écriture compris, ne changent pas.
- Défaut trouvé en essayant : sous Windows, sans `linuxloader.ini` ni dans le dossier de lancement ni dans celui du
  jeu, `readConfig` laissait `filePath` non initialisé (le repli `lindbergh.ini` n'existe que sous Linux) :
  `getConfigFilePath` rendait des octets de pile, et la fenêtre de réglages écrivait un fichier à ce nom
  (« ÐÞÿ ») dans le dossier du jeu. `filePath` part vide : les valeurs par défaut sont lues, et la fenêtre écrit
  `linuxloader.ini` dans le dossier courant du jeu, celui que `readConfig` lit ensuite.
- Vérifié (MSVC) : `--create config` donne les mêmes 93 réglages et valeurs qu'avant, chacun avec un commentaire
  et sa ligne « # Default: », en CRLF. OutRun 2 en mode agent, sans aucun `linuxloader.ini` : `menu outputs on`
  crée le fichier commenté, identique au fichier neuf sauf `OUTPUTS_NETWORK = true`. MinGW non compilé ici.
- Incident d'essai, réparé : les premiers essais ont écrit `OUTPUTS_NETWORK` dans `build-msvc/Release/linuxloader.ini`
  et dans un vieux `linuxloader.ini` d'essai de `games/outrun2spdx/disk0/Jennifer` (lus faute de fichier au lieu
  donné) ; les deux remis à `true` et `false`, leurs valeurs d'avant d'après la taille du fichier (la première) et
  par déduction (la seconde, un fichier d'essai).

### Boutons numérotés à partir de 1 (demande 140)
- Demande du propriétaire relayée par la session « Windows loader Berstett », faite dans windowsloader (`menu.cpp`,
  `g_buttonsFromOne`, non commitée) : même nom, même défaut, pour qu'un réglage serve aux deux loaders. SDL compte les
  boutons à partir de 0 : le premier bouton de vJoy, `JOY0_BUTTON_0`, s'affichait « Bouton 0 », alors que joy.cpl,
  vJoy Feeder et le BFF disent « Bouton 1 ».
- `[Input] BUTTONS_FROM_ONE` (`buttonsFromOne`, `config.c`), vrai par défaut, documenté dans le `linuxloader.ini`
  neuf (`configIni.c`) et écrit par « Sauvegarder ». `describe` (`guiControls.cpp`) affiche « Bouton %d » avec le
  numéro + 1 ; `controls.ini`, la capture, la lecture et les infobulles (chaîne brute) gardent les numéros de SDL.
  Chapeaux et axes inchangés. Aucun fichier à migrer.
- Case « Numéroter les boutons à partir de 1 (comme Windows et vJoy) » sous la liste des périphériques, en jeu et
  dans le picker : écrite aussitôt dans le fichier de réglages lu (`iniUpdate`, comme OUTPUTS_NETWORK), message
  « [Input] BUTTONS_FROM_ONE = …, enregistré dans … » ; infobulle sur les numéros de `controls.ini`.
  `drawControlsTab` reçoit le fichier de réglages. `fr.po` : 278 textes, `msgfmt --check` sans erreur.
- Vérifié : MSVC compile, sans nouvel avertissement ; `--create config` écrit `BUTTONS_FROM_ONE = true` et son
  commentaire. Page pas vue à l'écran (le mode agent n'ouvre pas les réglages) ; MinGW non compilé ici.

### Release 3.0.13 du 30/10 (demande 137)
- Les demandes 133 à 136 commitées et poussées le 29/10 (`26d2ac8`, `b4e656e`, `c9666a4`, notes `43ea464`) ; le guide
  des contrôles (`9186e63`, documentation seulement) l'a été après la release.
- `emulateurs/releases/linuxloader-v3.0.13-ffbedition-20261030-njz3-win32.zip` (30/10, 09:44), 17,5 Mo, build MinGW ;
  SHA-256 du zip `d895d87363320db0846e15f458cdcf5efdde4851e7a305e2def1477f67bc54c8`, de `linuxloader.exe`
  `f1f1d12858753332508d8b3e68a3d1bad6ea8a122e28ebe027bf1f8e3ffb9bae` ; `ll-deps` identique à la 3.0.13 du 28/10
  (16 fichiers) ; `lang/` avec `fr.po`. Contenu : tout ce que portait la 3.0.13 du 28/10, plus les langues en `.po`,
  les colonnes FFB et LINK, les correctifs de Nirin (demandes 128 à 132), « Ajouter » et « Défaut », « Ce que reçoit
  le jeu », OUTPUTS_NETWORK à chaud et le premier plan de la fenêtre du jeu (133 à 136).
- Vérifié le 30/10 depuis le zip extrait : `--version` → « Build: linuxloader-v3.0.13-ffbedition-20261030-njz3 FFB
  Edition » ; l'exe contient les textes des demandes 133 à 136 (il a donc été compilé avec MinGW, que ces demandes
  n'avaient pas encore vu). Pas lancée sur un jeu ici ; Image borne prévenue.

### Sorties réseau à chaud (demande 135)
- Demande du propriétaire relayée par la session « Windowsloader sur Orion » : comme windowsloader (`a1d80fd`,
  `outputs.cpp` et `page_outputs`).
- `netOutputs.c` : le serveur n'était lancé qu'au démarrage du jeu (`netOutputsInit`) et ne gardait les valeurs que
  pendant qu'il tournait. Maintenant : le verrou est créé une fois à l'initialisation, `netOutputsEnable(on)` démarre
  le serveur (ports relus dans les réglages, que la fenêtre a pu changer ; erreur de `bind` gardée, port pris reconnu
  par WSAEADDRINUSE / EADDRINUSE) ou l'arrête de façon synchrone (`mame_stop = 1` en dernier : `running` passe à faux
  sous le verrou avec `stopping`, plus rien n'est mis en file après ; le thread l'envoie puis finit ; clients et port
  fermés). Les lampes et le dernier octet de la carte moteur sont gardés serveur coupé : la liste des sorties les
  montre, et un client qui se connecte après une activation les reçoit après `mame_start`. Le thread compte les
  clients ; `netOutputsGetStatus` donne l'état. WSAStartup une fois, WSACleanup à la sortie ; le verrou n'est pas
  détruit (un fil du jeu peut encore écrire une sortie pendant la sortie du programme).
- Onglet « Sorties et réseau », en jeu : « Envoyer les sorties réseau (OUTPUTS_NETWORK) » en haut, cochée tant que
  le serveur écoute (décochée si le port n'a pas pu s'ouvrir) ; au clic, `switchOutputs` : serveur démarré ou arrêté,
  `[Outputs] OUTPUTS_NETWORK` écrit aussitôt dans le fichier de réglages lu (avec `--write-dir`, sa copie dans le
  dossier d'écriture, comme « Enregistrer ») et le message « [Outputs] OUTPUTS_NETWORK = …, enregistré dans … ».
  Sous la case, l'état : actif (port TCP, clients connectés, annonce UDP), port déjà pris par un autre programme, port
  pas ouvert (erreur N), ou coupé (« Les valeurs ci-dessous sont celles que le jeu donne. », qui remplace la note
  renvoyant au prochain lancement). Dans le picker, la case ne fait que changer le réglage, enregistré par
  « Enregistrer ». Pas de trames d'ouverture de la carte servo à renvoyer comme windowsloader : linuxloader envoie
  les octets tels que le jeu les écrit, et le dernier à la connexion.
- Mode agent : `menu outputs on|off` fait ce que fait la case (`guiOutputsSwitch`, Windows) et répond `ok MESSAGE`
  ou `err MESSAGE` (l'état et où le choix est enregistré) ; sous Linux, `err`.
- Vérifié (MSVC, Hummer Extreme en mode agent, `-c` vers un `linuxloader.ini` d'essai et `--write-dir`, récepteur
  UDP sur 8001 et client TCP sur 8000), 14 points : activation → `ok`, annonce « mame_start = hummer-exttcp =
  8000 », `mame_start` puis les lampes à la connexion, « 1 client(s) » dans l'état ; arrêt → `ok`, `RawDrive`
  puis `mame_stop = 1` en dernier et connexion fermée, port fermé ; réactivation → port rouvert, `mame_start` ;
  port tenu par un autre programme → `err … déjà pris…`, puis `ok` une fois libéré ; argument faux → `err`. Le
  fichier lu (la copie du dossier d'écriture) suit chaque choix, l'original n'est pas touché. La case elle-même
  n'est pas vue à l'écran ; MinGW compilé ensuite par la release du 30/10. Commité en `b4e656e`, poussé.

### Le focus de la fenêtre du jeu au lancement (demande 136)
- Windows ne donne le premier plan qu'au programme dont vient la dernière entrée, ou à celui qu'il a lancé : le jeu est
  lancé par le superviseur (`segabootSupervise`, qui enchaîne jeu et menu de test), lui-même lancé par le frontend ou par
  le picker, qui cache sa fenêtre aussitôt. Sa fenêtre pouvait donc s'ouvrir sans le clavier, et Échap (ExitGame) ne
  lui arrivait pas. Le picker reprenait déjà le premier plan pour lui-même à la fin du jeu (demande 31) ; le jeu, rien.
- `startSDL` (`sdlCalls.c`, Windows, hors mode agent caché) : pendant la seconde de fond noir qui suit `SDL_ShowWindow`,
  à chaque image où la fenêtre n'est pas au premier plan, elle le prend (`AttachThreadInput` sur le fil de la fenêtre
  au premier plan, `BringWindowToTop`, `SetForegroundWindow`, `SetFocus`, comme le picker). Une ligne de journal quand
  il a fallu le prendre : « Game window: in the foreground, taken N time(s) », ou l'avertissement « Windows refused it
  the foreground » s'il n'a pas pu. Chaque programme (jeu, menu de test) passe par là.
- Le picker (`launchGame`) et le superviseur appellent `AllowSetForegroundWindow(ASFW_ANY)` avant de lancer le
  programme suivant : ayant le premier plan (le picker au clic, le superviseur lancé par le frontend), ils en passent
  le droit au jeu, la voie prévue par Windows ; la prise forcée reste pour le cas où il est perdu en route.
- Vérifié (MSVC, Hummer Extreme lancé depuis un processus qui n'est pas au premier plan, avec une console) : la
  fenêtre du jeu a le premier plan dès qu'elle paraît et le garde, avant comme après la correction (bureau inactif :
  Windows ne verrouille pas le premier plan). Le verrou qu'une touche récente pose dans un frontend ne se reproduit
  pas ici sans simuler d'entrée : à vérifier sur la borne, la ligne de journal dira si la prise a servi. Commité en `c9666a4`, poussé, dans la release du 30/10.

### Boutons « Ajouter » et « Défaut », « Ce que reçoit le jeu » (demandes 133 et 134)
- Demandes du propriétaire relayées par les sessions « Refactor BFF (Orion) » et « Windowsloader sur Orion » : faire
  comme windowsloader (`src/hook/menu.cpp`, `binding_row` et `page_controls`).
- Page de liaison d'un périphérique (`guiControls.cpp`), quatre boutons par ligne : « Lier » et « Délier » inchangés ;
  « Ajouter », même capture que « Lier », mais l'entrée rejoint celles du périphérique pour l'action (une seule fois,
  sans tenir compte de la casse), grisé quand le périphérique n'a rien sur la ligne ; « Défaut » remet les entrées du
  périphérique pour cette action telles qu'un `controls.ini` neuf les a, celles des autres périphériques gardées,
  grisé quand ce sont déjà elles (la liste des entrées du périphérique est comparée, pas la ligne), avec l'infobulle
  « Par défaut : … ». « Réinitialiser... » fait de même pour toutes les actions du périphérique. Les valeurs par défaut
  sont lues une fois (fichier temporaire écrit par `createDefaultControlsIni`, comme avant) au lieu de l'être à chaque
  réinitialisation. Comme « Lier », les changements sont écrits dans `controls.ini` à « Fermer » (windowsloader écrit
  à chaque changement).
- « Ce que reçoit le jeu » (page Contrôles, après « Périphériques », en jeu seulement) : `sdlInputGameInputs`
  (`sdlInput.c`) énumère les entrées que lit le jeu (`gJvsMap`, dans l'ordre de la table des actions, système puis
  joueurs 1 et 2, sans ExitGame) avec la valeur qu'il lit (`sdlInputAgentGet`, celle de `get` en mode agent) : après
  liaisons, zones mortes et inversions, ou telle que l'agent la tient. Interrupteur : « appuyé » ou « - » ; voie
  analogique : barre remplie de valeur / `analogueMax` (8 ou 10 bits selon la carte), la valeur écrite dessus ;
  monnayeur : nombre de pièces. Les joueurs sont nommés quand le jeu lit le joueur 2. Rien à modifier : c'est un
  contrôle de bout en bout, du périphérique à ce que lit le jeu.
- Textes : « Add », « Default », « Default: %s », « What the game gets », « pressed » ; `update-translations.sh`
  relancé (xgettext de Git for Windows) et `fr.po` complété : 271 textes, `msgfmt --check` sans erreur (msgmerge
  proposait en approximatif « Quand le jeu s'arrête » pour « What the game gets », remplacé).
- Vérifié : MSVC compile, sans avertissement sur ces fichiers ; `lang/` copié à côté de l'exe. Pas d'essai à l'écran
  (le mode agent n'ouvre pas les réglages), MinGW non compilé ici (pas de chaîne MinGW sur ce PC), mais la release du 30/10 l'a été. Commité en `26d2ac8`,
  poussé.

### Nirin, murs « transparents » (demande 132, en pause)
- Copie de racecab1 dans `games/nirin` (1,65 Go). Trous reproduits en mode agent (RTX 3050, comme Racecab1 qui est
  aussi NVIDIA) : quelques images par tour, des polygones noirs à bords nets sur la route et les murs près de la moto.
  Les captures d'Image borne sur Racecab1 (3.0.13) en ont autant : le défaut n'est pas propre à ce PC.
- Corrigé au passage (vrais défauts, sans effet visible sur les trous) :
  - `gluProject` et `gluUnProject` (`glxBridge.c`) étaient des bouchons qui rendaient 0 : calculs de GLU (vérifiés contre
    `glu32` de Windows, écart relatif 2e-12). Nirin s'en sert pour la matrice du phare (`GetHeadLightMatrix`), les
    traînées des feux arrière et la carte (le trajet du rival en pointillés y apparaît maintenant).
  - Shaders du groupe Dead Heat : les variables locales déclarées sans valeur valent 0, comme les laissait le
    compilateur NVIDIA de l'époque (`map_3rd_pass.frag` additionne dans un `vec4 ret` non initialisé).
  - `GL_CLAMP` des `glTexParameter*` traité en `GL_CLAMP_TO_EDGE`, comme le pilote Linux de NVIDIA (projections du
    phare, des néons et des ombres de Nirin).
  - `pthread_setaffinity_np` réel (`SetThreadAffinityMask`) : Nirin met rendu, séquence et cache de fichiers sur le
    CPU 0. Sans effet sur les trous.
- Mesures (mode agent, une image sur 150, part de noir dans le bas de l'image) : ce n'est ni un shader de matériau
  (peints en rouge : les trous restent noirs), ni les autres shaders du système de matériaux (en vert : idem), ni
  `map_2nd_pass` (en bleu : n'écrit jamais dans l'image), ni les passes et composites d'ombres et de phare, ni les
  ombres sous les véhicules (`clShadowManager::flipScreen` coupé), ni la copie de profondeur (forcée au loin), ni un
  mélange de FBO (journal des FBO : scène 1 ↔ profondeur 4 ↔ lumière 18, scène 2 ↔ 5 ↔ 17, appariements justes). Dans
  les trous, la profondeur de la scène contient la route mais sa couleur est noire.
- Écarté après deux longues courses (20 images chacune, une toutes les 300) : couper le test de champ ne supprime pas
  les trous (images à plus de 0,4 de noir : 6 sans, 2 avec, médianes inversées ; trous visibles dans les deux).
- Premier essai, trompeur (une seule course) : tous les tests de champ (`checkFrustum` de clDrawMeshNorm, clDrawMeshAnim,
  clDrawNode, clDrawNodeAnim, clDrawPrimitives) forcés à « visible » : médiane de noir 0,02 au lieu de 0,07 à 0,18,
  mais il en reste. Piste suivante : ce qui fausse ces tests ici (plans du champ de `clMMVIEW::setFrustum`, `tanf`,
  précision x87 de Windows, ou une course entre threads sur la caméra).
- Aussi écartés : la pile x87 (vérifiée à chaque fin d'image : 0 image avec une pile non vide sur 4 800, mot de
  contrôle 0x037F comme sous Linux ; et chaque fonction de libm importée a son type de retour juste dans les ponts) ;
  l'affinité des threads (les threads créés héritent maintenant de celle de leur créateur, comme sous Linux :
  `pthreadCreate` les crée suspendus et les place) : les trous restent (médiane 0,05). Le test de champ est entièrement
  du code du jeu (plans de `clMMVIEW::setFrustum` depuis le fov, l'aspect `setViewSize`, near et far de `setClip`).
  La profondeur vue dans les trous peut venir de la passe de lumière (FBO 17/18), qui partage la profondeur de la
  scène (tex 4/5) : la passe principale n'aurait pas dessiné la route là.
- Le 28/10 vers 16:10, le pilote graphique a été réinitialisé (LiveKernelEvent 141) pendant un essai avec un relevé
  `glGet*` à chaque tracé, en même temps que les essais de la session Hikaru : depuis, un essai GPU à la fois, quand
  aucune autre session ne s'en sert, sans relevé par tracé.
- Mis en pause à la demande de l'utilisateur ; les interrupteurs de débogage (`LL_NIRIN_EXP`, `LL_NIRIN_FBOLOG`,
  `LL_NIRIN_NOCULL`, `LL_NIRIN_NOSHADOWFLIP`, la vérification x87) sont retirés, les corrections gardées. Pistes non
  essayées : les passes d'après-traitement (`post_effect`, `glow`, traînées et dérapages), qui pourraient peindre du noir
  sur la scène ; comparer avec TeknoParrot sur la borne. `games/nirin` gardé pour la reprise.

### Les langues de l'interface en fichiers .po (demande 131)
- La question « support multilingue, toute l'interface en anglais » : le sélecteur et Tab étaient déjà écrits en anglais
  (les textes du code), le français venait d'une table de 273 paires dans `guiCommon.cpp`. Les fichiers .po remplacent
  la table :
  - `lang/<code>.po` à côté de l'exe, format gettext : msgid le texte anglais, msgstr sa traduction ; lu au démarrage
    par un petit lecteur (`loadPo`) : suites de lignes, échappements, entrées « fuzzy » ignorées comme gettext, contextes
    et pluriels sautés (l'interface n'en a pas), texte vide = anglais. L'en-tête `X-Language-Name` donne le nom de la
    liste (« Français »), sinon le code. Les catalogues restent en mémoire jusqu'à la fin (tr() rend des pointeurs).
  - `[Launcher] LANGUAGE` : `auto` (langue de l'interface Windows, `GetUserDefaultUILanguage` → `fr_FR` puis `fr`),
    `en`, ou le nom d'un .po (`pt_BR` retombe sur `pt.po`) ; `language[16]` au lieu de 8. La liste Langue (Tab >
    Catalogue) : Automatique, English, puis les .po trouvés ; une ligne dit où sont les traductions.
  - Extraction : `xgettext --keyword=tr --keyword=N_` sur `src/loader/gui/*.cpp` et `config/gameOptions.c`. Les textes
    traduits plus tard (tables des options de jeu, des actions des contrôles, des lampes, des cartes, la liste des jeux
    de la résolution interne) sont marqués `N_("...")` (macro vide, convention gettext) pour qu'xgettext les trouve.
    Deux textes avec « % de » portent `// xgettext:no-c-format` (« % o » ressemble à un format printf, msgmerge les
    marquait fuzzy). `scripts/i18n/update-translations.sh` : xgettext, msgmerge, `msgattrib --no-obsolete`, statistiques.
  - `lang/fr.po` construit depuis la table : 11 textes n'existaient plus dans le code (ancienne page des contrôles :
    « Ajouter une entrée », « Zone morte %d »...), retirés ; « Test », « Service », « Boost » ajoutés (identiques).
    266 textes traduits, `msgfmt --check` sans erreur.
  - Au passage : « État », « Résolution native » et les lignes retour de force / link collaient « %s : %s » en dur,
    donc « Status : Working » en anglais ; devenu le texte traduisible « %s: %s » (« %s : %s » en français).
  - `lang/README.md` pour les traducteurs ; CMake copie `lang/` à côté de l'exe (POST_BUILD) ; `release.py` met `lang/`
    dans le zip. La police (Segoe UI) couvre latin, grec, cyrillique, pas le chinois/japonais/coréen.
- Vérifié (MinGW, sélecteur sans jeu, capture de la fenêtre) : `auto` → français (Windows français), `en` → anglais
  (« Status: Working », « Force feedback: Yes »), et un `xx.po` de test avec `LANGUAGE = xx_YY` : repli sur `xx`,
  guillemet échappé et texte sur deux lignes lus, entrée fuzzy, texte vide et entrée obsolète restés en anglais. Le
  lecteur seul, compilé à part sur un .po d'essai : en-tête fuzzy lu quand même, pluriel et contexte sautés sans avaler
  l'entrée suivante, échappements `\t \" \\`, fins de ligne CRLF ; `fr.po` : 266 textes. MSVC compile. La liste
  Langue elle-même n'a pas été vue à l'écran : les clics simulés n'atteignent pas ImGui sans le vrai pointeur (posés
  par PostMessage, Windows envoie aussitôt WM_MOUSELEAVE).

### Retour de force et link dans la liste des jeux et le sélecteur (demande 130)
- `gameData.c` dit ce que le loader fait pour chaque jeu, pour la liste, le sélecteur et l'onglet Options du jeu :
  - `gameDataHasFfb` : la carte servo (émulée par `driveBoard.c` ou la carte d'Initial D 4 et 5, hors serveurs : la
    règle que l'onglet Options du jeu avait, devenue `gameDataHasServoBoard`), la Kickback des jeux Namco (Dead Heat,
    Maximum Heat 3D, Dead Heat Riders, Maximum Tune 3 et 3DX+ ; pas Nirin, une moto), les sorties moteur des Gaelco ;
  - `gameDataHasLink` : les jeux que `[Network]` relie : Initial D 4 Export (Rev B, C, D) et Initial D 5 Export 2.0
    (`ID_IP_SEAT_1/2`), OutRun 2 (`OR2_IPADDRESS`, pas le programme de test), Harley, les quatre Hummer et R-Tuned
    (`IP_CAB1` à `4`), 2Spicy (`2SPICY_IP_CAB1/2`), Race TV (`SRTV_IPADDRESS`). VF5 (réseau d'upstream sous Linux) n'y
    est pas.
  - Harley a le link mais pas le retour de force : sa carte servo n'est pas émulée par défaut.
- `--list-games` : colonnes FFB et LINK (« yes » ou « - ») avant le nom ; en CSV `ffb` et `link` (« yes » ou « no ») ; la
  fin du tableau dit ce qu'elles veulent dire. `--help` mis à jour.
- Sélecteur (et onglet Options du jeu, par la même description) : deux lignes « Retour de force : Oui/Non » et « Link
  entre bornes : Oui/Non » sous les cartes. Vu à l'écran (MSVC) pour OutRun 2 : « Retour de force : Oui », « Link entre
  bornes : Oui ».

### Release 3.0.13 du 28/10 (demande 129)
- Poussé jusqu'à `e961a3e` (la fusion avec upstream et `--seed-dir` l'avaient été par la session `--seed-dir`, en
  `55e3be6`).
- Faite par `release.py`, passé en 3.0.13 (la version d'upstream depuis la fusion), MinGW recompilé de zéro depuis
  `e961a3e` exactement : tout ce que portait la 3.0.12 du 28/10, plus la fusion avec upstream 3.0.13 (VF5, alignement
  de pile, GSEvo, pbuffers en FBO, libsegaapi complète, shaders Race TV et Initial D) et le correctif d'OutRun qui va
  avec, `--seed-dir` / `[Paths] SEED_DIR` (amorçage du dossier d'écriture), `--list-games`.
- `emulateurs/releases/linuxloader-v3.0.13-ffbedition-20261028-njz3-win32.zip`, 18,3 Mo ; SHA-256 du zip
  `4bd295b8f27b978889c914b34e600e1b5891d4aca54bbbd557565a435a5f5166`, de `linuxloader.exe`
  `f631c9e2f863cd0bfeda69a645955d56a9fc6fd9ea351df5a75f5f5a17702906` ; `ll-deps` identique à la 3.0.12.
- Testée depuis le zip extrait dans un dossier vierge : `--version` → « Build: linuxloader-v3.0.13-ffbedition-20261028-njz3
  FFB Edition » ; `--help` montre `--list-games` et `--seed-dir` ; `--list-games` liste les 91 jeux ; `--create
  controls` écrit les pédales du BFF ; OutRun 2 en mode agent caché avec cet exe jusqu'en course (retour de force en
  virage). Les autres jeux ne sont pas relancés depuis la fusion avec upstream (pas de copie locale) : à essayer sur les
  bornes. Pas installée (Image borne prévenue).

### Liste des jeux supportés, `--list-games` (demande 128)
- `linuxloader --list-games` : un tableau, un jeu par ligne, colonnes NOM COURT (le nom de rom, celui du dossier
  d'écriture et de `[Game.<nom court>]`), VERSION (le numéro DVP, ou la version Namco : `US DRIVE`, `NRN100`...),
  EXÉCUTABLE (le fichier que le dossier du jeu contient, celui du mode test pour une entrée de test : `JenTest`,
  `hod4testM.elf`...), CRC32, NOM. `--list-games csv` : la même chose en CSV (`short_name,version,executable,crc32,name`),
  pour les scripts.
- Le CRC32 est celui du fichier entier de l'exécutable d'un dump propre : la liste `cleanElfCRC32` de `mainShared.c`
  n'avait le DVP et le nom du fichier qu'en commentaire ; elle est devenue une table (`cleanElfs` : CRC, DVP,
  exécutable, note), dont l'avertissement « not Clean » se sert comme avant. Plusieurs CRC quand le jeu en a eu
  plusieurs (VF5 Final Showdown Rev B), « - » quand aucun n'est connu (Namco, Gaelco, segaboot, ID4 Rev Z...).
- Indicatif seulement, à la demande du propriétaire : le loader reconnaît un jeu par un CRC partiel de son code
  chargé (0x4000 octets), pas par celui du fichier ; un exécutable patché (TeknoParrot) n'est pas refusé, il reçoit
  seulement l'avertissement. Vérifié : OutRun (ELF des bornes) démarre comme avant, un avertissement.
- L'exécutable de chaque jeu : table `gameElfs` (entrée de `gameData.c` → fichier), tirée des commentaires de la liste
  propre (le fichier de test pour les entrées `_TEST`), complétée pour les jeux qui n'y sont pas, d'après `BILAN.md` :
  `a.elf` (Dead Heat, Maximum Heat 3D, Dead Heat Riders), `exec/a.elf` (Nirin), `main` (Maximum Tune 3 et 3DX+), `car`
  (Gaelco Tuning), `gameport` (Ring Riders, Tokyo Cop), et `id4_serverbox.elf` / `id5_serverbox.elf` pour les serveurs.
  `gameData.c` gagne seulement deux accesseurs (`gameDataCount`, `gameDataAt`), pour garder ses lignes comme upstream.
- MinGW et MSVC ; `--help` mentionne l'option.

### Dossier de modèles du dossier d'écriture (demande 127)
- Demande du propriétaire relayée par la session « Image borne (Berstett) ». Avec `--write-dir`, un fichier du jeu
  était recopié dans `WRITE_DIR\<jeu>` depuis le dossier du jeu à sa première ouverture en écriture. Mais le dossier
  du jeu est commun au solo et au link : les NVRAM propres à une cabine link (LINK ID ou siège réglés au menu de test)
  ne peuvent pas y vivre. Elles sont gardées en modèles à côté de l'exe, rangées comme le dossier d'écriture
  (`saves_link_cab1\outrun2-rev-a\eeprom.bin`, `sram.bin`, `rankingdata\…`, `hummer-ext\…`, `id4-exp-rev-d\…`,
  `id5-exp-20\…`). Jusqu'ici le lanceur link les recopiait par xcopy ; le propriétaire veut que l'émulateur le fasse,
  comme les autres, Build-Config posant le modèle de la cabine dans un dossier en place.
- `--seed-dir PATH` (ou `--seed-dir=PATH`), à défaut `[Paths] SEED_DIR` du même `linuxloader.ini` que `WRITE_DIR`
  (celui à côté du chargeur, avant la copie dans le dossier d'écriture) ; relatif au dossier du chargeur, comme
  `WRITE_DIR`, ou chemin complet. Sans dossier d'écriture : un avertissement, et rien d'autre. Dossier introuvable :
  un avertissement, les fichiers viennent du dossier du jeu comme avant.
- `writeDirEnterGame`, une fois `WRITE_DIR\<jeu>` fait et avant que le jeu ne lise ou ne liste quoi que ce soit :
  `<seed>\<jeu>` (le même nom court que `WRITE_DIR\<jeu>`) est recopié récursivement dans `WRITE_DIR\<jeu>` ; un
  fichier déjà présent n'est jamais remplacé. Une ligne par fichier, « write folder: eeprom.bin seeded from
  <chemin> », puis « seed folder: N file(s) of <dossier> seeded », ou « no <dossier>, nothing to seed » (journal
  `info` : `LL_LOG=info` pour les voir). Recopier tout au lancement plutôt qu'à chaque ouverture : les lectures (le jeu
  lit son eeprom avant de l'écrire) et les listages de dossiers (`rankingdata`) voient le modèle sans autre changement.
- Aussi : `[Paths] SEED_DIR` (vide) avec son commentaire dans le `linuxloader.ini` généré ; `--write-dir` et
  `--seed-dir` dans `--help` (Windows). Linux : sans effet, comme `--write-dir`.
- Essais avec OutRun 2 (`games\outrun2spdx`), mode agent caché, MinGW puis MSVC, `LL_LOG=info` ; modèle :
  `seed\outrun2-rev-a\eeprom.bin` (celui du jeu, un octet changé) et `rankingdata\seedtest.txt` :
  - dossier d'écriture vide, `--seed-dir` : les deux fichiers amorcés, le journal donne leur provenance ; l'eeprom du
    dossier d'écriture est celle du modèle ;
  - relancé, le modèle changé : 0 fichier amorcé, eeprom et témoin inchangés ;
  - sans `--seed-dir`, dossier d'écriture vide : aucune ligne d'amorçage, l'eeprom vient du dossier du jeu, comme
    avant ;
  - `[Paths] WRITE_DIR` et `SEED_DIR = "saves"` dans le `linuxloader.ini` à côté du chargeur : `saves` résolu dans
    son dossier, les deux fichiers amorcés.
- Sur la branche `dev/seed-dir` (worktree `git_linuxloader_seeddir`, partie de `dev/ffbedition` à `baf2d51`, la
  fusion avec upstream non poussée) ; non poussée, pas encore dans une release.

### Merge avec upstream (demande 126)
- Upstream : `lindbergh-loader/linuxloader` (le parent du fork njz3), remote `upstream` ajouté. Un seul commit depuis
  notre base `9aa6e3e` : `4ffa095` du 28/10 (dkeruza-neo), 68 fichiers, +8 784 lignes, changelog 3.0.13 : Virtua
  Fighter 5 sous Windows et en réseau sous Linux, alignement de la pile (distributions récentes, MinGW), GSEvo rendu à
  la résolution choisie, pbuffers en FBO sous Windows (`pbufferEmu.c`), émulation complète de libsegaapi (effets),
  éclairage et flou de Race TV, shader des Initial D, marqueur de Harley, fenêtre de Let's Go Jungle redimensionnable,
  calibration du pistolet de Primeval Hunt gardée, un paquet Mesa figé (`libs/assets/mesa-kisak-pinned.tar`, 24 Mo).
- Fusion dans `dev/ffbedition` (`0b3f5a9`), 15 fichiers en conflit :
  - `glHooks.cpp` : tout le fichier en conflit (nos fins de ligne LF) ; le nôtre gardé, les trois changements
    d'upstream reportés (`bridgeglCopyTexSubImage2D`, `gsevoBleedAlpha` après les textures compressées) ;
  - `filesystemBridge` : `readdir_r` (upstream) et notre `readdir64_r` passent par `bridgeReaddir`, qui liste aussi
    le dossier d'écriture ; le `readdir64_r` d'upstream (lecture Windows directe, entrée remise à zéro en entier)
    retiré ; `linux_dirent64` : la nôtre, compactée comme celle de glibc i386 (276 octets) ;
  - `libcBridge.cpp` : `qsort`, `bsearch` et les gestionnaires de signaux du jeu passent par les trampolines
    d'upstream en MinGW (`force_align_arg_pointer`), par les nôtres (`elfCall`) en MSVC, qui ignore cet attribut ;
    `setlocale` : le nôtre (la locale du processus reste « C »), jamais NULL désormais, pour les 13 catégories ;
    nos traductions de `system()` gardées ;
  - `mathBridge` : notre `div` (MSVC aussi), `difftime`, `ceil`, `floor`, `strto*` ; d'upstream `fabs`, `nextafter`,
    `trunc` ; son `sincos` (`::sincos`, absent de MSVC) retiré au profit du nôtre ;
  - `symbolResolver.cpp` : notre façon de nommer `strchr` et consorts (MinGW et MSVC) ;
  - `glxBridge.c` : les pbuffers d'upstream (`pbufferEmu.c`), notre mémoire NV (jeux Gaelco) gardée ;
  - `sdlCalls.c` : plus de taille maximale (Let's Go Jungle, Primeval Hunt), bascule plein écran pour tous les jeux
    (upstream), avec notre taille de fenêtre au rapport d'aspect et notre taille minimale hors écran ;
  - `libsegaapi.c` : la nouvelle d'upstream, avec notre pause (Tab) et le silence du mode agent (voix maître) ;
  - `CMakeLists.txt` : nos branches MSVC et MinGW ; en MinGW les drapeaux d'upstream (`-mincoming-stack-boundary=2`,
    `-mpreferred-stack-boundary=4`, pile de 4 Mo engagée, `iphlpapi`) ; en MSVC `/STACK:4194304,4194304` aussi ;
  - `filesystemShared.c` : nos ioctl réseau Windows gardés ; macros `LINUX_FD_SET/CLR/ZERO_BIT` remises (upstream
    ne garde que `ISSET`) ; `TCFLSH` va toujours à la servoboard émulée (upstream ne passe plus que FIONREAD aux
    ports série) ; `blitStretching.h`, `eepromSettings.c`, `shaderCache.c` (upstream n'écrit plus les shaders
    patchés) : les deux côtés, ou celui d'upstream.
- Après la fusion : `hooks` est un `int` (upstream), `driveBoard.c` suit ; l'option de jeu « Rendu avec Zink » de
  Primeval Hunt retirée avec le réglage (upstream n'en a plus besoin) ; `readTsc` (HOD4) et une somme sur `void *`
  rendus compilables par MSVC.
- **Plantage d'OutRun au départ de la course** (MinGW et MSVC), trouvé sous cdb : `call [eax-0x6f6f6f70]` en
  `0x08105334`. Upstream a remplacé le saut `e9 1f 00 00 00` en `0x08105317` (qui enjambait le contrôle de la vue
  caméra du retour de force) par un octet `ff` en `0x08105334`, écrit pour l'ELF propre. L'ELF des bornes
  (TeknoParrot, « not clean ») a déjà ce contrôle remplacé par des NOP de `0x08105317` à `0x0810533a` : l'octet en
  faisait un appel. Il n'est plus écrit que sur le code d'origine (pas de `0x90` à cette adresse), pour les deux
  versions d'OutRun (`0x08105334`, `0x081053a0`). À signaler à upstream.
- Vérifié : MinGW et MSVC compilent ; OutRun (mode agent caché) jusqu'en course, rendu complet, retour de force en
  virage (forces constantes jusqu'à ±0,25, rappel, amortisseur), démo et menus comme avant ; banc d'essai de la
  servoboard identique. Le son n'est pas écouté (nouvelle libsegaapi). Les autres jeux ne sont pas relancés (pas de
  copie locale) : Race TV, Initial D et Hummer sont touchés par les correctifs d'upstream. Non poussé.
- Prochaine release : 3.0.13 (`release.py`).

### Release du 28/10 (demande 125)
- Rien de plus à commiter : `origin/dev/ffbedition` était déjà à `8752305` (réponses de la servoboard, pédales).
- Faite par `release.py`, la première du jour (sans suffixe), MinGW recompilé de zéro depuis `8752305` exactement :
  tout ce que portait la 20261027, plus les réponses de la servoboard d'après DRIVEBOARD.md, la capture des pédales
  d'après leur position de repos et les pédales du BFF par défaut (demandes 121 à 124).
- `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261028-njz3-win32.zip`, 18,3 Mo ; SHA-256 du zip
  `fde4d0e228850b011cbbf98d6547978d60d745d9afedc54f36271eeb3e6908f8`, de `linuxloader.exe`
  `f8e79576d526260eaaa5455c73aa309ace49e07a856770a76aabefc0d3c80646` ; `ll-deps` identique à la 20261027.
- Testée depuis le zip extrait dans un dossier vierge : `--version` → « Build: linuxloader-v3.0.12-ffbedition-20261028-njz3
  FFB Edition » ; `--create controls` écrit `P1_Gas = GC0_AXIS_RIGHTTRIGGER, JOY0_AXIS_1_NEGATIVE_SIDE` et
  `P1_Brake = GC0_AXIS_LEFTTRIGGER, JOY0_AXIS_2_NEGATIVE_SIDE` ; OutRun 2 en mode agent caché avec cet exe : la démo,
  `FF`, `81`, `FC` puis le centrage, 601 forces constantes, comme le build de développement. Pas installée sur les
  bornes (Image borne prévenue).

### Pédales : les axes analogiques dans le menu de test (demande 124)
- D'autres utilisateurs disent que leurs pédales ne marchent pas. Vérifié dans INPUT TEST d'OutRun 2 (programme de
  test, `-t`).
- Le jeu : par l'agent (valeurs écrites directement), accélérateur et frein vont de `00H` à `FFH`, `7FH` à
  mi-course ; volant `00H`, `7FH`, `FFH`. Le jeu et la carte JVS émulée lisent donc bien leurs axes. Le mode agent ne
  lit pas les manettes : il ne dit rien du chemin des vraies pédales.
- Le chemin des pédales (SDL, `controls.ini`), essayé en lancement normal avec vJoy (un joystick, comme un volant),
  dans un dossier de travail à part, le `controls.ini` de `build-mingw` intact :
  - liaisons comme la capture de Tab > Contrôles les écrit (`JOY0_AXIS_n`, sans suffixe) :
    - pédale au repos en bas de son axe : `00H` au repos, `FFH` enfoncée, juste ;
    - pédale au repos en haut de son axe : `FFH` au repos, `00H` enfoncée : l'accélérateur à fond sans y toucher ;
    - pédale au repos au milieu : `7FH` au repos, `00H` enfoncée ;
    - volant juste ;
  - liaisons par défaut (pas de `controls.ini`, cas de la release) : volant sur l'axe 0 et frein sur l'axe 2 justes,
    accélérateur sur l'axe 5 : vJoy n'a que 4 axes, il reste à `00H`. Bien des volants n'ont pas d'axe 5, ou pas
    l'accélérateur dessus.
- La cause côté loader : `controlsCaptureEvent` (`guiControls.cpp`) écrit l'axe entier pour une ligne analogique,
  sans regarder où la pédale reposait au début de la capture (`g_capture.joyAxes`, déjà relevé) ; `_INVERTED`,
  `_POSITIVE_SIDE` et `_NEGATIVE_SIDE` ne s'obtiennent qu'à la main (guide des contrôles, demande 118).
- Disposition des bornes, précisée par le propriétaire : le BFF présente l'accélérateur sur Y− et le frein sur Z−,
  chacun de la mi-course (relâché) à 0 (enfoncé) ; le loader doit en faire une pédale de `00H` à `FFH`.
- Corrections :
  - capture (`pedalSuffix`, `guiControls.cpp`) : pour Accélérateur et Frein, le mode vient de la position de repos
    relevée au clic sur Lier : en bas de l'axe l'axe entier, en haut `_INVERTED`, au milieu `_POSITIVE_SIDE` ou
    `_NEGATIVE_SIDE` selon le sens où la pédale part ; sur une manette, les gâchettes restent telles quelles ;
  - barres de la page : la pédale telle que sa liaison la lit (`pedalLevel`), et non plus l'axe brut (une pédale
    inversée bien liée y restait à 100 %, une gâchette à 50 %) ;
  - liaisons par défaut d'un joystick (`controlIniGen.c`) : accélérateur `JOY0_AXIS_1_NEGATIVE_SIDE`, frein
    `JOY0_AXIS_2_NEGATIVE_SIDE` (la disposition du BFF), au lieu des axes 5 et 2 entiers ; un `controls.ini` neuf
    (`--create controls`) les écrit ;
  - guide des contrôles, section Pedals, réécrit.
- Vérifié avec vJoy, lancement normal du programme de test d'OutRun, MinGW (MSVC compilé, pas lancé) :
  - `controls.ini` neuf, disposition du BFF : `00H` au repos, `7FH` à mi-chemin, `FFH` à fond, pour chaque pédale
    et les deux ensemble ; volant `00H`, `7FH`, `FFH` ;
  - capture dans Tab > Contrôles (Lier, puis la pédale vJoy enfoncée et relâchée), pilotée par clics : Y de la
    mi-course à 0 donne « Axe 1 - (pédale) » (`JOY0_AXIS_1_NEGATIVE_SIDE`), Z « Axe 2 - (pédale) » ; barres vides au
    repos, pleines enfoncées ; enregistré, INPUT TEST `00H`, `7FH`, `FFH` ;
  - Rz au repos en haut donne `JOY0_AXIS_3_INVERTED`, Y au repos en bas `JOY0_AXIS_1` ; INPUT TEST `00H`, `7FH`,
    `FFH` dans les deux cas ;
  - une liaison changée ne relit son axe qu'au premier mouvement : un accélérateur que l'ancienne liaison tenait
    enfoncé le reste jusque-là (vu une fois pendant l'essai).

### OutRun 2 avec les nouvelles réponses de la servoboard (demande 123)
- Copie d'OutRun 2 SP SDX depuis racecab1 (`games/outrun2spdx`, 1,49 Go, sans fichiers TeknoParrot), annoncée.
- Démarrage, mode agent caché, MinGW : « Initializing the drive board. Please DO NOT touch the steering wheel. »
  jusqu'à 10 s, la démo à 25 s, pas de « DRIVE BOARD FAULT ». Le jeu (avec les correctifs du loader pour la carte
  émulée) envoie `FF`, `81 30 7F`, `FC 00 20` sans interroger la carte, 10 s de couples alternés (centrage), puis sa
  table de paramètres (`9D`/`9E`) ; le modèle en fait 601 forces constantes.
- Partie : pièce, Start, les menus passent à la fin de leur compte à rebours (l'accélérateur de l'agent ne valide pas
  les choix, cause non cherchée : il va pourtant de `00H` à `FFH` dans INPUT TEST), course atteinte.
- Menu de test, DRIVE BOARD TEST : là, le jeu interroge la carte, `FD` pendant 4 s (images 839 à 1083), le temps de
  la recherche d'index, puis `FA 00 1F`, `83 40 04`, `86 01 02`, `88 00 04` et le centrage, comme le relevé de la
  borne ; « DRIVE BOARD TEST MENU » ensuite (TEST HANDLE, STOP MOTOR, ROLL RIGHT, ROLL LEFT, MOTOR POWER 80 %).
- Hummer, R-Tuned et Race TV pas relancés.

### Test du retour de force d'Initial D 5 (demande 122)
- Copie d'Initial D 5 Export 2.0 depuis racecab1 (`games/id5`, 3,83 Go, déjà sans fichiers TeknoParrot), annoncée à
  Image borne et à windowsloader, avec l'accord du propriétaire.
- Le test (« GAME TEST MODE » > FORCE FEEDBACK, `TCL_MENU_FORCE_FEEDBACK_ID5`) affiche « CHECKING » et des points,
  et appelle à chaque image `cFeedbackSCI::initPolling(temps écoulé)` jusqu'à ce qu'il rende vrai :
  - `initPolling` avance à l'horloge, comme les relevés de la borne : `FF` à 1 s, `FA 00 10` à 2 s, `FD` jusqu'à 3 s,
    `81`/`82` à 4 s, `FC` à 5 s, `FD` à 15 s, `80 00 01` à 16 s, le centrage, `F0` à 21 s, puis à 22 s `80 00 00`,
    `FA 00 1F`, `86`, `85`, et vrai ;
  - il ne lit les réponses (`_sSCI::recv` : `select` sans attente puis `read` de 4 octets) que pour y chercher un
    octet de `0xC0` ou plus, un écho de ses commandes : il recommence alors depuis 20 s et rend vrai à 41 s ;
  - le reste du test n'envoie que `80` et `84` ; `GetRecv_` n'est appelé nulle part.
  Sans réponse, comme dans linuxloader (port jamais ouvert, trames prises à `_sSCI::send`), le test ne bloque donc
  pas, contrairement à Initial D Zero sous windowsloader. Les réponses de `driveBoard.c` n'y changeraient rien (`B0`,
  `90`, aucun octet de `0xC0`) : rien à brancher.
- Essai en mode agent caché (`-t`, vJoy caché), MinGW puis MSVC : « CHECKING.... » et le menu grisé, la séquence
  d'init entière envoyée (de `80 00 00` et `FF` jusqu'à `FA 00 1F`, `86`, `85`), le menu actif environ 21 s après
  l'entrée, curseur sur EXIT. CENTER envoie `80 00 01` et `84 01 00` (couple nul), RIGHT `84 00 68`, LEFT `84 01 18` ;
  le modèle de la carte en fait −0,095 et +0,095 (+ pousse le volant à gauche), ON affiché à chaque fois.
- Initial D 4 pas essayé (pas de copie) : même carte `cFeedbackSCI`, son menu de test est une autre classe.
- La copie locale est repartie à la Corbeille après l'essai.

### Réponses de la servoboard Sega (demande 121)
- Signalé par la session « Driveboard émulation et force feedback (Berstett) », à la demande du propriétaire :
  `driveBoard.c` répondait toujours un octet, alors qu'après `FA 00 10` la vraie carte répond 4 octets à chaque
  trame. C'est ce qui bloquait sur « CHECKING.... » le test du retour de force d'Initial D Zero sous windowsloader,
  corrigé là-bas aujourd'hui. Le propriétaire : DRIVEBOARD.md (BackForceFeeder, section « Sega servoboard ») est
  exact, vérifié sur le matériel ; il suffit pour corriger, sans lire les jeux.
- Écarts trouvés entre l'émulation et le document :
  - un seul octet en toute circonstance ; `FA` ne choisissait rien (réponse `00`), ni statut long `90`/`B0`, ni
    position du codeur `94`/`B4` ;
  - `FF` répondait `00` et laissait la carte « prête » : les `FD` suivants répondaient `00` avant toute recherche
    d'index ; la vraie carte répond à `FF` dans son état d'avant, puis repasse en statuts courts, non initialisée
    (`11`, `B0 00 01`, `B4`) ;
  - `81` (force maximale) répondait `11` comme un reset ;
  - `FC` répondait `44` la première fois seulement, et le `FD` suivant `00` : la recherche était instantanée ; la vraie
    dure 4,03 à 4,06 s (cinq relevés : OutRun, Harley, Hummer, R-Tuned, Race TV), `44` ou `B0 00 04` pendant ;
  - les autres commandes (`82`, `85`, `87`, `88`, `8B`, `9D`, `F0`...) répétaient la réponse précédente ;
  - `FIONREAD` annonçait 1 octet ; `TCFLSH` écrivait à l'adresse que portait son argument (un entier) ;
  - le décodage des effets (`forceFeedback.c`) suivait déjà le document : `80` et son mode court de 240 ms, `81`,
    `83`, `84` centré, `85` fréquence en demi-hertz puis amplitude, `86` (0 gardé comme 1), `87`, `88`, `8B`,
    `9D`/`9E`, `FB`, `FF` aux valeurs par défaut. Ce sont les corrections que windowsloader vient de faire chez lui.
- `driveBoard.c` maintenant :
  - une réponse par commande, dans une file lue par `read` dans la limite de ce que le jeu demande ; `FIONREAD`
    donne ce qui attend ; `tcflush` (crochet Linux, pont Windows) et l'ioctl `TCFLSH` la vident ;
  - le mode de réponse de `FA 00 xx`, valable pour la réponse au `FA` lui-même : `1F` un octet (`00` prête, `11`
    non initialisée, `44` recherche d'index) ; `10` `[90|B0] 00 état somme` (état `01` reset, `04` recherche, `00`
    prête) ; `14` `[94|B4]` et la position du codeur, au centre `0x2000` ; les adresses `00` à `0F` relisent le
    dernier `80` à `8F` (valeurs à froid du document), `1D` le dernier `9D` ;
  - `FF` répond dans l'état d'avant, puis remet la carte à froid ; `FC` lance une recherche de 4,05 s ;
  - file vide : la dernière réponse à nouveau, entière (le correctif d'OutRun, `select()` toujours prêt) ; au passage
    en mode long, les statuts courts non lus sont retirés, comme dans windowsloader ;
  - seules les commandes du premier port (`SERIAL0`) reçoivent une réponse, le seul port lu ; le pilotage de
    l'analogique du volant par les couples d'avant le `80` est inchangé.
- Vérification : banc d'essai (`driveBoard.c` seul, horloge des relevés) qui rejoue les commandes des relevés COMDump
  d'une vraie borne (`BackForceFeeder_master/utils/dump/dumpsrsversrs`) et compare chaque réponse, une réponse par
  commande dans chaque relevé, à partir du premier `FF` (avant, la carte gardait l'état d'une partie précédente) :
  - Initial D 4 Export et Initial D 5 (menu de test et partie), Hummer (deux relevés), OutRun (menu de test),
    Harley (mauvaise init) : toutes les réponses identiques ;
  - OutRun (partie), R-Tuned (menu de test) : une réponse de la fin de recherche (`44` contre `00`), Race TV : trois
    (`B4` contre `94`, il interroge toutes les 15 ms) ; la vraie recherche varie de 30 ms d'un relevé à l'autre ;
  - Harley : l'adresse `00` relue `01 00` en partie, alors que le dernier `80` était `01 01`, sans doute le mode court
    qui lâche ; non émulé (aucun de nos jeux ne la lit) ;
  - R-Tuned (partie) : le relevé a perdu trois réponses (3 734 commandes, 3 731 réponses), d'où un décalage ;
  - cas de lecture : octet par octet en mode long, file vide, `tcflush`, `FIONREAD`, file pleine (16 réponses) : bons.
- Initial D 4 et 5 ne passent pas par `driveBoard.c` : leurs trames sont prises à `_sSCI::send` (`idFeedbackSend`,
  `patch.c`) et leur port n'est jamais ouvert, ils ne reçoivent donc aucune réponse. Le test du retour de force
  d'Initial D 5 n'en a pas besoin (demande 122).
- Les jeux de `driveBoard.c` (OutRun 2 SP, Hummer, R-Tuned, Race TV) n'ont pas été relancés : aucune copie locale.
  Ce qui change pour eux : `FF` répond `11` (Race TV `B4`) comme une carte froide, et la recherche d'index dure 4 s au
  lieu d'être instantanée ; Race TV reçoit maintenant des trames de 4 octets (mode `14`), comme sur la borne.

### Release du 27/10 (demande 120)
- Les quatre commits du choix du périphérique de retour de force poussés (`e543178..2aab762`).
- Faite par `release.py`, la première du jour (sans suffixe), MinGW recompilé de zéro depuis `2aab762` exactement :
  tout ce que portait la 20261026-5, plus `FFB_DEVICE` (liste dans Contrôles, changement en direct, repli sur
  Automatique et reprise au branchement).
- `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261027-njz3-win32.zip`, 18,3 Mo ; SHA-256 du zip
  `cf698da467a2753045c1c6dbc6c76c783ef01e8fae5fa233cac75c0afcf1484a`, de `linuxloader.exe`
  `9b926eecb91af497f732c0d1b2bb1f92b0637d83d3ebc8f3394cfd29da5ff2c7` ; `ll-deps` identique à la 20261026-5.
- Testée depuis le zip extrait : `--version` → « Build: linuxloader-v3.0.12-ffbedition-20261027-njz3 FFB Edition »,
  le nom exact du zip ; `--create config` écrit `FFB_DEVICE = AUTO` dans `[ForceFeedback]`. Pas lancée sur un jeu
  (aucune copie locale), ni installée sur les bornes.

### Choix du périphérique de retour de force (demande 119)
- Demande du propriétaire relayée par la session « Driveboard émulation et force feedback (Berstett) », la même
  dans les autres émulateurs : sur une borne, le volant peut être lu sur un périphérique et le moteur branché sur un
  autre. Jusqu'ici les effets allaient au périphérique du joystick 0 (ou au premier périphérique à retour de force
  trouvé seul, en repli).
- `[ForceFeedback] FFB_DEVICE` : `AUTO` (par défaut, ou vide) garde ce choix ; sinon le nom du périphérique tel que
  SDL le donne (`SDL_GetHapticNameForID`, le nom produit DirectInput sous Windows, celui d'evdev sous Linux), comparé
  sans la casse ni les espaces autour ; le premier branché qui porte ce nom et sait jouer une force constante ou une
  vibration est pris. Un nom absent : ligne WARN et choix automatique. Deux périphériques du même nom ne se
  distinguent pas (le premier). `--set ForceFeedback.FFB_DEVICE=...` le règle pour un lancement.
- `forceFeedback.c` : un seul périphérique cible (`ffbHaptic`) au lieu de `sdlJoysticks.haptics[0]`. Le modèle de la
  carte suit maintenant les trames du jeu quel que soit le périphérique, y compris une manette à vibration, pour
  qu'un volant choisi en cours de partie joue l'état courant. Changement (`sdlFfbSelect`, appelé par la page
  Contrôles) : sous un verrou que le fil FFB prend aussi pour parler au périphérique, effets arrêtés et détruits sur
  l'ancien, créés sur le nouveau, puis le fil FFB renvoie l'état de la carte (en pause tant que les paramètres sont
  ouverts, comme avant). Le fil du jeu ne prend jamais ce verrou.
- Tab > Contrôles > Retour de force : liste « Périphérique » (Automatique, puis les périphériques à retour de force
  branchés ; un nom enregistré absent apparaît grisé « (non connecté) »), en jeu la ligne « Forces envoyées à : … » ;
  « (retour de force) » marque dans la liste des périphériques la manette qui reçoit les effets.
- Essais sur vJoy avec un petit programme qui lie `forceFeedback.c` seul (`ffb_device_test.c`, dans le scratchpad) :
  `FFB_DEVICE = "  vjoy DEVICE "` ouvre « vJoy Device » en mode volant, couple reçu par vJoy (+5039 puis -5039 sur
  ±10000 pour 84 à ±0x40), « vJoy » seul ne correspond pas, un nom absent retombe sur le choix automatique. Première
  manette sans retour de force simulée (Automatique = aucun périphérique) : passer à Automatique arrête et libère les
  quatre effets sur vJoy ; revenir à « VJOY device » les recrée et rejoue l'état de la carte, dont le couple à droite
  reçu entre-temps (-5039). Compilé MinGW et MSVC.
- Page vue dans le sélecteur (MinGW, fenêtre visible) : « Périphérique » propose Automatique et « vJoy Device »,
  le choix est enregistré par Sauvegarder (`FFB_DEVICE = vJoy Device`, ligne retirée ensuite du `linuxloader.ini` de
  `build-mingw`). Le nom de retour de force n'est pas celui du joystick : vJoy s'appelle « Shaul Eizikovich vJoy -
  Virtual Joystick » dans la liste des périphériques et « vJoy Device » en retour de force. Pas essayé dans un jeu,
  ni avec deux vrais périphériques à retour de force (un seul ici).
- Règle du propriétaire pour tous les émulateurs, transmise par la session Flycast (« Multi-Board en thread et non
  process ») : Automatique tant que le périphérique choisi est absent, puis ce périphérique dès qu'il est branché.
  Ajouté : une surveillance des événements SDL (`SDL_AddEventWatch`, sur le fil qui pompe les événements, où SDL met
  aussi à jour sa liste des périphériques à retour de force, avant d'envoyer l'événement) ; à chaque manette branchée
  ou débranchée, le périphérique nommé débranché laisse les effets au choix automatique (« FFB: "…" unplugged »), et
  un périphérique nommé absent jusque-là les reprend dès qu'il apparaît (« FFB: "…" plugged in »), avec l'état
  courant de la carte. Essayé avec le même petit programme et des événements de manette simulés : nom absent, puis
  « vJoy Device » qui « apparaît » à l'événement de branchement (effets créés, couple courant -5039 rejoué), un
  débranchement d'une autre manette ne change rien. Un vrai débranchement n'est pas essayé (il faudrait toucher à
  la configuration du pilote vJoy, partagé avec les autres sessions).

### Lampes d'OutRun 2, guide des pédales (demande 118)
- Retour d'un utilisateur d'OutRun 2 transmis par le propriétaire : pédales relâchées qui accélèrent et freinent,
  pas de retour de force, lampe Start muette alors que View et le bandeau leader marchent comme sous TeknoParrot.
- Lampes, lues dans le jeu : `CabinetLampOn` et `CabinetLampBlink` rangent les lampes dans un octet envoyé par
  `ReadIO` à la carte JVS (`amJvspReqGeneralOutput1`), donc dans `RawLamps` : Start 0x80 (`lamp0`, sortie JVS 1,
  `DispPushStart`, seulement pendant « PUSH START »), changement de vue 0x08 (`lamp4`, `CheckViewChange`), lampes des
  deux pilotes 0x20 et 0x04 (`lamp2`, `lamp5`, qui clignotent ensemble à « Select the main driver »). Nommées dans la
  liste des sorties (`gameLamps`). Celles de Hummer (`clMenuLED`, bits 0x08, 0x10, 0x20, 0x04) restent génériques :
  leur rôle à l'écran n'est pas connu.
- Guide des contrôles : `_POSITIVE_SIDE` / `_NEGATIVE_SIDE` (pédale qui repose au milieu de son axe) et une section
  « Pedals » : regarder les barres de la page Contrôles au repos (50 % : `_SIDE`, 100 % : `_INVERTED`), les flèches
  du clavier liées à `P1_Gas_Digital` et `P1_Brake_Digital` qu'un programme peut tenir enfoncées (cas des bornes, 25/10),
  puis la calibration du jeu (OutRun 2 : CALIBRATION SETTING).
- Retour de force : en émulé, vers le joystick 0 seulement (ligne « FFB: Haptic opened from joystick 0 »),
  OutRun 2 n'envoyant surtout que ressort, amortissement et secousses ; avec les vraies cartes de la borne, « Vraie
  carte sur COMx » pour la carte de pilotage dans Options du jeu > Cartes. Pas vérifié chez l'utilisateur ; la liste
  des sorties avec les nouveaux noms n'est pas vérifiée à l'écran (compilée MinGW et MSVC).

### Décor blanc d'OutRun 2 avec le dossier d'écriture, Hummer en link (suite de la demande 117)
- Release `linuxloader-v3.0.12-ffbedition-20261026-2-njz3-win32.zip` faite à la demande du propriétaire depuis
  `00d0511` (adresses dans le journal des sockets) : SHA-256 du zip
  `fc225520cfba622efff70ed571a2bcf3c10041336da1e1935a83d505b455dcf5`, de `linuxloader.exe`
  `984268b92814681d19292394278c81b809be3d4ada29ef977f5643a7ac83c311`, `ll-deps` identique à la 20261026.
- Décor blanc d'OutRun 2 en course (vu par le propriétaire sur les deux bornes, avec `Jennifer`) : seuls le HUD et
  l'ombre de la voiture dessinés, « OpenGL Error … 1282 (psPredrawPsdShader:2225) » à chaque image. Reproduit ici
  (RTX 3050 et Intel : ni la carte, ni le pilote, ni `BOOST_RENDER_RES`). Un build du 21/10 et un du 24/10 rendaient
  bien… sans dossier d'écriture ; la version actuelle aussi sans lui. La cause : `CreatePresetPsdPixelShader` fait
  `opendir("./shader/fs/psd/")`, puis `chdir` dans ce dossier, et lit chaque programme par son seul nom (`stat`,
  puis `GlFragmentShader_createShaderFromFile`). Avec un dossier d'écriture, le dossier courant est
  `WRITE_DIR\<jeu>` et les chemins relatifs y étaient rattachés à sa racine : le `chdir` vers un dossier qui n'existe
  que dans le dossier du jeu échouait, aucun programme n'était lu, `glBindProgramNV` refusait les identifiants.
  Correction (`writeDirChdir`) : le dossier est fait dans `WRITE_DIR\<jeu>` et le jeu y entre ; le loader garde le
  sous-dossier courant et y rattache les chemins relatifs suivants (`..` compris), lus là puis dans le dossier du jeu.
  Vérifié : course entière avec un dossier d'écriture (une seule erreur OpenGL, comme sans). Les bornes ont un dossier
  d'écriture pour tous les jeux : OutRun 2 seul y était blanc aussi.
- Hummer en link : « Error 1303, There is an error in the LINK ID SETTING » sur les deux bornes (journal d'Image
  borne). Le jeu lance `./check_ip.sh 192.168.1.4` (ou .5) avant son link : le script fait `arping -D` et rend 0
  quand aucune autre machine n'a l'adresse. Le loader ne lançait pas ce `system()` (127, commande introuvable), d'où
  l'erreur. Il rend maintenant 0. Les `bind` de Hummer à chaque `IP_CAB` (seule celle de la borne réussit) sont
  normaux, comme sous Linux. Hummer ne demande pas eth0 : pas de ligne « Link: » pour lui non plus.
- Sega Race TV en link : CABINET ID « 1 (MAIN) » et « 2 (SUB) » (les vrais libellés) ; la SUB reste sur « Searching
  MAIN Cabinet », la MAIN sur son écran d'initialisation. Dans le journal de la MAIN, la socket d'écoute des
  recherches (`SO_BROADCAST`, `SO_REUSEADDR`) échoue à son `bind` : `CConnectSceneObj::EnterCreateMaster` la lie à
  l'adresse de broadcast que donne `SIOCGIFBRDADDR` (192.168.1.255), ce que Linux accepte (la socket reçoit alors
  les broadcasts) et Windows refuse (`WSAEADDRNOTAVAIL`, vérifié ici). Une socket UDP liée à 255.255.255.255 ou à
  une adresse en .255 est maintenant liée à toutes les adresses sur son port, ce qui lui fait recevoir ces
  broadcasts sous Windows. Pas d'essai possible ici sans Sega Race TV ni seconde machine.
- Initial D 4 Export en link : SEAT NUMBER (4e ligne, SINGLE, 1P, 2P) à 1P et 2P ; « Link: … (ID_IP_SEAT_1) » et
  « (ID_IP_SEAT_2) », eth0 lu par le jeu (« LocalHost IPAddr: c0a80104 »). Le siège 2 reçoit les 43 paquets du
  siège 1 puis tombe en « ERROR: 599 », le siège 1 n'appelle jamais `recvfrom`. Le jeu attend ses datagrammes par
  `select` (`cUDPSocket::receiveFrom`, `polling`) et le `select` du loader rendait toujours 0 pour Initial D (ou 1
  sans regarder pour les jeux à carte moteur), sans voir les sockets. Il passe maintenant leurs bits à Winsock :
  les numéros de socket de Windows dépassent 1024, la taille d'un `fd_set` Linux, et le jeu a posé le bit de la
  sienne au-delà, à `nfds - 1` : lu et réécrit là (les bits entre 1024 et lui, de la mémoire voisine, ne sont pas
  regardés). Vérifié sans régression sur OutRun 2 (course, attente du link). `poll` reste un bouchon (Initial D ne
  s'en sert que pour les fichiers).
- Release `linuxloader-v3.0.12-ffbedition-20261026-3-njz3-win32.zip` (faite par `release.py` depuis `098c718`, à la
  demande du propriétaire) : les quatre corrections (décor blanc d'OutRun 2, `check_ip.sh` de Hummer, `bind` sur une
  adresse de broadcast pour Sega Race TV, `select` sur les sockets pour Initial D). SHA-256 du zip
  `fd32935215b7134eb69866d16a90b38dbe95b675f26cac0e686c8e422ea476a0`, de `linuxloader.exe`
  `5644b0975eedffbb026cabe33ece32d633b6927abd0f47d1345605c5de243e8e` ; `ll-deps` identique. Vérifiée depuis le zip
  extrait : `--version` et une course d'OutRun 2 entière avec un dossier d'écriture.
- Posée sur les deux bornes par Image borne (accord du propriétaire). OutRun 2 : course link à deux avec le décor
  complet (racecab1 1er, racecab2 2e). Hummer : plus d'Error 1303, le link passe (paquets de 18 octets entre .4 et
  .5), puis racecab1 plante (0xC0000005) juste après avoir rouvert ses sockets vers les cabines 3 et 4. Cause :
  `nsFileDescriptorUtil::lCheckRead(fd)` pose le bit de la socket dans un `fd_set` de 128 octets sur sa pile
  (`bts`) ; avec un numéro de socket Windows (2404), le bit tombe 300 octets plus loin, dans le cadre de
  l'appelant. Sous Linux une socket a un petit numéro. Correction : les jeux reçoivent des descripteurs de
  socket de 900 à 1023, chacun tenant lieu d'une socket Winsock (`sharedSocketFdNew`, `sharedSocketOf`), traduits
  par toutes les fonctions de socket du pont, `close`, `read`, `write`, `ioctl`, `fcntl`, `select`, `epoll` et
  `getpeername`. Le `select` n'a plus à lire au-delà de 1024. Vérifié sans régression : OutRun 2 (attente du link,
  course), Dead Heat (vérification du link en multicast, attract, partie).
- Avec la -3, Initial D 4 Export tombait en 599 des deux côtés, alors que ses pings d'un octet passaient dans les
  deux sens : le jeu lisait sur des numéros de socket jamais créés (3060, 2996, 2728, 2220 au lieu de 2216, même
  800), ses champs de socket abîmés par ses `FD_SET` sur les grands numéros : même cause que Hummer. Sega Race TV
  se relie (MAIN « 2 PLAYERS GAME CAN BE HELD »).
- Release `linuxloader-v3.0.12-ffbedition-20261026-4-njz3-win32.zip` (depuis `73d53f5`, à la demande du
  propriétaire) : les descripteurs de socket 900 à 1023. SHA-256 du zip
  `f6a7eaaaa3cd7f32f2c55a5fe0dc2cda53a5e2058a6dd72050ceca2c8fca87c8`, de `linuxloader.exe`
  `8c7038188c31c2bb5f4851e6c6a56708a2334f4e2fc5467871e853fca9130a4d` ; `ll-deps` identique. Vérifiée depuis le zip
  extrait : `--version`, attente du link d'OutRun 2 (sockets 900 et 901, diffusions).
- Posée sur les deux bornes par Image borne (accord du propriétaire). Hummer : link en course, même course des
  deux côtés (LAP 1/3, 1P et 2P), plus de plantage ; le propriétaire a vu les deux joueurs. Initial D 4 Export :
  plus d'erreur 599, les deux bornes en démo, sockets en 9xx, pings échangés ; pas encore de partie VS (crédits et
  carte). Initial D 5 : GAME ASSIGNMENTS a SERVER BOX (ON) puis SEAT NUMBER en 5e ligne (SINGLE, A1, A2) ; A1 et
  A2, pas d'erreur réseau, paquets reçus de l'autre borne ; pas encore de partie VS. OutRun 2 et Sega Race TV pas
  refaits avec la -4.
- Release `linuxloader-v3.0.12-ffbedition-20261026-5-njz3-win32.zip` (depuis `cf39439`, à la demande du
  propriétaire) : la -4 plus les lampes d'OutRun 2 nommées dans la liste des sorties et le guide des contrôles
  (rien de changé côté réseau). SHA-256 du zip `be00efdf81b85133f06c57cc39e852f342603972aaa3c9b18850ad0339c832b9`,
  de `linuxloader.exe` `d75efd2855e91e54acfac2980c9533fd1b52b662778d586e73bde2c6291adf6b` ; `ll-deps` identique.
  Vérifiée depuis le zip extrait : `--version`.
- Avec la -4, sans régression : OutRun 2 en course à deux (racecab1 1er, racecab2 2e, voitures 1P et 2P visibles)
  et Sega Race TV en course à deux (MULTI-PLAYER, « 2PLAYERS GAME! ENTRIES 2/2 », même circuit, vu par le
  propriétaire). Le link marche donc pour OutRun 2, Hummer et Sega Race TV ; Initial D 4 Export et 5 sont reliés,
  leur partie VS reste à faire à la borne par le propriétaire (crédits et carte).

### Link d'OutRun 2 essayé sur les deux bornes (suite de la demande 117)
- Release 20261026 posée sur racecab1 et racecab2 par Image borne, avec l'accord du propriétaire (lanceur
  `RunLinuxLoaderLinkGame.cmd`, dossiers d'écriture `linuxloader_link_cab1` et `_cab2`).
- Menu de test d'OutRun 2 : c'est un programme à part, `disk0\JenTest\JenTest`, que le loader ne prend en mode test
  (`-t`, ou relance après Test) que si le jeu s'appelle exactement `Jennifer` (`testModePath`). Le lanceur passait
  `Jennifer_patched` : le jeu repartait, sans menu. Avec `Jennifer`, GAME ASSIGNMENTS réglé : LINK ID 1 et 2,
  TOTAL MACHINE 2, GROUP 1.
- `Jennifer_patched` (programme modifié par TeknoParrot pour un rendu plus grand) n'affichait qu'un quart de la scène
  dans le cadre de 800×480 du loader, à l'écran comme dans `shot` : tous les lanceurs de l'image passent à
  `Jennifer`.
- Résultat : link qui marche. Les deux bornes sortent de la vérification du réseau (`##MODE INIT## SYSTEM`, puis
  `DEST`), racecab2 rejoint la partie de racecab1 (ENTRY, « Entry has been closed… Versus Mode »), choix du parcours,
  du nombre de pilotes et de la boîte, puis course ensemble (1P F50 rouge sur racecab1, 2P jaune sur racecab2).
- Le décor 3D blanc des captures `shot` en course est l'alpha de l'image (presque nul dans le décor), qu'une
  conversion en PNG qui le garde montre comme transparent : convertir en RGB.
- Journal : `bind`, `connect`, `sendto` et `recvfrom` donnent maintenant l'adresse et le port (de l'autre borne pour
  `recvfrom`), et l'erreur Winsock en cas d'échec ; demandé par Image borne pour la suite. Vérifié ici sur OutRun 2
  (TOTAL MACHINE 2) : « sendto … to 192.168.1.255:10600 », « recvfrom … from 192.168.1.107:… », « bind … on
  0.0.0.0:10600 ».

### Link à deux bornes : OutRun 2, Hummer, Sega Race TV, Initial D (demande 117)
- Demande d'Image borne, relayée par le propriétaire : le link entre racecab1 (192.168.1.4) et racecab2 (192.168.1.5),
  /24, même commutateur, pare-feu coupé, plus l'adaptateur VPN de TeamViewer (7.x.x.x/8). Exécutables des six jeux
  copiés seuls depuis le partage pour les lire (scratchpad).
- Comment chaque jeu fait son link (lu dans les exécutables) :
  - OutRun 2 SP SDX : son adresse et son masque viennent de l'EEPROM (`OR2_IPADDRESS`, `OR2_NETMASK`, écrits par
    `setIP`). `nlCbPrepare` en déduit l'adresse de broadcast du sous-réseau et celle des autres bornes : adresse de
    la borne - LINK ID + n, donc des adresses qui se suivent dans l'ordre des LINK ID. `commLink(port)` : une socket
    d'envoi UDP en `SO_BROADCAST`, rendue non bloquante par `fcntl`, vers le broadcast ; une socket de réception liée
    à toutes les adresses sur le même port, lue par un fil.
  - Hummer Extreme : la table de quatre adresses en `0x9C2FE90` (192.168.76.1 à 4 d'origine, remplacée par
    `IP_CAB1` à 4) ; la borne lie sa socket (`SO_REUSEADDR`, non bloquante par `fcntl`) à l'adresse de son LINK ID, et
    envoie en unicast aux autres sur le port 10001. Son adresse doit donc être l'une de celles de son PC.
  - Sega Race TV (`klib::lan`) : `EnterCheckNIC` fabrique `192.168.49.N` (N selon CABINET ID) et règle eth0 dessus ;
    le loader remplace ces adresses par `SRTV_IPADDRESS`. `GetLanParam` lie sa socket à l'adresse d'eth0, le maître
    est cherché par broadcast (`klSearchMaster`), puis connexion TCP. Pas d'appel direct au multicast.
  - Initial D 4 Export (`cStorePairLinkMonitor`) : link entre deux sièges, en unicast : chaque siège envoie à
    l'adresse de l'autre, prise dans une table que le loader remplace par `ID_IP_SEAT_1` et `2` (192.168.37.49 et 50
    d'origine). Initial D 5 : la même chose (table patchée en `0x0833E2DB`).
  - Initial D 4 japonais (Rev B) : pas de cette table ; un réseau à routeur et DHCP (192.168.37.254,
    `seqInitNetwork::tickWaitDHCP`), aucun patch dans le loader, même sous Linux : pas pris en charge ici.
- Trous du loader sous Windows, corrigés :
  - `fcntl(F_SETFL, O_NONBLOCK)` était ignoré pour les sockets : celles du link d'OutRun 2 et de Hummer restaient
    bloquantes. Il passe maintenant par `FIONBIO` (`sharedSocketFcntl`), et `F_GETFL` répond d'après l'état gardé
    (Winsock ne sait pas le dire) ; `FIONBIO` et la fermeture le tiennent à jour.
  - Une socket UDP Windows fait échouer son `recvfrom` suivant par `WSAECONNRESET` quand un de ses datagrammes n'a
    trouvé personne (ICMP port injoignable), ce que Linux ne fait pas : désactivé à la création (`SIO_UDP_CONNRESET`),
    sinon une borne qui envoie avant que l'autre écoute prendrait une erreur.
  - eth0 vu par les jeux (`ioctl SIOCGIFADDR`) : 127.0.0.1 sauf pour Sega Race TV. Maintenant aussi l'adresse de la
    borne pour OutRun 2 (`OR2_IPADDRESS`), Hummer (celle des `IP_CAB1` à 4 qui est au PC) et Initial D 4 Export et 5
    (celle des `ID_IP_SEAT_1` et 2 qui est au PC), quand l'une d'elles est une adresse du PC (essai de `bind`) ; une
    ligne WARN « Link: this cabinet's address is … (clé) » le dit. Sinon rien ne change (127.0.0.1, jeu seul).
  - Le fichier `linuxloader.ini` par défaut explique ces clés.
- Essai ici (OutRun 2, MinGW, mode agent caché, `OR2_IPADDRESS` = l'adresse de ce PC) : TOTAL MACHINE réglé à 2 au
  menu de test, le jeu affiche « CHECKING NETWORK NOW, TOTAL NODES 2, NODE ID 1 », envoie ses diffusions de 1248
  octets et reçoit les siennes, et continue de tourner en attendant l'autre borne. Un vrai link n'est pas possible
  sur un seul PC (une seule adresse réseau, même port) : l'essai à deux bornes revient à Image borne.
- Réglages par borne (`[Network]`, `ENABLE_NETWORK_PATCHES = true` ; racecab1 / racecab2) :
  - OutRun 2 : `OR2_IPADDRESS` 192.168.1.4 / 192.168.1.5, `OR2_NETMASK` 255.255.255.0 ; menu de test, GAME
    ASSIGNMENTS : LINK ID 1 / 2, TOTAL MACHINE 2, GROUP identique (1) ;
  - Hummer Extreme : `IP_CAB1` 192.168.1.4 et `IP_CAB2` 192.168.1.5 sur les deux, `IP_CAB3` et `IP_CAB4` sur des
    adresses libres (celles du fichier par défaut, 192.168.1.4 et 5, sont celles des bornes) ; menu de test, GAME
    ASSIGNMENTS : LINK ID 1 / 2 ;
  - Sega Race TV : `SRTV_IPADDRESS` 192.168.1.4 / 192.168.1.5 ; menu de test, GAME ASSIGNMENTS : CABINET ID MAIN /
    2-SUB (libellés d'après le code du loader, pas encore vus à l'écran) ;
  - Initial D 4 Export, Initial D 5 : `ID_IP_SEAT_1` 192.168.1.4 et `ID_IP_SEAT_2` 192.168.1.5 sur les deux ; menu de
    test, GAME ASSIGNMENTS : SEAT NUMBER 1 / 2.
- Release pour l'essai à deux bornes : `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261026-njz3-win32.zip`
  (faite par `release.py` depuis `97be116` : lampes Namco, Gaelco et JVS bit par bit, liste des sorties, link),
  18,3 Mo ; SHA-256 du zip `e6476774ecb6c5a15b46d3b12dd699a3449e9f4e6f6d0665772e3c545f432a4e`, de `linuxloader.exe`
  `fde22f0a95d3272326d19c80e8b3fd634f7bac4ff176bef2187ad139a9e0722d` ; `ll-deps` identique à la 20261025-4. Vérifiée
  depuis le zip extrait : `--version` (« Build: linuxloader-v3.0.12-ffbedition-20261026-njz3 FFB Edition ») et le
  fichier par défaut. Envoyée à Image borne avec les réglages ; la pose est décidée par le propriétaire.
- Liste des sorties dans les autres émulateurs (demande 116) : sm2-emu, Flycast et Supermodel l'ont faite dans le même
  style, selon le jeu en cours (Supermodel sans valeur dans son lanceur, avec valeurs dans son menu en jeu) ; rien
  n'est commité chez eux, ils attendent l'accord du propriétaire.

### Lampes Namco, Gaelco et JVS bit par bit, liste des sorties (demandes 113 à 115)
- Sorties réseau (`netOutputs.c`, TCP 8000) : `netOutputsSetGpoBit` éteint, allume ou inverse une seule sortie (lampe n
  = bit 7 - n % 8 de l'octet n / 8, comme la sortie JVS n + 1) ; `RawLamps*` et `lampN` partent comme pour les
  écritures par octet, seulement aux changements.
- JVS : `CMD_WRITE_GPO_BIT` (sortie, puis 0 éteindre, 1 allumer, 2 inverser) est transmise ; elle était acceptée sans
  suite.
- Gaelco (`gaelcoIo.c`) : les sorties 0 à 3 de `COMMAND_WRITE_OUTPUT` sont des octets de bits
  (`G3Dintf_ports::setOutBits80000`, `80001`, `80002`), donc `RawLamps` à `RawLamps3` ; le moteur (4 et 5) et le
  vibreur (6) restent sur `RawDrive`. Lu dans les exécutables :
  - Ring Riders : sortie 0, lampes de la cabine sur les bits 0 à 3, sécurité de la plateforme sur le bit 5 ; sortie 1,
    lampes de la cabine sur les bits 7, 2 et 3, impulsions du compteur de pièces sur le bit 5, coupure du son sur le
    bit 0 ; sortie 2, bits 7, 2 et 3 éteints au menu de test ;
  - Championship Tuning Race (`IOFrontal`) : sortie 0 seulement, compteur de pièces sur le bit 0, ampoules
    (`procesaBombillas`) sur les bits 1 et 2, coupure du son sur le bit 3 ;
  - Tokyo Cop, interface ancienne : les mêmes octets écrits sur les ports 0x40 et 0x41 (`set_out_bits_40` et `_41`),
    donc `RawLamps` et `RawLamps1` : sur 0x41 les lampes de la cabine (`enableCabinetLight`) sur les bits 7 (bouton de
    sirène, `luzBocina`, `lamp8`), 2 et 3, le compteur de pièces sur le bit 5 (`lamp10`) ; sur 0x40 la plateforme
    (bits 4 à 7).
- Namco (`deadHeatIo.c`) : les lampes de la cabine sont celles de la carte Kickback. `clKickback::setLamp` et ses
  variantes nommées les rangent dans l'instance, envoyées par le fil de la carte, dont le port reste fermé ici ;
  `n2JvioTxPl` (`setupGOUT`) ne fait que configurer les sorties de la carte N2. Elles sont lues dans l'instance à
  chaque image, avec le ressort et le reste, et deviennent `RawLamps` (`lamp0` la première) :
  - Dead Heat : 7 mots à partir de 0x04 (View, Nitro, PinKey, SheetKey, RingTopKey, RingCenterKey, RingBottomKey),
    allumés quand leur intensité (bits 0 à 3) n'est pas nulle. Le bit 4 est le drapeau que `setLamp` et
    `setLampFloat` prennent avec elle ; il remet aussi un compteur à 0x14 à zéro (le clignotement, semble-t-il) ;
    `clrLamp` efface les deux. Un premier essai qui lisait le bit 4 comme « allumée » donnait toutes les lampes
    allumées au démarrage, puis plus rien ;
  - Maximum Heat 3D : les mêmes à partir de 0x06 ; Dead Heat Riders : 8 mots à partir de 0x04 (View, Nitro, six sans
    nom) ;
  - Maximum Tune 3 et 3DX+ : deux entiers à 0x04 (View) et 0x08 (Intrude, le défi), allumés s'ils ne sont pas nuls ;
  - Nirin : pas de carte Kickback, pas de lampe.
  Seuls les exécutables ont été copiés depuis le partage de racecab1 pour les lire (scratchpad), et Dead Heat en
  entier pour l'essai, remis à la Corbeille ensuite.
- Paramètres, onglet « Sorties et réseau » (en jeu) : un tableau de dix lignes avec barre de défilement et en-tête
  fixe, « Ce que ce jeu envoie » : nom, type, signification, dernière valeur envoyée (« - » tant que rien n'est parti
  ou que les sorties sont coupées). Lignes : `mame_start` (texte), chaque `RawLamps*` (octet) suivi de ses `lampN`
  (0 ou 1) avec leur sens connu, `RawDrive` (octets des trames de la carte servo) pour les jeux qui en envoient,
  `mame_stop`. La liste suit la carte du jeu, comme la description des cartes de l'onglet « Options du jeu »
  (`gameLamps` dans `guiGameOptions.cpp`) ; traduite en français.
- Essais (MinGW, mode agent caché, client TCP sur un port d'essai ; copies locales remises à la Corbeille ensuite) :
  - Tokyo Cop : `RawLamps` et `RawLamps1` ; la lampe de sirène (`lamp8`) clignote, les lampes de cabine 12 et 13
    allumées, le compteur de pièces (`lamp10`) pulse à chaque pièce ;
  - Ring Riders : les lampes de cabine de la sortie 0 (`lamp4` à `lamp7`) en chenillard, `lamp8` qui clignote, le
    compteur de pièces (`lamp10`) aux pièces ;
  - Dead Heat : les 7 lampes éteintes pendant l'attente du link, puis en attract les lampes 0 à 2 allumées tour à tour
    chaque seconde et des salves de clignotements ; en partie, les lampes 4 à 6 changent d'intensité sans s'éteindre.
    Champs lus en mémoire par l'agent (`mem`) : `e001` éteinte, `ef01` pleine intensité, `e301` faible ;
  - Maximum Heat 3D, Dead Heat Riders, Maximum Tune 3 et 3DX+, Championship Tuning Race : offsets lus dans leurs
    exécutables, pas lancés ; aucun jeu connu n'écrit par `CMD_WRITE_GPO_BIT`, ce chemin n'est pas essayé.
  - Liste des sorties : capture de Dead Heat lancé normalement (fenêtre visible, vJoy masqué), onglet « Sorties et
    réseau » en français, défilement jusqu'à `RawDrive` (8) et `mame_stop`.
- Les sessions sm2-emu, Flycast et Supermodel ont reçu, à la demande du propriétaire, la consigne d'afficher la même
  liste dans le même style, selon le jeu en cours.
- Image borne a demandé le link à deux bornes d'OutRun 2, Hummer, Sega Race TV et Initial D 4/5 : sous Windows,
  `eth0Address()` présente 127.0.0.1 à ces jeux, le link ne peut donc pas marcher en l'état ; décision du propriétaire
  attendue.

### Quatrième release du 25/10 (demande 112)
- Faite par `release.py` (procédure de la demande 110) : suffixe « -4 » calculé d'après les trois zips du jour,
  `version.h` à 3.0.12 avec `RELEASE_SUFFIX "-4"` le temps du build puis remis, MinGW recompilé de zéro. Contenu :
  commit `e67aa54` exactement (journal de diagnostic, suffixe du jour, avertissement de copie de réglages périmée, en
  plus de tout ce que portait la 20261025-2).
- `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-4-njz3-win32.zip`, 18,3 Mo ; SHA-256 du zip
  `2b84ce5efb3e277a7848ce30fe2482776f27822f37bc4e4ab2941b87baa97fa1`, de `linuxloader.exe`
  `53200fe39376ecdcf0385a65a35da98b6246a5602424cdddaca5a59f3016525e` ; `ll-deps` identique à la 20261025-3.
- Testée depuis le zip extrait : `--version` → « linuxloader v3.0.12 » et « Build: linuxloader-v3.0.12-ffbedition-
  20261025-4-njz3 FFB Edition », le nom exact du zip ; `--create config`.
- Dead Heat Riders à 1,25 FPS (campagne du 25/10) : non reproduit par Image borne en trois passes (60 FPS, avec et
  sans le relevé FFB de vjoyd, retour de force à 0 ou 100). Le chiffre était lu juste après une capture qui minimise le
  jeu en plein écran : la moyenne du titre englobe la pause. Vitesse à revérifier sans minimiser.

### Suffixe des releases du jour, copie de réglages périmée (demandes 110 et 111)
- Le nom du build (`buildEdition`, titre des fenêtres) porte maintenant le rang de la release dans sa journée, comme
  son zip : rien pour la première, « -2 » pour la deuxième… (`RELEASE_SUFFIX`, vide par défaut). `--version` affiche
  aussi ce nom sur une deuxième ligne (« Build: linuxloader-v…-njz3 FFB Edition »), qui permet de vérifier une release
  sans ouvrir de fenêtre.
- Procédure de release (script `release.py` de la session) : le suffixe est calculé d'après les zips du jour déjà
  dans `emulateurs/releases` ; `version.h` reçoit le temps du build la version du changelog (3.0.12) et, pour une
  deuxième release du jour ou plus, `#define RELEASE_SUFFIX "-N"`, puis il est remis ; build MinGW recompilé de zéro,
  zip, empreintes, `ll-deps` comparé à la release précédente. Le script refuse un arbre de travail modifié.
- Vérifié : build d'essai avec le suffixe « -9 » et la version 3.0.12 → « Build: linuxloader-v3.0.12-ffbedition-
  20261025-9-njz3 FFB Edition » ; build normal → « linuxloader-v2.0.0-ffbedition-20261025-njz3 FFB Edition ».
- Avertissement (`overlaySettings`, `writeDir.c`) : quand la copie de `linuxloader.ini` ou `controls.ini` à la racine
  du dossier d'écriture est plus ancienne que le fichier d'origine à côté du loader, une ligne WARN dit que les
  changements faits à côté du loader ne sont pas lus. Copier un fichier garde sa date (`CopyFileA`) : une copie
  fraîche ne déclenche rien. Vérifié : copies datées de 2020 → une ligne pour chacun des deux fichiers ; mêmes dates →
  aucune.

### Tokyo Cop figé sur les bornes, journal de diagnostic (demande 109)
- Sur les deux bornes, le CONTROLS TEST de Tokyo Cop reste à volant 0, gaz 255, frein ON (et Force 0,50), quels que
  soient les axes ; les autres jeux de course roulent dans la même campagne, avec le même vjoyd. Ces trois valeurs
  sont celles de trois axes SDL au minimum.
- Écarté : les liaisons clavier (essai A/B, aucune touche reçue), un état enregistré (write-dir neuf, sans write-dir),
  le lanceur `.cmd` et l'environnement (lancement direct, aucune variable SDL_* ni LL_*), un fichier propre au jeu,
  un second vJoy (un seul périphérique sur chaque borne), le focus (reproduit ici : jeu minimisé puis restauré).
- Non reproduit ici, avec le dossier de Tokyo Cop copié de racecab1, le `controls.ini` et le `linuxloader.ini` de la
  borne, la release du 25/10 et vJoy placé comme le démon (X, Y, Z au centre) : en mode agent comme en lancement normal,
  le test suit tout (repos 127 / 0 / off, Y = 0 → gaz 255, Z = 0 → frein ON, X = 0,1 → volant 25). Tokyo Cop tourne
  ici aussi sur la carte NVIDIA.
- Journal ajouté, avec `LL_LOG=debug` et `DEBUG_MSGS = true` : chaque événement d'axe de manette ou de joystick
  (« Joy Axis: nom, JOYn axis a = valeur », « Pad Axis: … »), chaque voie analogique JVS écrite par le loader
  (« JVS analogue c = v (P1 Gas) »), et ce que lit un jeu Gaelco (« Gaelco analogue n = v …; JVS 1/2/3 = … », à chaque
  changement et toutes les 600 lectures, de même pour les registres de contacts). Vérifié sur Tokyo Cop.
- Release : `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-3-njz3-win32.zip` (commit `a121e39`, même
  procédure), 18,3 Mo ; SHA-256 du zip `e96e2c82fcba5497a63a3d356d738bb2398454026581e920b1a915224108bbd6`, de
  `linuxloader.exe` `e18578966e12ef6863c175accd35ba647e448e4ddae828ef56ed42c797ffdcef` ; `ll-deps` identique à la
  20261025-2. Sans `LL_LOG=debug` et `DEBUG_MSGS`, elle se comporte comme la 20261025-2. Testée depuis le zip :
  `--version`, lignes Gaelco et JVS présentes sur Tokyo Cop en mode agent.
- Résultat sur racecab1 : SDL ne recevait des axes X, Y et Z de vJoy que −32766 ou +32767, une marche au centre ;
  le jeu lisait fidèlement ce que le loader lui passait, et joy.cpl montrait la même marche. Cause : vjoyd, le
  remplaçant de BackForceFeeder qu'Image borne utilise pour ses campagnes, et non Windows ni le loader. Sa ligne
  `$raw = [int][Math]::Round(1 + [Math]::Max(0, [Math]::Min(1, $v)) * 0x7FFF)` fait choisir à PowerShell
  `Math.Min(Int32, Int32)` : la position est arrondie à 0 ou 1 (0,5 → 0) avant d'être bornée, donc 1 ou 0x8000 envoyé
  à vJoy. Reproduit ici avec son script tel quel (winmm : 2 / 65535 / 65535 pour X à 0,25 / 0,55 / 0,75, contre
  16385 / 36044 / 49152 avec un alimentateur juste), sur un vJoy identique aux bornes (4 axes X, Y, Z, RZ ; 32
  boutons). Correction (à Image borne) : `[Math]::Max(0.0, [Math]::Min(1.0, $v))`. Toutes les mesures de campagne
  pilotées par vjoyd sont donc à refaire ; BackForceFeeder, qui alimente vJoy en service, n'est pas concerné.

### Deuxième release du 25/10 (demande 108)
- Même procédure : build MinGW recompilé de zéro, `version.h` à 3.0.12 le temps du build (fichier remis), zip avec
  `linuxloader.exe` et `ll-deps/`. Contenu : commit `af2871e` exactement (paramètres dans une petite fenêtre, version
  et « FFB Edition » dans le titre, en plus de la correction de la carte d'Initial D de la release précédente).
- `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-2-njz3-win32.zip`, 18,3 Mo ; SHA-256 du zip
  `82584606600fc3b3c46ce31a3dfbeef962995b7e92d2fcc1850d85d4ca28a3ff`, de `linuxloader.exe`
  `699d3afb9ecc710ed6e5320695159c2e0103eae9d992246da7114abe5ba37ac8` ; `ll-deps` identique à la 20261025.
- Testée depuis le zip extrait : `--version` (3.0.12), `--create config`, titre de Tokyo Cop en mode agent :
  « Tokyo Cop [tokyocop] - linuxloader-v3.0.12-ffbedition-20261025-njz3 FFB Edition - FPS: 57.01 ». Le suffixe -2 du
  zip n'y figure pas (le titre se forme de `version.h` et de la date) : l'empreinte de l'exe départage les releases du
  même jour.

### Version et « FFB Edition » dans le titre (demande 107)
- `buildEdition()` (`config.c`) : le nom du package de cette branche, `linuxloader-v<version.h>-ffbedition-<date>-njz3`,
  puis « FFB Edition ». La date est celle de la compilation de `config.c` (`__DATE__`) : celle de la release, qui se
  construit de zéro ; un build de développement montre la date de sa dernière compilation de ce fichier. La version
  vient de `version.h` : 2.0.0 dans un build de développement, 3.0.12 dans une release (la procédure l'y écrit le temps
  du build), donc le titre d'une release est le nom de son zip.
- `formatWindowTitle` l'ajoute après le nom du jeu et son nom court entre crochets (que BackForceFeeder reconnaît,
  inchangé), avant la fréquence d'images : « Tokyo Cop [tokyocop] - linuxloader-v2.0.0-ffbedition-20261025-njz3 FFB
  Edition - FPS: 57.34 », lu sur la fenêtre de Tokyo Cop en mode agent. Toutes les fenêtres de jeu passent par cette
  fonction (GLX, GLUT, SDL 1.2, X11). Le sélecteur : « Lindbergh Loader - linuxloader-v…-njz3 FFB Edition ».
- Au passage, la liste des fenêtres de ce processus montre que Tokyo Cop tourne ici sur la carte NVIDIA (« NVOGLDC
  invisible ») : la carte graphique des bornes n'explique pas son volant figé.

### Paramètres dans une petite fenêtre (demande 106)
- Avant : l'échelle de l'interface ne descendait pas sous la taille propre de la police (1,0 sur un écran normal),
  la fenêtre de paramètres prenait sa taille et sa place à l'ouverture seulement, et ses onglets ne défilaient que
  verticalement. Une fenêtre de jeu réduite après l'ouverture laissait les paramètres hors de vue (entièrement à
  480×360) ; ouverts directement à 480×360, ils débordaient en bas, boutons Enregistrer et Fermer cachés.
- `guiCommon.cpp` : la fenêtre de paramètres ne dépasse jamais celle du jeu (`SetNextWindowSizeConstraints`) et y est
  ramenée à chaque image ; les onglets défilent aussi horizontalement (`ImGuiWindowFlags_HorizontalScrollbar`), les
  boutons restent visibles dessous ; le message d'état passe sous les boutons quand il ne tient pas à côté ;
  `applyScale` descend jusqu'à 80 % de la taille de la police à l'écran (0,65 était illisible).
- Vu dans le sélecteur (Tab), captures de l'écran à 1280×720, 640×480 et 480×360, ouverture puis réduction et
  ouverture directe, release 20261025 contre le nouveau build : paramètres entiers dans la fenêtre, défilement
  vertical et horizontal, boutons en vue. MinGW et MSVC compilent.

### Mesures en course sur la borne, carte d'Initial D (demande 105)
- Captures d'Image borne (`PrintWindow` avec `PW_RENDERFULLCONTENT` ; un jeu en plein écran exclusif se réduit dès
  qu'il perd le focus : sa capture le restaure d'abord). Retour de force reçu par vJoy en course : Gaelco
  Championship Tuning Race, Ring Riders, SEGA Race TV, Tokyo Cop (il rend depuis la -5), Hummer Extreme, Dead Heat
  Riders, OutRun 2 SP SDX, Maximum Heat 3D (en course, 8e, 80 km/h). Les autres attendaient sur des écrans de choix
  (ID5, R-Tuned, WMMT3, 3DX+ : un front de gaz par écran, ou Start pour ID5, ou le minuteur), sur l'écran de la nitro
  (Dead Heat : action `Boost` du joueur 1) ou sur la carte (Initial D 4). Nirin n'a pas de moteur de guidon.
- Initial D 4 Export et Japon : « Waiting for checking Initial D license card ». Le chargement automatique ne met une
  carte que si `idCardFileExists` (`cardReader.c`) trouve un `InidCrdNNN.crd` (ou `InidCardNN.crd`) de la bonne
  taille ; il la cherchait par `stat` dans le dossier courant, `WRITE_DIR\<jeu>` avec un dossier d'écriture, alors que
  la carte est dans le dossier du jeu (relevé sur la borne : `InidCrd000.crd` côté jeu, une carte neuve créée côté
  écriture). Il passe maintenant par `writeDirForRead`, comme les lectures du jeu. Contournement posé par Image borne
  en attendant : la carte du jeu copiée dans `WRITE_DIR\<jeu>`.
- Tokyo Cop : 000 km/h en poursuite ; son CONTROLS TEST montre gaz 255 (Y à 0,2, soit 0,6 en `_NEGATIVE_SIDE`),
  frein ON (Z au centre) et volant en butée. Pas le clavier : un essai A/B avec et sans les liaisons flèches donne le
  même résultat, et aucune touche n'arrive (`DEBUG_MSGS`, seulement l'Alt de l'outil de capture). Non résolu ; piste :
  vJoy est ouvert en manette SDL (« SDL CONTROLLER 0 ») et une liaison `GC0_AXIS_…TRIGGER` lit un axe au repos au
  centre comme une gâchette à moitié enfoncée. Son menu de test : Test tenu environ 1 s (0,2 s est manqué), puis
  `ViewChange` monte, `MusicChange` descend, Start entre.
- Release : `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261025-njz3-win32.zip` (commit `510f4d3`, même
  procédure), 18,3 Mo ; SHA-256 du zip `732190f69bba0fbafff7b9e6e56baf70d6d5dd5a834bd66b6903c9b1e418a205`, de
  `linuxloader.exe` `350580b3a9f9e0ea3d4bf4b9ae407b945f128f433c94b097c2d47c1e7ea43e4b` ; `ll-deps` identique à la
  -5. Testée depuis le zip extrait : `--version`, `--create config` et `--create controls`. Pas d'Initial D 4 en
  local : 25,7 Go libres, sous le seuil de 30 Go convenu avec les autres sessions (Corbeille pleine de leurs jeux).

### Échecs sur la borne : dossier d'écriture et adresse de SEGA Race TV (demandes 103 et 104)
- Diagnostic avec Image borne, release -4 sur racecab1, journaux `LL_LOG=info`. Sans `--write-dir`, WMMT3, Gaelco
  Championship Tuning Race et Ring Riders tournent ; avec, ils meurent. Image borne a coupé le dossier d'écriture
  sur les deux bornes en attendant la correction.
- WMMT3 et 3DX+ : « Library file not found at path: WRITE_DIR\mt3\libCg.so », puis « Unresolved symbol called:
  cgCreateContext ». `sharedDlopen` (`libcShared.c`) passait tout nom par `writeDirForRead`, même un nom nu : le
  fichier n'existant d'aucun côté, il revenait avec le chemin du dossier d'écriture, et ce chemin absolu ne
  correspondait plus à la substitution `libCg.so` -> `Cg.dll`. Comme sous Linux, seul un nom avec une barre est
  maintenant un chemin.
- Gaelco Championship Tuning Race, Ring Riders (et Tokyo Cop, « Unable to open file! », même famille) : « Unable to
  open file (/home/joc2001/joc2003/salidas/base.tex) », puis `exit`. `findLinuxRoot` (`filesystemShared.c`) cherche
  la racine de l'image Linux en remontant depuis le dossier courant, au premier accès fichier ; avec le dossier
  d'écriture, ce dossier est déjà `WRITE_DIR\<jeu>`. La recherche part maintenant du dossier du jeu
  (`writeDirGameFolder`, `writeDir.c`).
- SEGA Race TV : mort vers 42 s après une rafale de `socket`, sans ligne `FATAL`. Le `linuxloader.ini` par défaut
  écrit `SRTV_IPADDRESS = "192.168.1.2"` depuis le premier commit d'upstream ; une adresse qui n'est pas celle du PC
  fait mourir le jeu dans `klib::lan::GetLanParam` (les bornes sont en .4 et .5 ; mes ini avaient le champ vide ou
  127.0.0.1). Le défaut est maintenant vide, et `sharedSrtvAddress` remplace par 127.0.0.1, avec un avertissement,
  une adresse à laquelle aucun socket ne se lie : les ini déjà écrits marchent. Image borne avait aussi vidé le champ
  sur les bornes en contournement.
- Retour de force : chaque jeu journalise « FFB: Haptic opened from joystick 0 (… vJoy …) » puis « Wheel mode » sur
  la borne ; les 40 paquets identiques des trois Initial D ressemblent à la création des effets, les zéros des autres
  à une mesure hors course. À refaire en course, en `BORDERLESS`, avec `vjoy_driver.py` (pédales au centre au départ
  selon la convention des bornes), une fois les deux boîtes « Image incorrecte » de la release -3 fermées à la main.
- Essais sur copies reprises du partage (sans les fichiers FFB Plugin, déplacés par Image borne), en mode agent caché,
  chaque échec d'abord reproduit avec l'exe de la release -4 :
  - Ring Riders avec `--write-dir` : -4 « Unable to open file (…/base.tex) » puis `exit(0)` ; corrigé, MinGW et MSVC,
    « Linux disk image: absolute paths taken in … », attract « INSERT COIN » à 57 i/s, aucune ligne `ERROR`, seuls
    `eeprom.bin` et `sram.bin` écrits, dans le dossier d'écriture ;
  - Maximum Tune 3 avec `--write-dir` : -4 « Unresolved symbol called: cgCreateContext (Caller: 08aeb69a) », comme sur
    la borne ; corrigé, MinGW et MSVC, `ll-deps\Cg.dll` chargé, attract à 60 i/s (le bandeau « Card reader not
    functional » vient du réglage de carte du jeu, il est là aussi sans dossier d'écriture) ;
  - SEGA Race TV avec `SRTV_IPADDRESS = "192.168.1.2"` : -4 meurt à 48 s juste après les sockets ; corrigé, MinGW et
    MSVC, l'avertissement à 41,7 s, puis attract « 1 CREDIT(S) TO START » à 60 i/s au-delà de 100 s ;
  - Tokyo Cop pas essayé ici (même cause supposée que Ring Riders).
- Release : `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-5-njz3-win32.zip` (commit `1c0adde`, même
  procédure), 18,3 Mo ; SHA-256 du zip `0074d584a9a0e67ac0b9462717b1632a0f4cfcf79361b81d7018ddbbc97cfd96`, de
  `linuxloader.exe` `70d23407f45f84e7e705100cd5a617740b4e6c1d5366f158eb2c01c7b6f8e782` ; `ll-deps` identique à la
  -4. Testée depuis le zip extrait : `--version`, `--create config` (`SRTV_IPADDRESS = ""`), Ring Riders avec
  `--write-dir` jusqu'à l'attract.

### Quatrième release du 24/10 (demande 102)
- Même procédure que la demande 97 : build MinGW recompilé de zéro, version 3.0.12 dans `version.h` le temps du
  build (fichier remis), zip avec `linuxloader.exe` et `ll-deps/`. Contenu : commit `5b2f467` exactement.
- `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-4-njz3-win32.zip`, 18,3 Mo ; SHA-256 du zip
  `11fa1132421dc3b3e70386b315065505785bcee33298216339104851f9709016`, de `linuxloader.exe`
  `741ce0e8f300757406a2f658f3654087ace26e3dd4fad03383872914f53720b6` ; `ll-deps` identique à la release -3.
- Testée depuis le zip extrait dans un dossier vierge : `--version`, `--create config` et `--create controls`
  (phrases sur le dossier d'écriture), Dead Heat en mode agent caché avec `LL_LOG=info` (`nsAdrv.dll` au chargeur ELF,
  aucune ligne `ERROR`, attract à l'image 5400, 60 i/s).

### Boîtes système et dossier d'écriture (demande 101)
- Point A de la campagne d'Image borne sur les bornes : Dead Heat laissait une boîte système Windows (image
  incorrecte) devant tout, même après la fin du loader. `nsAdrv.dll`, le pilote son de Namco, est une bibliothèque
  Linux malgré son nom ; `LoadNeededLibrary` (`symbolResolver.cpp`) essaie d'abord en DLL Windows les noms en
  `.dll`, et ce `LoadLibraryExA` sur un fichier ELF levait la boîte avant de revenir au chargeur ELF.
- Deux corrections. `main()` (`mainW.cpp`) appelle d'abord `SetErrorMode(SEM_FAILCRITICALERRORS |
  SEM_NOOPENFILEERRORBOX | SEM_NOGPFAULTERRORBOX)` : une bibliothèque refusée, un lecteur absent ou un plantage
  finissent en ligne de journal et code de sortie, sans fenêtre ; les processus lancés (jeu, menu de test du
  superviseur) héritent du réglage. Et un candidat dont les quatre premiers octets sont `\x7fELF` va au chargeur
  ELF sans passer par `LoadLibrary`, avec la ligne « … is a Linux library despite its name: not loaded as a Windows
  DLL ».
- Point E : avec un dossier d'écriture, les réglages lus sont les copies de ce dossier, et des changements faits à
  côté du loader restaient sans effet. Le `linuxloader.ini` neuf le dit au-dessus de `WRITE_DIR` ; le `controls.ini`
  neuf (`--create controls`, ou créé par la page Contrôles) porte deux lignes de commentaire en tête, avec les fins de
  ligne du fichier (CRLF sous Windows). L'écrivain d'ini ne garde aucun commentaire : un enregistrement depuis la page
  Contrôles les retire.
- Essais : `--create config` et `--create controls` avec MinGW et MSVC (phrases présentes, 105 lignes CRLF sur 105).
- Dead Heat, copie reprise du partage le 24/10 (déjà sans les fichiers FFB Plugin), en mode agent caché avec
  `LL_LOG=info`, MinGW et MSVC : `nsAdrv.dll` passe directement au chargeur ELF (la nouvelle ligne, plus de « Failed
  to load as DLL »), aucune ligne `ERROR`, 60 i/s ; l'attente de liaison d'une borne seule (environ 60 s, déjà connue),
  puis le logo et l'attract « STEP ON THE GAS TO START » vers l'image 5400.

### Axes de vJoy sur la borne, pédales sur un côté de l'axe (demande 99)
- Constat d'Image borne (Sega Race TV, écran INPUT TEST) : volant et accélérateur en tout-ou-rien, frein muet.
  Cause : une entrée physique ne portait que deux liaisons ; un axe qui portait déjà deux liaisons tout-ou-rien
  (`Left`/`Right`, `P1_Steer_Left`/`Right`… sur `JOY0_AXIS_0_NEGATIVE`/`POSITIVE`) rejetait la liaison analogique
  qui suivait, avec « ERROR: Cannot bind more than two actions to axis » dans la sortie d'erreur. Pour un jeu de
  course, seules `[Common]` et `[Driving]` sont lues (pas `[Digital]` : ma première réponse s'était trompée de section,
  corrigée auprès d'Image borne).
- Quatre liaisons par entrée (`MAX_INPUT_BINDINGS`, `sdlInput.h`) : le volant et les directions des menus, une pédale
  et le haut/bas des menus tiennent sur le même axe.
- Mode pédale sur un côté de l'axe : `_NEGATIVE_SIDE` (repos au centre, pédale vers le minimum : le `_NEG` de
  Supermodel, l'accélérateur sur Y- et le frein sur Z- de la convention des bornes) et `_POSITIVE_SIDE`. Valeur 0 au
  centre, 1 au bout de ce côté, l'autre côté compte comme repos ; axes Joystick et Gamepad ; aussi écrit par
  `--create controls` et montré « - (pédale) » dans la page Contrôles. `_NEGATIVE_HALF`, lui, reste la moitié d'un axe
  combiné (deux gâchettes sur une même action) et ne donne rien seul.
- Mesuré par vJoy, OutRun en mode agent (le mode agent ignore les manettes : une aide temporaire les laissait passer,
  retirée), `[Driving]` avec `Left`/`Right` sur l'axe 0 et `Up`/`Down` sur l'axe 1 en plus des entrées analogiques :
  volant 0, 255, 511, 767, 1023 pour X à 0 / 0,25 / 0,5 / 0,75 / 1, Left et Right fermés aux deux bouts ;
  accélérateur `JOY0_AXIS_1_NEGATIVE_SIDE` 0 au centre, 511 à 0,25, 1022 à 0, 0 du côté positif ; frein sur Z de même.
- Release : `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-3-njz3-win32.zip` (commit `01a01b1`), 18,3 Mo ;
  SHA-256 du zip `36a2050657b9792da1b6cff6f820dfe353739ed8e1cf30d0c699bcbed4c045ff`, de `linuxloader.exe`
  `f96e2718e51a1d7b271152f171a3bbd01da3c22ab81454f5016ad88d1536de4a` ; `ll-deps` inchangé. Testée depuis le zip extrait
  dans un dossier vierge : `--version`, `--create config`, OutRun en mode agent.

### Test sous un frontend, menu sur Tab (demande 98)
- **Bouton Test** : AttractPlus lance chaque jeu par `cmd /c start "[nom]" /WAIT Run…Game.cmd` et revient à son menu
  quand le processus lancé se termine. Jusqu'ici, Test faisait quitter le jeu et le loader se relançait en `-t` dans
  un nouveau processus : le processus lancé se terminait, AttractPlus revenait à son menu pendant que le menu de test,
  puis le jeu, tournaient derrière.
- Le processus lancé (hors `--agent`) devient le superviseur (`segabootSupervise`, `mainW.cpp`) : il ne charge pas le
  jeu, il relance le même exe avec les mêmes arguments et `--segaboot-child`, dans un job Windows qui tue les enfants
  s'il est arrêté, attend la fin et lit le code de sortie. Le jeu qui quitte après Test rend `0x5E6A0001` (le menu
  de test ensuite, `-t`), le menu de test qui se termine `0x5E6A0002` (le jeu à nouveau) ; tout autre code (ExitGame,
  fenêtre fermée, plantage) termine le superviseur avec ce code. Au plus deux processus ; les enfants gardent la
  console et les sorties standard du superviseur (une redirection du `.cmd` reçoit tout). Arguments recopiés avec le
  guillemetage de `CommandLineToArgvW` (un chemin finissant par `\`).
- Essayé sur OutRun en fenêtre visible, Test par vJoy : processus lancé vivant de bout en bout ; jeu, puis menu de test
  (« OUTRUN2SP SDX GAME TEST MENU », curseur sur EXIT), puis Test sur EXIT et le jeu relancé (« PRESS START
  BUTTON ») ; arrêter le seul processus lancé arrête aussi le programme en cours (job).
- **Menu** : Tab au lieu de F10 pour les réglages par-dessus le jeu (qui le mettent en pause) et dans le sélecteur,
  comme Flycast, windowsloader et Supermodel (consigne du propriétaire relayée par Image borne). `[Launcher]
  SETTINGS_MENU = false` le coupe (borne publique) : Tab va alors au jeu. Textes et commentaires suivent (F10 → Tab).
  Vérifié à l'écran : Tab ouvre « Jeu en pause - Tab : fermer les paramètres », Tab referme et le jeu reprend.
  `SETTINGS_MENU = false` : vérifié à l'écran une fois l'affichage du PC reconnecté (il était déconnecté pendant
  les deux premiers essais, d'où une fenêtre noire) : Tab deux fois, aucun menu, OutRun continue sa démo.
- Exemple de `WRITE_DIR` aligné sur la convention de l'image : `C:\Racecab\Saves\linuxloader_single`.
- Release : `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-2-njz3-win32.zip` (commit `74fe305`, même
  procédure), 18,3 Mo ; SHA-256 du zip `b3fe1eef1712ddcf2b91b9aeff8064d25a3467880c8d8de57681c16fd2abe029`, de
  `linuxloader.exe` `701b0fd9024ebc499b9949f56d6aba9964d31ef802832c8f7824fb4109544e04` ; `ll-deps` identique à la
  release du matin. Testée depuis le zip extrait dans un dossier vierge : `--version`, `--create config`
  (`SETTINGS_MENU = true`, nouvel exemple de `WRITE_DIR`), OutRun en mode agent.

### Release Windows du 24/10 (demande 97)
- Même procédure que les demandes 19 et 30 : build MinGW Release recompilé de zéro (`build-mingw`, Ninja), version
  3.0.12 de `docs/changelog` écrite dans `version.h` le temps du build (fichier remis ensuite), zip avec
  `linuxloader.exe` et `ll-deps/` (dont `libgcc_s_dw2-1.dll` et `libwinpthread-1.dll` de MSYS2). Contenu : commit
  `c55db17` exactement, rien de local.
- `emulateurs/releases/linuxloader-v3.0.12-ffbedition-20261024-njz3-win32.zip`, 18,3 Mo ; SHA-256 du zip
  `c288d27c87d84effd7958ce859d587edcc782178670787fb2a37474571dfc48f`, de `linuxloader.exe`
  `872cd87c852a4c0731a584a631121d4a57824a42f4a8effc3e41e54c4cfe9ee5`. `--version` dit toujours `v3.0.12` (la
  version d'upstream) : l'empreinte distingue les releases.
- `ll-deps` : une bibliothèque de plus que le 20/10, `libstdc++.so.6.0.14` (Dead Heat Riders) ; les autres fichiers
  sont identiques. Réglages par défaut inchangés (fenêtre, `ASPECT_RATIO = ORIGINAL`, `WRITE_DIR` vide).
- Testé depuis le zip extrait dans un dossier vierge, sans ini : `--version`, OutRun jusqu'au choix du pilote,
  Maximum Tune 3 jusqu'en course (mode agent).
- Comportements à surveiller sur une borne, envoyés à Image borne : Test relance le loader en `-t` dans un nouveau
  processus (le processus lancé se termine), `FULLSCREEN` change la résolution de l'écran (l'ancien plein écran est
  `BORDERLESS`), `ASPECT_RATIO = 4:3`/`16:9` met des bandes noires (l'ancien remplissage est `4:3_STRETCH`), titre de
  fenêtre « titre [nom court] - FPS: n », FFB par défaut pour Initial D 4 Japon et 5, interrupteur Test des jeux
  Namco, F10 inchangé (pause, sans réglage pour le couper).

### Maximum Tune 3 et 3DX+ en MSVC (demande 96)
- Avant chaque course du mode Story, le jeu joue une cinématique temps réel (`clRTMovie`, journal du jeu
  « リアルタイムムービー 2 ») : une période sans course (`clEffStoryType::isRace` faux) dont le rival n'a pas de
  personnage (NONE). Deux défauts s'y cumulaient, l'un propre à MSVC, l'autre commun aux deux builds.
- **`fopen` en mode texte** : `clMovieSystem::Init` ouvre `data/rtmovie/table/MovieTableData.txt` avec `"rt"` (et
  les deux jeux écrivent avec `"wt"`, `"at"` ; Nirin aussi `"at"`). Le loader ajoutait un `b` pour lire les octets tels
  quels (Linux n'a pas de mode texte) : `"rtb"`, que la bibliothèque C de MSVC refuse (`fopen` rend NULL) quand celle de
  MinGW l'accepte. Sans sa table, la cinématique durait 0 image (« 終了フレーム 0 » contre 290), `clRTMovie::End`
  libérait une caméra jamais créée : plantage du thread de course (3DX+ ; MT3 une fois l'autre défaut corrigé). Le
  `t` devient maintenant le `b` (`sharedBinaryMode`, `filesystemShared.c`).
- **Point de départ d'un rival sans personnage** : `CConfigLoader::GetStoryRivalFeature` cherche
  « ECharacter_NONE » dans `data/carconfig/ytConfigStory.txt`, lit jusqu'à la fin, et quand son `sscanf("%d%d%d")`
  de `StartConfig` échoue, affiche un message puis range quand même trois locales jamais écrites. Sur la borne, la
  pile y est anodine ; ici elle garde les restes du loader (des pointeurs lus comme flottants) : MSVC donnait
  (0, 55), MinGW (1,27e12, 1,18e9). D'où le rival à 1e12 m, `CSlit::GetMatrix` sur une normale nulle, et le thread
  de course de MT3 qui bouclait sur un odomètre NaN dans `GetSectInfo_InterArea` (`comiss` + `jb`, toujours pris
  avec NaN). MinGW survivait par chance. Correctif par symbole et motif d'octets (`cmp eax,3 ; je` → `jne` par-dessus
  les rangements), dans les deux jeux (`mt3RivalFeatureFix`, `patch.c`) : la lecture manquée garde les zéros posés en
  tête de fonction.
- Méthode : traceur temporaire sur les fonctions mathématiques du pont (aucun NaN n'y naît, pile x87 propre ; retiré),
  puis cdb sur `CSlit::SetFirst`, `GetFirstPoint`, `GetStoryRivalFeature` dans les deux builds (mémoire du `CSlit` à
  zéro avant `SetFirst` des deux côtés : les allocations sont bien mises à zéro), et le journal du jeu (image de fin).
- Vérifié : MSVC, Maximum Tune 3 (course avec Akio en rival, 95 km/h, 549 forces constantes, cinématique de 290
  images) et 3DX+ (sans lecteur : course, 86 km/h, 539 forces ; avec le lecteur : partie entière, carte écrite) ;
  MinGW, Maximum Tune 3 (course, non-régression).

### Les manques de chaque jeu (demande 95)
- **Maximum Tune 3DX+, cartes** (mode agent, `NO_CARD_READER=false`) : carte neuve donnée par le distributeur au bout
  du compte à rebours de « Do you have a card? », nom, course, carte écrite (`53`) et imprimée ; à la partie suivante
  la carte insérée est lue (« Card data confirmed », nom et voiture de la carte) ; en fin de partie l'écran du
  kilométrage montre le mot de passe, la carte est écrite et imprimée, puis une deuxième partie repart avec elle. Le
  lecteur de MT3 marche donc aussi pour 3DX+, sans changement.
- **Maximum Tune 3DX+, « Jouer sans le lecteur de cartes »** (`NO_CARD_READER`) : sans effet sur 3DX+, qui proposait
  quand même une carte. Ses écrans de carte demandent `clTestMode::isEnableCardDevice` (qui lit le réglage CARD R/W
  lui-même), pas `isNoUseCardDevice` comme MT3. Avec l'option, les deux répondent maintenant comme avec CARD R/W OFF
  (`isEnableCardDevice` rend 0) : course directe en invité (GUEST), aucune commande au lecteur (MinGW).
- **Maximum Tune 3DX+ en MSVC** : menus et écrans de carte, mais la course échoue comme celle de MT3 : le thread de
  course plante (0xC0000005) dans `clRTMovie::End` → `clCamera::Release` sur une caméra nulle, deux fois sur deux.
  Même cause que MT3 en MSVC ; corrigé le 24/10 (demande 96).
- **Dead Heat** (non-régression complète ; recopié : 2,5 Go, fichiers TeknoParrot à la Corbeille) : contrôle du link
  d'une borne seule (environ 60 s), démo, pièces, course à San Francisco à 176 km/h, MinGW et MSVC ; FFB de la carte
  Kickback (224 forces constantes, 17 amortisseurs, 821 rappels au centre) ; menu de test (interrupteur Test
  enclenché : MENU, I/O TEST et son sous-menu, Bas et Start ; Test relâché, le jeu redémarre) ; vJoy : partie menée
  en fenêtre visible, 275 forces constantes et 916 ressorts/amortisseurs reçus.
- **Initial D 5 Export 2.0** (`INITIALD_5_EXP20_SBTS`, recopié : 3,8 Go, fichiers TeknoParrot à la Corbeille) :
  - Retour de force : même carte qu'Initial D 4 (`cFeedbackSCI`, `_sSCI::send`). Le crochet est maintenant posé une
    fois pour tous les Initial D 4 et 5 avec volant (groupes `GROUP_ID4_EXP`, `GROUP_ID4_JAP`, `GROUP_ID5`, à la fin
    de `initPatch`), au lieu de deux versions seulement ; il cherche la fonction par son symbole. Course : 1 520 forces
    constantes, 44 vibrations, l'amortisseur.
  - Son `initialD.ini` n'a plus de `Width` ni de `Height` (retirés par TeknoParrot) : le jeu prend alors 1920×1080.
    À 1360×768 le loader laissait faire : en course le HUD (temps, vitesse, compte-tours, rétroviseur) sortait de la
    fenêtre, et le programme de test (`-t`) ne montrait que la dernière ligne de son menu. La résolution est imposée
    à 1360×768 en jeu à cette taille et dans le programme de test, comme pour Initial D 4 (`id5NativeResolution`
    dans `patchResolution.c`, pour les six versions d'ID5).
  - Essais : course sur le lac d'Akina (HUD complet, 114 km/h), MinGW et MSVC ; menu de test (« GAME TEST MODE »,
    ses 12 entrées, Service pour choisir, Test pour entrer, OUTPUT TEST) ; vJoy : partie menée en fenêtre visible,
    1 604 forces constantes et 579 vibrations reçues.
- **Maximum Tune 3 en MSVC** (course qui se bloque) : cause cherchée ; trouvée et corrigée le 24/10 (demande 96).
  - Le NaN ne vient d'aucune fonction mathématique du pont (traceur temporaire sur leurs entrées et sorties, et sur
    l'état de la pile x87 : vide et sans faute à chaque appel ; retiré).
  - Il naît dans le calcul SSE du jeu : `yt::CSlit::GetMatrix` normalise une normale de longueur nulle. L'objet route
    (`CSlit`) de la voiture rivale, posé par `CSeq::Init` → `CRivalCar::SetFirst` → `CSlit::SetFirst`, a des champs
    absurdes (paramètre 900 289, positions vers 1e13 pour un circuit vers 1,8e7).
  - Sous MinGW aussi, ces champs sont des NaN au premier `GetMatrix`, mais la course continue. Même chapitre des
    deux côtés (Series01, départ KgDaikoku_In) ; le point de départ de la rivale diffère (MSVC : 2 560 000, 0, 55 ;
    MinGW : 2 077 730, 1,3e12, 1,2e9), calculé par `CSlit::GetFirstPoint` depuis l'odomètre du joueur et le décalage
    de `GetSeqStartOfs_StoryRival` (`data/carconfig/ytConfigStory.txt`). Piste suivante : la lecture de ce fichier et
    de `/tmp/ytCarryover.txt` (absent ici), ou une donnée du joueur non initialisée.
  - Au passage : la build MSVC écrit les exposants comme glibc (`1.516e+07`), MinGW (msvcrt) avec trois chiffres
    (`1.516e+007`).

### R-Tuned et Initial D 4 Japon terminés (demande 94)
- R-Tuned (`games/rtuned/dsr`, recopié : 972 Mo, fichiers TeknoParrot à la Corbeille) : le plantage MSVC au démarrage
  ne revient plus (6 démarrages et 2 courses sans erreur) ; c'était sans doute la même cause que chez Dead Heat,
  de la mémoire neuve non mise à zéro, corrigée depuis (`malloc` et `operator new` du jeu à zéro). Mode agent :
  démo, pièces, choix de la voiture, course entière, FFB (amortisseur, couple, auto-centrage), menu de test.
  vJoy : course à Hong Kong jusqu'à 107 km/h, forces constantes et ressorts reçus.
- Initial D 4 Japon (Rev B, `games/initiald4/id4.elf`, 3 Go) : sa carte servo n'était pas émulée par défaut, d'où
  pas de FFB. Les trames de `_sSCI::send` vont maintenant au modèle de la carte, comme pour l'Export
  (`idFeedbackInstall`, `patch.c`). Mode agent : course avec 3 080 forces constantes et 35 vibrations.
  vJoy : carte de joueur lue, course sur l'Akina mouillé de 96 à 122 km/h jusqu'à « TIME IS UP », 939 forces
  constantes et 163 vibrations reçues.
- Le port série par défaut (`/dev/ttyS0`, quand aucune vraie carte n'est choisie) n'est plus signalé comme une
  erreur : le port reste fermé, comme avant le passthrough.

### Maximum Tune 3 par vJoy, et Maximum Tune 3DX+ (demande 88)
- MT3 n'avait aucune entrée hors mode agent : il n'appelle jamais `SDL_PollEvent` (ses entrées sont celles de la carte
  N2) et son échange d'images (pilote NVIDIA intégré, `admBridge.c`) ne faisait que `SDL_PumpEvents` ; les manettes,
  le clavier et F10 n'étaient donc pas traités (le mode agent les traite lui-même). `admSwapBuffers` appelle
  maintenant `pollEvents`. Test vJoy : pièces, menus à l'accélérateur, Story, course jusqu'à 120 km/h en balayant le
  volant, retour de force vers vJoy (forces constantes, ressort, amortisseur).
- Maximum Tune 3DX+ (Japon, CRC `0x85A0E7AB`, `WANGAN_MIDNIGHT_MT3DX`) : même moteur que MT3, avec ses symboles ;
  l'affichage et le son de MT3 sont trouvés par symbole. Carte N2 et Kickback : mêmes champs, adresses
  relevées (table `maximumTune3dx` de `deadHeatIo.c`). `clSerialN2` a un champ de plus (descripteur à +8, port à
  +0x10) : le lecteur de cartes trouve ses fonctions par symbole et prend les décalages du jeu.
- Copie de MT3DX+ : ses liens symboliques Linux sont devenus des fichiers vides (`libso/libboost_*-1_36.so.1.36.0`,
  0 octet ; chez MT3 c'étaient de petits fichiers texte). Le chargeur de bibliothèques prend alors le même nom sans
  ses numéros de version (`...-1_36.so`, `symbolResolver.cpp`).
- Son `data/config.lua` dit `JAMMA = FALSE` (le clavier au lieu de la carte N2 : réglage de TeknoParrot) : les pièces
  passaient, pas l'accélérateur ni le volant. Les trois branches qui lisent ce réglage (`clMain::init` et les deux
  `clMain::clMain`) prennent celle de la carte (`patch.c`), sans toucher aux fichiers du jeu.
- Menu de test : la permission que donne le démarrage (`clMain` +0x19, mise par `seqBoot`) a disparu quand la démo
  tourne (MT3 la garde ; cause non trouvée), et la démo (`seqAtructMovie`) ignorait Test ; elle le prend sans elle.
  Navigation : Service et Test tenus environ 15 images.
- Essais : démarrage (contrôle des cartes, liaison entre bornes 300 s au premier démarrage seulement), démo, pièces,
  écrans de carte, constructeur, voiture, couleur, boîte, nom, mode Story, course sur la Daikoku Line ; FFB (ressort,
  amortisseur, couple) ; vJoy : course de 50 à 119 km/h, 611 forces constantes et 1 439 ressorts/amortisseurs reçus ;
  menu de test et « ゲーム設定 ». Le lecteur de cartes répond à ses commandes de démarrage ; l'insertion d'une carte
  n'est pas encore essayée sur ce jeu.
- MT3 : en fin de course le jeu imprime et écrit la carte (`53`), enregistrée ; l'éjection de fin de partie pas vue.

### Lecteur-imprimante de cartes de Maximum Tune 3 (demande 82)
- `clCardPrinter` sur `clSerialN2` port 2 (`/dev/ttyM2`) : trame de commande (STX, longueur, commande, trois zéros,
  paramètres, ETX, BCC), ACK, puis ENQ et réponse (commande, R position de la carte, P résultat, S travail, données) ;
  S '3' = occupé (nouvel ENQ 12 images plus tard). `n2CardPrinter.c` remplace `open`, `close`, `send` et `receive` de
  `clSerialN2` (les autres ports restent fermés : `deadHeatIo.c` ne s'en charge plus pour MT3).
- Sous-commandes vues dans le jeu : `10` init, `20` état, `B0 2` contrôle du distributeur (au démarrage) et `B0 1`
  carte neuve dans le lecteur (avant `B0 2` : « 2 » n'est qu'un contrôle), `33 2 1 6` lecture qui attend la carte du
  joueur, `33 0 1 6` lecture de la carte en place, `53 0 m 6` écriture des trois pistes (207 octets), `78`/`7C`
  impression, `80` éjection, `40` annulation.
- Piège : P '3' est une carte bloquée (E53 « Card jam » après trois essais), pas « pas de carte ». La lecture qui
  attend la carte répond « pas de carte, sans erreur » (R, P, S à '0') et reste en attente ; le jeu la sonde par de
  simples ENQ (`requestInsert` → `sendReadEnq`) jusqu'à la carte ou à l'annulation (`40`, fin du compte à rebours ou
  NO). Une réponse « occupé » sans fin l'empêchait d'annuler.
- `CardRW` de `testmode.lua` : 0 = ON, 1 = OFF (`isNoUseCardDevice`), 2 = sans lecteur (`isWithOutCardDevice` : le
  lecteur n'est même pas servi). Remis à 1 (OFF) dans la copie locale après les essais.
- Essais en mode agent : CARD CHECK OK ; achat d'une carte, création du joueur, impression, écriture enregistrée dans
  `Card_01.crd` ; à la partie suivante la carte est relue (« Card data confirmed »). La carte créée reste dans
  `games/mt3/Card_01.crd`.

### Cartes réelles sur un port série : passthrough (demandes 83 et 85)
- Page « Options du jeu », partie « Cartes » (même présentation que windowsloader, convenue avec lui) : une ligne par
  carte d'un port série du jeu, « Émulée » ou « Vraie carte sur COMn » parmi les ports que Windows connaît
  (QueryDosDevice, relus toutes les 2 s), au prochain lancement. Carte moteur du volant (`/dev/ttyS0` :
  `EMULATE_DRIVEBOARD`, `SERIAL_1_PATH`), carte de mouvement d'OutRun SP SDX (`/dev/ttyS1` : `EMULATE_MOTIONBOARD`,
  `SERIAL_2_PATH`), carte JVS (`EMULATE_JVS`, `JVS_PATH`). Les clés sont celles de `[Emulation]` et `[Paths]`, écrites
  dans `[Game.<nom court>]` (pour ce jeu seulement) ; « COM12 » ou « \\.\COM12 » acceptés, « COM12 » écrit.
- `hardware/lindbergh/serialPort.c` (Windows) : l'ouverture par le jeu de son port série devient celle du port COM
  (descripteur du runtime C) ; son `tcsetattr` règle vitesse (codes Bxxx), taille, parité, bits de stop et contrôle de
  flux ; ses lectures suivent `VMIN`, `VTIME` et `O_NONBLOCK` (COMMTIMEOUTS) ; `select`, `FIONREAD`, lignes du modem,
  `tcflush`, `tcdrain`, `fcntl` F_GETFL/F_SETFL. E/S « overlapped » : sans elles Windows sérialise ReadFile et
  WriteFile sur un même port, et une lecture en attente (le fil JVS) retardait les écritures du jeu de plusieurs
  secondes. Sous Linux le jeu ouvre le périphérique lui-même, comme avant.
- JVS direct (`passthrough.c`) porté sous Windows (fil de lecture, section critique). Corrigé au passage : une trame
  vide « pas de réponse » publiée avant la réponse de la carte (le jeu la prenait pour celle-ci : « JVS I/O board does
  not fulfill the game spec ») ; chaque requête efface la trame en attente, et la trame vide n'est publiée qu'après
  200 ms sans réponse.
- Le second port d'OutRun passe à une vraie carte même quand la carte du volant reste émulée (elle est sur le premier
  seul).
- Essais en agent caché sur OutRun 2 SP SDX, avec un faux boîtier Python sur COM11 (`fake_lindbergh_board.py` dans le
  dossier temporaire de la session) : carte moteur complète par COM10 (reset `FF`, init `81`, butées `FC`, réglages
  `83`/`86`/`88`, puis `84` à chaque image ; OutRun SDX envoie des trames de 7 octets, deux cartes sur la ligne, et
  attend un octet de réponse par carte) ; JVS par COM10 (reset, adresse, identification, capacités 837-14572, puis
  ~60 lectures par seconde ; les pièces du faux boîtier s'affichent : « CREDIT(S) 2 »). COM10/COM11 partagés avec
  windowsloader, pris et rendus à tour de rôle.

### Cartes de chaque jeu dans sa description (demandes 84 et 85)
- `gui::boardDescription` : la carte d'E/S et la carte moteur, dans le panneau du sélecteur et en tête de « Options
  du jeu ». Lindbergh : « Controls on JVS board, Sega 837-14572 (ou 837-13551), JVS 3.0 (carte de base) » ; servoboard
  type Sega (`/dev/ttyS0`) pour OutRun, Hummer, Initial D, Sega Race TV, R-Tuned ; carte de mouvement (`/dev/ttyS1`)
  d'OutRun SP SDX ; siège mobile (ride board) de HOD4 SP et Let's Go Jungle Special ; « aucune » sinon. Namco :
  carte d'E/S N2 (n2jvio) et carte Kickback (pas pour Nirin). Gaelco : carte d'interface, sorties moteur et vibreur.

### Modes plein écran fenêtré (demande 86)
- `DISPLAY_MODE` : `BORDERLESS` (fenêtre sans bordure sur tout l'écran, résolution du bureau, image au rapport
  d'aspect) et `BORDERLESS_STRETCH` (image étirée), à la suite des quatre modes, numéros inchangés ; mêmes noms que
  windowsloader et Supermodel. `FULLSCREEN` et `FULLSCREEN_STRETCH` passent l'écran au mode le plus proche de la
  résolution du jeu (SDL_GetClosestFullscreenDisplayMode), et retombent sur le borderless si l'écran n'en a pas ; ce
  qui était le plein écran (« bureau » de SDL) est devenu BORDERLESS. F11 et Alt+Entrée gardent le mode choisi.
- Vérifié sur OutRun en fenêtre visible (créneau pris à windowsloader) : BORDERLESS 3072×1920 sans bordure, écran
  inchangé ; FULLSCREEN : écran en 1280×768 (le plus proche des 800×480 du jeu sur cet écran), rendu en sortant.

### Options du jeu dans F10 (demande 81)
- Onglet « Options du jeu » de la fenêtre des paramètres, en jeu seulement : le titre du jeu, où c'est enregistré
  (« Dans [Game.mt3] de linuxloader.ini, pour ce jeu seulement »), puis ses options, ou « Aucune option pour ce jeu ».
  Case à cocher, liste ou curseur ; « (au prochain lancement) » sur celles qui attendent le redémarrage, et un rappel
  en bas quand l'une diffère de la valeur du lancement.
- Fichier : section `[Game.<nom court>]` du fichier de réglages utilisé (le commun ou `<nom court>.ini`), lue après
  les autres sections : elle passe par-dessus les clés générales (`[Emulation] EMULATE_DRIVEBOARD`, `[GameSpecific]`…)
  pour ce jeu seulement. Les deux boutons « Sauvegarder » l'écrivent. `--set Game.CLE=VALEUR` vise la section du jeu
  lancé. Disposition convenue avec windowsloader (même section, même onglet, mêmes types, même rappel).
- Déclaration : `config/gameOptions.c`, une table (clé, libellé et aide en anglais traduits par `tr()`, type, champ
  de `EmulatorConfig`, bornes ou liste, prochain lancement ou non, prédicat « s'applique à ce jeu ») ; page dans
  `gui/guiGameOptions.cpp`.
- Options : Maximum Tune 3 `NO_CARD_READER` (vrai par défaut : `clTestMode::isNoUseCardDevice` rend vrai, le jeu se
  joue comme avec CARD R/W à OFF sans passer par son menu de test) ; carte servo des jeux de conduite Lindbergh ;
  contrôles de borne d'OutRun ; scintillement de Hummer ; lecteurs de cartes d'Initial D et HW210 (VT3, VF5,
  R-Tuned) ; course du volant d'Initial D (tout de suite) ; chinois d'ID5 ; Let's Go Jungle (Mesa) ; Primeval Hunt
  (écrans, menu de test, Zink) ; MJ4 et AxA à toute heure ; Rambo ; Harley ; viseurs de Ghost Squad Evolution.
- Vérifié sur Maximum Tune 3 (MinGW et MSVC) : page affichée (capture faite hors écran par une aide de test, retirée
  ensuite), rappel après un changement, sauvegarde dans `[Game.mt3]` d'une copie du fichier ; lecture au démarrage
  vue dans la mémoire du jeu (`isNoUseCardDevice` détourné par défaut, intact avec `[Game.mt3] NO_CARD_READER = false`
  ou `--set Game.NO_CARD_READER=false`). Les pages des jeux Lindbergh ne sont pas vues (pas de copie locale).

### Maximum Tune 3 (demande 78)
- Copié de racecab1 (16 145 fichiers, 4,6 Go), nettoyé des fichiers TeknoParrot. Programme `main` (CRC partiel
  0xEC016AFD), moteur Alchemy (Gap) de 2007, 50 000 symboles.
- **Bibliothèques** : `libso` (Boost 1.33.1, Cg) cherché ; les liens symboliques copiés sous Windows (fichiers de
  quelques octets qui contiennent le nom de la cible) suivis par `FollowLinkFile` (`symbolResolver.cpp`).
- **libc** : `sigprocmask`, `sigwait`, `psignal`, `setitimer`, `setpgid`, `setsid`, `getppid`, `geteuid`, `execl`,
  `adjtimex`, `chown`, `sbrk` (région de 768 Mo réservée, engagée au fur et à mesure : Alchemy y prend ses pools,
  55 Mo d'emblée), `mmap64`, `mlock`/`munlock`/`msync`, `vfscanf`, `gnu_get_libc_version`, `__wcstol_internal`,
  `iswalpha`, `swprintf` ; sémaphores System V et `ftok` (`ipcBridge.cpp`) ; `aio_read`/`aio_error`/`aio_cancel`
  (lecture faite tout de suite) et `ftruncate` ; `_pthread_cleanup_push/pop`, `pthread_setcanceltype`,
  `pthread_testcancel` ; `ceilf`, `log2`, `lrint`.
- **Démarrage** : `system("perl prepend-n2.pl")` fait par le loader (dossiers `tmp/data/...`, `sys_04.wav`) ;
  `feof` du faux `/proc/cpuinfo` (Alchemy le lit en `while (!feof)`) ; `getc` sur l'entrée standard rendue non
  bloquante par `fcntl` rend EOF (clavier d'Alchemy ; en mode agent elle est au client).
- **Affichage** (`graphics/admBridge.c`) : les fonctions `adm*` du pilote NVIDIA lié dans le programme répondues par
  la fenêtre du loader (`sdl12SetVideoMode`, le swap de SDL 1.2) ; les 1 102 emplacements OpenGL de `.writetext`
  (table lue dans le code d'`admGetProcAddress`) sautent aux fonctions de `glHooks`, ou à un bout de code qui signale
  la fonction absente. `LL_ADM_TRACE=1` compte les appels de chaque fonction (journal toutes les 600 images) : c'est
  ce qui a montré `glGetCompressedTexImageARB`, absente, derrière les voitures noires.
- **E/S** (`deadHeatIo.c`) : table `maximumTune3` (bloc de Nirin, `init(bool)`), calibrage en centre et course
  (`centreWidth`), champs de la Kickback par jeu, levier en H (`GEARBOX_H`) : Gear Up/Down (boutons 7 et 8) font
  N→1→…→6 sur les contacts gauche, droite, haut, bas (boutons 5, 6, 3, 4) ; View Change bouton 9, Intrude Change
  bouton 10 (Boost) ; Test n'est pas un interrupteur à bascule pour ce jeu (c'est l'Enter de son menu).
- **/tmp** : `fopen`, `fopen64`, `remove` et `rename` le prennent maintenant dans le dossier du jeu comme `open`,
  `unlink` et `mkdir` (les réglages du menu de test, écrits par flux C++ en `testmode.tmp` renommé, se perdaient).
- **Son** (`hardware/namco/n2Sound.c`) : 69 fonctions `al*`/`alc*` de l'OpenAL NVIDIA du programme renvoyées à
  `openal32.dll` (OpenAL Soft) ; en mode agent, sortie nulle, ou `LL_SOUND_WAV` (écrivain WAV d'OpenAL Soft par un
  fichier de configuration temporaire, `ALSOFT_CONF`). Plantage d'OpenAL Soft une fois sur deux vers 27 s (MinGW) :
  `movdqa` sur une pile alignée à 4 dans ses mixeurs SSE ; `disable-cpu-exts = all` pour ce jeu (6 essais sur 6
  sans plantage ensuite).
- **Essais** (mode agent, MinGW) : démarrage, menu de test (GAME OPTIONS : CARD R/W mis à OFF), démo, partie
  Story jusqu'à la course, FFB lu par l'agent, SWITCH TEST.
- **MSVC** : tout pareil jusqu'au chargement de la course, puis le thread de course boucle dans
  `CSectionManager::GetSectInfo_InterArea` : `while (x < 0) { MoveToPrev; x += longueur; }` avec un `x` NaN
  (la position d'une voiture rivale). Contrôle x87 lu : 53 bits sous MSVC, 64 bits pour une partie des threads
  sous MinGW, 64 bits sous Linux ; passé à 64 bits sur tous les threads du jeu : sans effet, retiré. À chercher
  d'où vient le NaN (une fonction mathématique du pont, une donnée non initialisée selon l'ordre des threads).
- Reste : le lecteur-imprimante de cartes (`clCardPrinter` sur le port 2 de `clSerialN2`, protocole Sanwa : trame
  STX, longueur, commande, trois octets d'état, données, ETX, XOR ; ACK puis ENQ ; commandes 10 init, 20 état, 33
  lecture, 53 écriture, 7A/7C/7D/78 impression, 80 éjection, A0 nettoyage, B0 distributeur, 40 annulation, F5
  pile ; état : position de la carte '0' à '4', erreur, fin de travail), la course en MSVC, vJoy, l'écoute du
  son ; puis Maximum Tune 3DX+.

### Nirin et Dead Heat Riders (demande 77)
- **Nirin** : le jeu passe l'écran titre ; « Insert 2 Coin(s) » ; OK des menus = bouton View (bouton 2), Select = pencher la moto. Course : tour complet, jusqu'à 249 km/h.
- **Calibrage du guidon de Nirin** : sans `save0/testmode/handle_setting.lua` (écrit seulement par son menu de
  test), `clHandleSetting::read` laisse des zéros et le guidon tourne à gauche des deux côtés. Le loader appelle
  alors la remise à zéro du menu de test (`clHandleSetting::clear` : copie du fichier par défaut de `data/save` par
  le système de sauvegarde, puis lecture). Valeurs du jeu : -1 à gauche, +1 à droite, accélérateur et frein 0 à 1.
- **« BACKUP ERROR » à chaque démarrage de Nirin** : deux causes, corrigées pour tous les jeux (ci-dessous) : la
  liste `find` écrite en mode texte (le `\r` dans les noms) et `st_ctime` de Windows (date de création) que le jeu
  compare à `st_mtime` (« ghost initialize because of Time Diff »).
- **Cartes de Dead Heat Riders** : `n2jvio` et `clSystemN2` comme Dead Heat (bloc d'état à 0x08F9C2A0, même
  disposition), champs du calibrage espacés de 16 octets, frein au repos et à fond ; carte Kickback sur son propre
  port série, type de couple lu à 0 (`setTRQPowerType` : `mov eax,[ebp+0xc]` → `xor eax,eax`), auto-test passé ;
  `n2JvioAckTxVsync` répond aussi (appels directs du flux principal). Pas de levier : boutons de `l_as_dhb_list` :
  Nitro (Boost, bouton 4, aussi « DECIDE »), Vue (bouton 5), Enter (bouton 1), frein en contact (bouton 3).
- **Démarrage de Dead Heat Riders** : environ 60 s dans le contrôle du réseau (borne seule : minuterie de conflit
  de 3 600 images), puis 10 s d'attente de la caméra (`nmUVCCamera`, pas de `/dev/video0` : elle abandonne seule ;
  ensuite son `nmUVCCameraExit` ferme le descripteur 0, d'où la règle sur `close(0..2)`).
- **Course de Dead Heat Riders** : villes, choix de la moto, photo (sans caméra), course à San Francisco jusqu'à
  198 km/h, nitro, retour de force (ressort, amortisseur, couple constant en virage). MinGW et MSVC. Menée aussi par
  vJoy dans une fenêtre visible (jusqu'à 207 km/h ; 307 forces constantes et 469 conditions reçues par vJoy).
- **Corrections pour tous les jeux** (trouvées avec ces deux jeux) :
  - `rename` remplace un fichier existant, comme Linux (sans dossier d'écriture, le CRT refusait) ;
  - `st_ctime` de `stat` vaut au moins `st_mtime` (sous Windows c'est la date de création) ;
  - `system("mkdir X")` et `system("find ... | sort > F")` faits par le loader ; la liste est écrite avec des
    fins de ligne `\n` seules (en mode texte, le `\r` restait dans les noms : `fopen` échouait, EINVAL) ;
  - `setlocale` répond comme la libc de Linux (ses numéros de catégorie : `LC_ALL` = 6, refusé par Windows, d'où un
    `strlen(NULL)` dans la libstdc++ de Dead Heat Riders en lisant un nombre) et garde la locale du processus à
    « C » (`setlocale(LC_ALL, "")` aurait mis la virgule décimale d'un PC français partout) ;
  - `close(0)`, `close(1)`, `close(2)` d'un jeu sont ignorés (l'entrée et la sortie de l'agent, le journal) ;
  - stockage local aux threads des objets partagés (PT_TLS, relocations 35 et 36, `__tls_get_addr` et
    `___tls_get_addr`) : les variables de `std::call_once` de `libstdc++.so.6.0.14` ;
  - `putenv`, un vrai `longjmp`/`_longjmp`, `mkstemp`, `tmpfile`, `pthread_setaffinity_np`,
    `SDL_JoystickGetButton`, `glColor4d`, `glVertex3d`, `glVertex2fv`, `glMultiTexCoord4fv`.

### Nirin (demande 74)
- Namco ES1, 2009 (`NRN100-4-NA-DAT0-A37`, application `v351`) : `exec/a.elf` avec ses symboles, SDL 1.2, OpenAL ;
  copié de racecab1 dans `games/nirin` (1,65 Go, 8 678 fichiers ; `teknoparrot.ini` et `BudgieLoader.exe.stackdump`
  mis à la Corbeille). Entrée de jeu `NIRIN` (CRC partiel 0x71E72FF6), groupe Dead Heat.
- Fonctions ajoutées : `putenv`, `longjmp`/`_longjmp` (un vrai retour à `_setjmp`, pour les erreurs Lua),
  `mkstemp`, `tmpfile`, `pthread_setaffinity_np`, `SDL_JoystickGetButton`.
- **Carte d'E/S N2** : la même bibliothèque `n2jvio` que Dead Heat, plus ancienne : son bloc d'état est rangé
  autrement (système 0x104, joueur 0x108, monnayeur 0x128, crédits de service 0x178, analogiques 0x1A8), sans carte
  Kickback ni levier de vitesses. `deadHeatIo.c` prend ces positions dans sa table par jeu ; le service de la carte
  (`execSystemN2Step2`) est appelé par un thread de signal du jeu, remplacé comme les autres.
- **Sauvegardes** : le script `postmount` de la borne crée `save0` et `save1` à côté de `a.elf` ; le loader les crée.
  Le jeu y range ses fichiers par `system()` : `mkdir save0/...` (fait par le loader) et
  `find DOSSIER ... | sort > ./save0/tmp/find.txt` (listes de fichiers, faites par le loader des deux côtés du
  dossier d'écriture). Il écrit `nom.tmp` puis le renomme sur `nom` : sans dossier d'écriture, `rename` du loader
  refusait de remplacer un fichier existant (CRT Windows) ; il remplace maintenant, comme Linux.
- **Commandes** : boutons du bloc → boutons du jeu par `l_as_list` : Service, Enter (bouton 1, Start du loader),
  Select (haut/bas), shift up (bouton 3) et shift down (bouton 4, vérifiés dans le test des commandes) ; guidon,
  accélérateur et frein en comptes calibrés. Le guidon de Nirin est calibré gauche en haut (`handle_setting.lua` :
  gauche 61056, centre 40768, droite 18112) : la vérification de calibrage accepte les deux sens.
- **Essais** (mode agent, MinGW et MSVC) : contrôles du démarrage passés (BACKUP DATA, JV I/O, CLOCK), démo, pièces
  comptées (CREDIT 2/2), interrupteur Test (enclenché) : menu de test, I/O TEST, SWITCH TEST.
- Suite à la demande 77 (ci-dessus).

### Six jeux de plus (demandes 55 à 59)
- Copiés de `\\racecab1\C\racecab\Games` par robocopy (`/R:600 /W:30 /MT:4`, le partage décroche) : `initiald4fr`
  4,8 Go, `maxheat3d` 3,0 Go, `deadheatriders` 2,4 Go, `ringriders` 182 Mo, `tokyocop` 440 Mo, `gaelcotuning` 578 Mo.
- **Initial D 4 Export FR** (reconnu comme Rev D, SBNK) :
  - « Card Stocker Cleaning » au démarrage : le `sram.bin` neuf du loader met à 0 le compteur du stocker
    (`cBookKeeping`, octet 0x18B, 200 après nettoyage) ; `doesNeedStockerCleaning` et `doesNeedRollerCleaning`
    renvoient 0 pour la Rev D, comme pour ID5.
  - Image de 800 px de large, décalée et coupée en haut : `initialD.ini` laissé par TeknoParrot dit
    `Width = 1920, Height = 1080` ; le jeu n'accepte que 640 à 1600 de large, retombe à 800 et garde 1080. Le loader
    imposait la résolution seulement hors 1360×768 : il l'impose maintenant toujours (Rev B, C, D).
  - `id4.elf` (= `id4.elf ORIG`) est l'ELF anglais, retouché en 1920×1080 à 0x0837B223 ; la traduction est dans les
    données (démo, avertissements) ; `id4.elf originallllll` a ses textes en français.
- **Fonctions génériques ajoutées** (pour ces jeux, utiles à d'autres) :
  - X11 : `XIfEvent` (MapNotify et Expose synthétiques), `XAllocSizeHints`, `XCreateImage`/`XPutImage`/`XCreatePixmap`,
    `XCreateGC`/`XFreeGC`, opérations de fenêtre sans effet, économiseur d'écran, DPMS, keysyms.
  - GL : `glLoadMatrixd`, `glTexGenf`, `glRasterPos4f`, `glBlitFramebufferEXT`, `glRenderbufferStorageMultisampleEXT`,
    register combiners NVIDIA (passés au pilote s'il les a, ignorés sinon), vertex array range (mémoire de
    `glXAllocateMemoryNV` par malloc), `gluBuild2DMipmaps`.
  - libc et maths : `ctime`, `stime`, `sigaddset`, `ceil`, `floor`, `log2f`, `sincos`, `sincosf`.
  - Image disque Linux : un jeu dont l'ELF est dans une arborescence `home`, `etc`, `lib`, `bin` (les Gaelco) voit
    ses chemins absolus pris dans cette image (`ConvertPath`).
  - Options de socket : table Linux → Winsock complète (SO_*, IP_*, multicast, délais en timeval, linger).
  - `system()` : `sudo ifconfig eth0` répond succès ; `perl ./data/ifconfig.pl > fichier` (Namco) écrit la ligne
    attendue (eth0, adresse, masque, MAC, lien), cohérente avec les ioctl SIOCGIF* du loader.
- **Maximum Heat 3D** (US DRIVE rév. 8807, le moteur de Dead Heat rév. 6273) :
  - Entrée de jeu `MAXIMUM_HEAT_3D` (CRC partiel 0xF932E88E) et groupe `GROUP_DEAD_HEAT` commun aux deux jeux
    (shaders, entrées, interrupteur Test).
  - Mêmes patches que Dead Heat aux adresses de ses symboles (link group, deux destructeurs) ; carte d'E/S N2
    et carte Kickback de `deadHeatIo.c` par une table d'adresses par jeu (mêmes champs, `clKickback` décalé de 4
    octets après 0x7C).
  - Pas le patch du PCB ID : `clNet::getPcbId` est en base 0 ici (option du menu de test moins 1).
  - Shaders : ses sources commencent par `#version 120` ; la déclaration de `gl_TexCoord` va après.
  - Caméra : `USE_CAMERA_DEVICE` (octet 2 de `clConfig`) forcé à FALSE, pas de `/dev/video0` (son `config.csv`
    d'origine l'active, celui de Dead Heat a été modifié).
  - Reste : le contrôle du link au démarrage échoue (« PCB-ID dupliqué ») ; le jeu ne reçoit pas ses propres paquets
    (aucun `sendto` vu) ; Dead Heat passe grâce à son `save0` venu d'une borne (`ifconfig.txt`, options du test).
- **Gaelco** : leurs ELF (`home/joc2001/joc200x/salidas/gameport` ou `car`) parlent à la carte d'E/S et de son par
  des appels système ajoutés au noyau Gaelco (`int 0x80`, n° 229 à 236, fonctions `iogaelco_*`), remplacées par
  `hardware/gaelco/gaelcoIo.c` (registres, ports, sorties moteur → trames servo) et `gaelcoSound.c` (la carte son).
- **Gaelco Tuning** : son abandon après 40 s (« Material not found! ») venait du loader : le jeu lie le dérouleur C++
  d'Intel et enregistre son `.eh_frame` par son propre `__register_frame_info` (PLT) ; le loader branchait ce symbole
  sur libgcc de MinGW, la liste du jeu restait vide et l'exception, normalement attrapée, finissait en abort. La
  définition du programme gagne maintenant (`elfLoader.cpp`, comme ld.so). Résolution native 720×540.
- **Volant Gaelco** : gauche = valeur haute sur leur carte ; Ring Riders et Tokyo Cop tournaient à l'envers et leur
  moteur poussait du côté du braquage ; vérifié dans les trois écrans de test et par le signe du couple.
- **Tokyo Cop** : menu de test par le code de touche 0x14 du port 0x42 (le loader y renvoyait 0xFF, une touche du
  pavé numérique toujours enfoncée) ; frein = contact (port 0x40 bit 4), sirène et vue sur le port 0x41.
- **`findStaticFnAddr` (Windows)** : seulement les symboles définis par les ELF chargés (`FindNativeSymbol`) ; la
  résolution générale rendait le pont du loader pour un nom importé, détourné alors sur lui-même (`jmp $`) : les jeux
  Gaelco bouclaient sur MSVC dans `CreateGLWindow` (vu au débogueur, cdb).
- **`isWinsockHandle`** : un descripteur ouvert de la libc (`_get_osfhandle`) est un fichier ; sinon, la valeur d'un
  fichier égale à celle d'une socket envoyait sa lecture dans `recv` (Ring Riders bloqué dans `CFileCacher::read`).
- **MSVC** : les trois jeux Gaelco démarrent ; Tuning jusqu'en course.
- **Son Gaelco** : échantillonneur de 16 voies à 48 kHz ; banque `roms.new` envoyée par `dump_sound_buffer` (en-têtes
  de 32 octets du `sound.h` de Tuning) ; commandes `add_comm` 1 à 7 ; IMA ADPCM quartet haut d'abord ; gain Q14 ×
  volume général (réglage du jeu au carré). Tokyo Cop attendait « tampon prêt » sur la commande d'interface 11 (13
  ailleurs) avant d'envoyer quoi que ce soit. Capture : `LL_SOUND_WAV=<fichier>`. Musique de Tuning capturée identique
  à son échantillon (corrélation 1,000).
- **vJoy (jeux Gaelco)** : joués de bout en bout par vJoy le 22/10 au soir. Ce n'était pas la boîte du pare-feu :
  les jeux Gaelco chargent 45 à 60 s en lancement normal (pièce perdue si envoyée avant), et vJoy n'expose plus que 4
  axes (X, Y, Z, Rz) : l'accélérateur est l'axe 3 de SDL, `build-mingw/controls.ini` disait l'axe 5 (vJoy à 6 axes) ;
  corrigé. Service se tient environ une seconde.

### Dossier d'écriture pour UWF (demandes 52 et 53)
- But de l'utilisateur : UWF (filtre d'écriture de Windows) sur tout C: sauf un dossier, par exemple
  `C:\Racecab\Saves`, avec un sous-dossier par émulateur et par mode (single, link), puis un par jeu. Tout le reste
  en lecture seule ; en overlay : réglages de l'utilisateur, NVRAM, fichiers écrits par les jeux.
- Spécification commune envoyée aux sessions sm2-emu (« Compilation »), Supermodel (« Driveboard émulation et force
  feedback ») et Flycast (« Multi-Board en thread et non process ») : `--write-dir=<chemin>` prioritaire, ou une clé
  de config ; réglages à la racine (copiés la première fois, puis lus et sauvegardés là) ; `<chemin>\<jeu>` pour
  NVRAM, sauvegardes, logs, temporaires, caches de shaders ; lecture dans le dossier d'écriture d'abord, sinon à
  l'origine, copie avant modification ; rien d'écrit ailleurs. Le front-end choisit le chemin selon le mode.
- linuxloader (`redirections/writeDir.c`, Windows) : `--write-dir` ou `[Paths] WRITE_DIR`.
  - Réglages : `WRITE_DIR\linuxloader.ini` et `controls.ini`, copiés depuis leur place la première fois.
  - Le loader passe dans `WRITE_DIR\<jeu>` (nom court du jeu : `outrun2-rev-a`, `deadheat`...) une fois le jeu
    connu ; les lectures manquantes y sont cherchées dans le dossier du jeu.
  - Passent par lui : fopen, fopen64, open, mkdir, remove, unlink, rename (cible remplacée, comme sous Linux),
    creat, access, stat, opendir (les deux côtés listés), glob64, rmdir, dlopen, et les fichiers du loader (eeprom.bin,
    sram.bin, cartes, cache de shaders).
  - Le relais vers le menu de test passe l'option au programme suivant ; ses commandes cmd.exe tournent dans le
    dossier d'écriture (local), donc plus de souci de dossier courant UNC.
- Essais (mode agent) : OutRun local 2400 images et Dead Heat local 3000 images, dossiers des jeux intacts (aucun
  fichier modifié ni ajouté) ; NVRAM copiée puis écrite dans le dossier d'écriture ; sauvegardes de Dead Heat
  (testmode, coin, clock) là aussi.
- Depuis le partage de racecab1 : Dead Heat lancé depuis `\\racecab1\C\racecab\Games\Dead Heat - Namco ES1`,
  dossier d'écriture sur ce PC : aucun fichier modifié sur la borne. Prêt en 100 s (11 s en local), 3000 images en
  147 s (50 s en local) : le jeu attend ses données sur le réseau. À mesurer sur le réseau des bornes, et à voir côté
  loader (lectures non tamponnées ?) avant d'envisager les jeux sur un partage.
- Restent : le picker (il ne transmet pas `--write-dir`, la clé de linuxloader.ini le fait), la compilation Linux
  (fonctions sans effet hors Windows).

### Historique par fonction (demande 51)
- `dev/ffbedition` a été réécrite le 21/10 : les 10 commits de travail sont devenus une suite de commits par
  fonction, dans l'ordre où ils s'appuient les uns sur les autres (une PR possible par commit, empilées) :
  1. `d85bf98` feat(windows) : build MSVC et correctifs des ponts Windows ;
  2. `bd89ff5` feat(display) : rapport d'aspect, modes d'affichage, rendu hors écran, résolution interne ;
  3. `ad6c9e5` fix(games) : Sega Race TV, Initial D 4, R-Tuned, Hummer, OutRun ;
  4. `9a1e653` feat(ffb) : retour de force de la carte servo Sega ;
  5. `cd06bbd` feat(outputs) : sorties réseau façon MAME ;
  6. `6bd4346` feat(gui) : picker, paramètres F10, page de contrôles façon Flycast ;
  7. `3540d19` feat(service) : menus de test par le relais de segaboot ;
  8. `509d65b` feat(agent) : mode agent ;
  9. `36d0fe7` feat(deadheat) : Dead Heat ;
  puis `b9cdff5` docs : ce fichier, à ne pas proposer à upstream.
- Seuls 1, 2 et 4 s'appliquent seuls sur le `main` d'upstream (sans compilation vérifiée dans cet état) ; les autres
  demandent les précédents.
- Les hashes cités plus haut et plus bas (`09bc3fd`, `77d8a79`, `e0bfd80`, `ae3fe66`, `9b84019`, `29259be`,
  `5414af7`, `9dc766d`, `06b9a1b`, `84d5d1e`) sont ceux de l'ancien historique, gardé dans la branche locale
  `backup/ffbedition-84d5d1e` (non poussée). La release du 20/10 correspond à `9b84019` de cet historique.
- Méthode : chaque bloc du diff `main..84d5d1e` étiqueté par fonction (découpe à la ligne quand un bloc en mêle
  plusieurs, substitution pour trois lignes mixtes), l'arbre de chaque étape reconstruit et compilé avec MinGW et
  MSVC avant son commit ; l'étape finale comparée à l'ancien arbre (identique) et l'étape 0 à `main`.


### Build MSVC (demande 1)
- `CMakePresets.json`, `vcpkg.json`, branche `if(MSVC)` dans `CMakeLists.txt`, en-têtes de compatibilité
  POSIX dans `src/msvc/`.
- ABI Linux i386 : `time_t` 32 bits (`_USE_32BIT_TIME_T`), pile alignée sur 16 octets à l'entrée des threads,
  gestionnaire de paramètre invalide de l'UCRT neutralisé.

### Retour de force et outputs (demandes 5 à 7)
- `forceFeedback.c` : mode volant SDL3 haptic (constante, ressort, friction, sinus) piloté par les commandes
  de la carte de commande du volant.
- `netOutputs.c` : outputs réseau au format MAME (TCP 8000, annonce UDP 8001), lampes et RawDrive.

### Sega Race TV
- **Shaders** : les 52 programmes ARB précompilés (cgc fp40/vp40) exigent `NV_fragment_program2` /
  `NV_vertex_program3`, refusés par le pilote Intel. Nouveau traducteur `src/loader/graphics/nvProgramToArb.c` :
  suffixes R/H/X, codes condition (CMP en fragment, masque arithmétique en vertex), `_SAT` en vertex,
  `|x|`, registre d'adresse vectoriel et grands offsets. Branché dans `gl_ProgramStringARB` pour SRTV hors
  NVIDIA. GLSL : octets NUL des shaders patchés retirés.
- **Faux « écran blanc »** : les captures PNG gardaient l'alpha du framebuffer (≈ 0). Captures désormais en RGB.
- **4 wrappers GL** déclarés `void` alors que la fonction renvoie une valeur (`glCheckFramebufferStatusEXT`,
  `glGetUniformLocationARB`, `glCreateProgramObjectARB`, `glIsProgramNV`) : corrigés dans `glHooks.cpp`.
- **Blocage étape 4** : la scène suivante (`CConnectSceneObj`, réseau) restait bloquée dans `recvfrom`.
  - `ioctl(FIONBIO)` (0x5421) n'était pas traduit sous Windows : socket restée bloquante. Corrigé dans
    `filesystemShared.c` (`windowsSocketIoctl`, aussi `FIONREAD`).
  - `connect` non bloquant : Winsock renvoie `WSAEWOULDBLOCK`, le jeu attend `EINPROGRESS` (115). Et la table
    errno utilisait les valeurs de la CRT Windows (EINPROGRESS = 112). Corrigé dans `networkBridge.cpp` :
    numéros Linux i386.
  - Résultat : `Network Initialize / Stand Alone / Initialized [ Success ]`, mode attract, partie complète.

### Retour de force RS422 (demande 11)
- Référence : `dev_soft/bff-vjoy/BackForceFeeder_master/DRIVEBOARD.md` (section *Sega servoboard*).
- Trames de 4 octets : opcode, 2 valeurs sur 7 bits, checksum `(b1^b2^b3) & 0x7F` (OutRun envoie `7D` partout).
- `forceFeedback.c`, mode volant : la carte est émulée comme un état (`ServoBoard`) que chaque trame met à jour :
  - `80` mode court/permanent et activation (SRTV coupe les effets hors partie) ; en mode court, le couple est
    coupé 240 ms après la dernière trame (d'abord `sdlFfbTick` dans `pollEvents`, puis le thread FFB, demande 22) ;
  - `81` plafond (1er octet, les deux sens), `83` gain : sortie = valeur × `83`/127, plafonnée par `81`,
    rapportée à l'échelle 0..127 de la carte, puis × `FFB_STRENGTH` (nouveau réglage `[ForceFeedback]`, 100 %) ;
  - `84` couple centré `((b1<<7)|b2) − 0x80`, + = gauche → effet constant (sens corrigé, demande 21) ;
  - `85` sinus, fréquence en demi-hertz, amplitude → effet sinus continu ; `FB 00 pp` (pages, OutRun) → bosses,
    remplacées par la lecture des pages (demande 21) ;
  - `86` amortisseur (rapport des deux paramètres) → effet `DAMPER` SDL (friction si absent) ;
  - `87` centre, `88` activation, `8B` force → effet ressort SDL, saturé par le plafond ;
  - `FF` reset aux valeurs mesurées à froid (`81 40`, `83 40`, effets coupés jusqu'à `80`).
- Trames capturées (`drive.txt`) : OutRun `81 30 7F`, `83 40`, `86 2F 02`, `8B 20..50`, `FB` ; Hummer `86 2D 1C`,
  `85`, `87 01 00`, `F1 0B 11` (inconnu) ; SRTV `83 53`, `84` en continu, `80 00 00/01`.
- Vérifié avec vJoy (journal des paquets FFB) sur une partie de chaque jeu.

### Aspect ratio et modes d'affichage (demande 13)
- `[Display]` : `ASPECT_RATIO = ORIGINAL | 4:3 | 16:9` (ORIGINAL = rapport de la résolution de rendu du jeu) et
  `DISPLAY_MODE = WINDOW | WINDOW_STRETCH | FULLSCREEN | FULLSCREEN_STRETCH`. Sans `DISPLAY_MODE`, `FULLSCREEN`
  garde son sens.
- `blitStretching.c` : l'image est cadrée à l'aspect choisi (bandes noires), ou étirée dans les modes STRETCH.
  En WINDOW, la fenêtre prend la forme de l'aspect (élargie ou rehaussée, jamais plus petite que le rendu du
  jeu, qui dessine dans le framebuffer de la fenêtre) ; idem en sortant du plein écran (F11, Alt+Entrée).
- Vérifié sur SRTV : 16:9 fenêtre → 853×480 rempli ; plein écran étiré → 3072×1920 rempli.

### Interface : picker et paramètres F10 (demande 12)
- Dear ImGui 1.92.0 (MIT) copié de sm2-emu dans `src/imgui` : cœur, backend SDL3, backend OpenGL2 compilé sur
  glad (`src/loader/gui/imguiOpenGL2Glad.cpp`). Build Windows seulement (MSVC et MinGW).
- `src/loader/gui/` : `guiCommon.cpp` (style, échelle avec la fenêtre, police Segoe UI, traductions FR/EN,
  fenêtre de paramètres, sauvegarde ini qui garde les commentaires), `picker.cpp`, `guiOverlay.cpp`.
- **Picker** : `linuxloader.exe` sans argument. Il scanne `GAMES_DIR` (sinon `games` à côté du programme, ou un
  ou deux niveaux au-dessus), reconnaît les ELF connus et les identifie par CRC (`getGameData`). Tuiles,
  panneau de description (titre, année, DVP, état, résolution, dossier, programme, config). Entrée, double-clic
  ou A pour lancer, F10 paramètres, F9 quitter. Le jeu tourne dans un processus fils (`-c` ini du jeu s'il existe :
  `linuxloader.ini` du dossier du jeu, `<titre court>.ini` ou `<dossier>.ini` à côté du programme), le picker
  revient à la fin. Jaquette : `snap|title|art|cover|<dossier>.png/.jpg` dans le dossier du jeu, si présente.
- **F10 en jeu** : surimpression dessinée après le blit final ; l'état GL du jeu (programmes, buffers, unité de
  texture) est sauvegardé et restauré. Onglets Affichage (aspect et mode en direct), Retour de force
  (`FFB_STRENGTH` en direct), Sorties et réseau, Catalogue (`GAMES_DIR`, `LANGUAGE`), À propos. Les réglages qui
  demandent un redémarrage le disent. Sauvegarder écrit dans le `.ini` du jeu en cours.
- Licence : sm2-emu est GPL-3 avec des conditions section 7 (attribution, « basé sur sm2-emu » + lien dans le
  source et l'écran À propos) : en-têtes des fichiers `gui/` et onglet À propos.
- Vérifié par captures : picker (3 jeux, panneau, paramètres), lancement de SRTV depuis le picker, F10 en jeu,
  changement d'aspect en direct (640×480 → 853×480), OutRun et Hummer en course avec l'interface compilée.
  Non essayé : navigation au clavier, à la souris et à la manette (session verrouillée).

### Page de contrôles (demande 17)
- Onglet « Contrôles » de la fenêtre de paramètres (F10 en jeu et dans le picker), `src/loader/gui/guiControls.cpp`.
- Liste les manettes (JOYn / GCn comme les nomment les liaisons ; en jeu, n = le joueur), puis les actions d'une
  section de `controls.ini` (celle du type du jeu en cours par défaut : Conduite, Boutons, Vol, Tir, Mahjong, ou
  « Tous les jeux » = [Common]), avec leurs entrées.
- Par action : « + » ajoute une entrée, « Définir » la remplace, « x » efface. La capture prend la prochaine touche,
  bouton de manette ou de joystick, chapeau, ou axe déplacé de plus de la moitié de sa course depuis sa position de
  départ (une pédale au repos en bout de course compte) ; un axe sur une action tout ou rien reçoit `_POSITIVE` ou
  `_NEGATIVE`. La souris n'est capturée que pour les jeux de tir. Échap annule.
- Actions analogiques : barre en direct (centrée pour le volant et les manches, jauge pour les pédales, reprise de
  la `centre_bar` de sm2-emu) et zone morte `[Config] <Action>_DeadZone`.
- Sauvegarder écrit les liaisons modifiées dans `controls.ini` (commentaires gardés) ; en jeu, `sdlReloadBindings`
  vide les tables de liaisons et relit le fichier : les changements s'appliquent sans relancer.
- Testé dans SRTV avec vJoy : capture de `P1_Steer` → `JOY0_AXIS_0`, sauvegarde et rechargement ; rendu des barres
  et des zones mortes. Non essayé à la main (clavier, souris).

### Release Windows (demande 19)
- Comme `scripts/windows/windows-build.sh` : build MinGW Release (MSYS2 mingw32, statique), version lue dans
  `docs/changelog` (3.0.12) et écrite dans `version.h` le temps du build (fichier remis ensuite), zip avec
  `linuxloader.exe` et `ll-deps/` à la racine.
- Écart : `ll-deps/libwinpthread-1.dll` en plus, la `libgcc_s_dw2-1.dll` de MSYS2 en dépend (celle de la CI, Ubuntu
  « win32 threads », non) ; le loader ajoute `ll-deps` aux dossiers de recherche des DLL.
- Contient l'état de travail du 19/10 au soir : commit `09bc3fd` + page de contrôles + correction ci-dessous (non
  commités).
- **Correction trouvée en testant la release** : sans `controls.ini`, les combinaisons par défaut (ExitGame
  `JOY0_BUTTON_11 + JOY0_BUTTON_10`, `Start + Back` sur manette) n'avaient pas de groupe : relâcher un de ces boutons
  appuyait sur Test, et le jeu sortait vers le menu système (`exit(0)`). `addDefaultBindings` (sdlInput.c) leur crée
  leur groupe. Défaut présent aussi dans la release officielle.
- Testé depuis le zip extrait dans un dossier vierge (sans ini) : `--version` 3.0.12, picker, OutRun, Hummer, SRTV ;
  partie complète de SRTV avec vJoy et retour de force.

### Release Windows du 20/10 (demande 30)
- Même procédure que la demande 19 : build MinGW Release recompilé de zéro (`build-mingw`, Ninja), version 3.0.12
  lue dans `docs/changelog` et écrite dans `version.h` le temps du build, zip avec `linuxloader.exe` et `ll-deps/`
  (dont `libgcc_s_dw2-1.dll` et `libwinpthread-1.dll` de MSYS2). Contenu : commit `9b84019` exactement, rien de local.
- `emulateurs/releases/linuxloader-v3.0.12-ffbedition8-20261020-njz3-win32.zip`, 17,8 Mo, SHA-256
  `69cdaa415acd7b63de44db932fa0543191e6c66028a090a52aa6f70570cc40fe`.
- Les changements du jour compilent sous MinGW sans nouvel avertissement (les thunks `elfCall` sont réservés à
  MSVC, GCC garde `force_align_arg_pointer`).
- Testé depuis le zip extrait dans un dossier vierge, sans ini : `--version` 3.0.12, picker, puis OutRun, Hummer,
  SRTV, R-Tuned et Initial D 4 en démo, entre 54 et 60 i/s ; partie de SRTV avec vJoy : 2 383 commandes de couple,
  jusqu'à ±24 % en course, ressort et amortisseur créés.

### Picker, contrôles et taille de fenêtre (demandes 31 à 33)
- **F9 (31)** : reproduit sur ce PC avec la release du 20/10. Le picker cache sa fenêtre pendant le jeu ; à la
  fermeture du jeu, Windows donne le clavier à la fenêtre suivante, la console du picker, et le refuse ensuite au
  picker réaffiché : F9 partait dans la console. De plus, Entrée (ou A sur manette) relâchée dans la fenêtre du jeu
  restait enfoncée pour ImGui, et sa répétition relançait le jeu dès le retour (ce qui recachait le picker).
  `launchGame` reprend le clavier (attaché à l'entrée de la fenêtre au premier plan, jusqu'à le garder 300 ms) et
  vide l'état des touches d'ImGui (`ClearInputKeys`). Le réglage SDL `SDL_HINT_FORCE_RAISEWINDOW` seul ne suffisait
  pas : la console reprend le clavier après coup. Testé : jeu lancé avec Entrée, fermé, le picker a le clavier, pas
  de relance, F9 le ferme.
- **Liaisons (32)** : le jeu prend ses liaisons intégrées quand `controls.ini` manque et n'écrit pas le fichier ; la
  page Contrôles lit ses lignes dans ce fichier, donc sans lui elle était vide (« Cette section de controls.ini est
  vide »). C'était le cas dans un dossier neuf (zip extrait, `build-mingw`). Le fichier est maintenant créé avec les
  valeurs par défaut à l'ouverture de l'onglet. Picker : `controls.ini` à côté de l'exe, celui que lisent ensuite les
  jeux lancés depuis le picker ; en jeu : celui du dossier du jeu, comme avant.
- **Taille de fenêtre (33)** : `SDL_SetWindowMinimumSize` empêchait de réduire la fenêtre sous la résolution du jeu.
  Sous Windows, le minimum est 320×240 : une fenêtre plus petite que le rendu passe en rendu hors écran et l'image
  est réduite. Linux garde l'ancien minimum (pas de rendu hors écran). Testé de l'extérieur (`SetWindowPos`) sur
  OutRun 1024×768 étiré : l'ancienne version reste à 1024×768, la nouvelle descend à 400×300 puis s'arrête à 320×240,
  avec l'image entière.
- **Picker MSVC** (trouvé en testant) : il plantait au démarrage (0xC0000409) depuis l'ajout d'Initial D 4 dans
  `games` : trois fichiers de `data/` ont des noms abîmés (U+FFFD), et `path::string()` de MSVC lève une exception sur
  un nom que la page de code ANSI ne sait pas écrire. Les noms sont comparés en chemins, et chaque dossier de jeu est
  protégé (`scanGame` dans un `try`). La version MinGW n'était pas touchée.
- Pendant les tests, Windows a demandé l'accès réseau pour `build-msvc\Release\linuxloader.exe` (pare-feu) :
  laissé à l'utilisateur.

### Carte servo : alarme parasite d'OutRun (demande 35)
- Le jeu (`CabinetCtrlMIDI_Input`, `PrintAlarmMessage`) lit un octet d'état par carte servo (deux sur ce modèle) ;
  un octet n'est valable que si ses deux quartets sont égaux, et 0x11, 0x22, 0x33 sont les alarmes codeur,
  surintensité, surchauffe de la carte n (« (2) » = deuxième carte).
- `sharedSelect` répond « prêt » pour tous les descripteurs quand la carte est émulée, et `hardcomRecChk` lit alors
  `/dev/tts/0` dans un tampon de pile. `driveboardRead` renvoyait 1 octet sans l'écrire quand aucune réponse
  n'attendait : le jeu lisait ce qui traînait sur sa pile. Trace temporaire : 43 valeurs différentes en 2 minutes
  de démo (0xFF, 0xC0, 0x44, 0x20...). Correction : chaque lecture renvoie la dernière réponse.

### Bouton Test et menus de service (demande 36)
- Sur une borne, le menu de test n'est pas dans le jeu : quand Test est pressé, le jeu crée `/tmp/segaboot/test`
  (`touch`) et quitte ; le programme de démarrage (segaboot) voit le fichier et lance le programme de test.
  Vérifié avec un bouton vJoy en démo : OutRun, SRTV et Hummer quittent 1 à 4 s après Test, Initial D 4 affiche
  « TEST LOADING » et quitte après 7 s (code 0 pour tous) ; le fichier `tmp/segaboot/test` apparaît dans leur
  dossier (le loader y redirige `/tmp/segaboot`).
- Le loader le fait maintenant (Windows) : quand le programme du jeu se termine de lui-même (`exit` ou retour de
  `main`, pas ExitGame ni la fermeture de la fenêtre), `segabootOnExit` (mainW.cpp) regarde si le jeu a créé
  `tmp/segaboot/test` (ou `testmode`) pendant la partie, ou si Test a été pressé dans les 15 dernières secondes
  (`jvs.c`). Si oui, il efface le fichier et lance le loader avec `-t` dans un nouveau processus, depuis le dossier
  de départ. Quand le programme de test se termine (EXIT du menu), le jeu est relancé. Le picker attend tous ces
  processus (job Windows) et ne réapparaît qu'à la fin.
- Testé : OutRun → « OUTRUN2SP SDX GAME TEST MENU » (`JenTest`), EXIT → le jeu redémarre ; SRTV → « GAME TEST
  MODE » ; Hummer → « GAME TEST MENU » ; Initial D 4 → programme de test « InitialD Next » (avec la fenêtre de
  15 s ; 3 s ne suffisaient pas).
- Sortie du menu de test vérifiée aussi pour SRTV, Hummer et Initial D 4 (Test sur EXIT, curseur par défaut) : le
  programme de test se ferme et le jeu redémarre.
- Le picker : son attente reproduite à l'identique (OutRun lancé suspendu dans un job, Test par vJoy). À la fermeture
  du jeu (41 s), le job compte encore 1 processus, le menu de test : le picker reste caché jusqu'à la fin de la
  chaîne. Le lancement par le picker lui-même n'est pas essayé (session verrouillée, pas de clavier).
- `JenTest` et `Jennifer` de ce dump ne sont pas de la même version : le jeu enregistre sa comptabilité sous `SBJJ`,
  `JenTest` la lit sous `SBMB`, la trouve invalide (« BACKUP_DATA_ERROR_FAIL ») et remet la comptabilité et les
  classements à zéro. Les réglages (EEPROM, « Game Assignment ») sont gardés. Défaut du dump, pas du loader.
- R-Tuned (build MinGW) : sur Test, il se figeait sans créer le fichier. Une boîte « Lindbergh Loader Error » était
  ouverte derrière : en quittant, il libère ses buffers OpenGL avec `glIsBuffer` et `glGetBufferParameteriv`, que
  `glHooks` ne fournissait pas (ils ne servent qu'à l'arrêt, d'où le défaut seulement avec Test). Les deux sont
  ajoutés ; R-Tuned quitte, `dsr -t` démarre et tourne à 60 i/s. Son menu n'est pas vérifié à l'œil : la capture
  d'écran Windows voit sa fenêtre noire, même en démo. Seuls ces deux imports `gl*` manquaient, sur les cinq jeux
  et `JenTest` (les `glX*` passent par graphicsBridge).
- R-Tuned (build MSVC) : plante au démarrage (0xC0000005 après 6 s) ou dans la démo, de façon irrégulière (pas sous
  cdb) ; la version MinGW tourne 3 minutes sans souci. À étudier à part.
- Tests sans clavier : boutons vJoy dans l'ordre de l'utilisateur (bouton n = `JOY0_BUTTON_(n-1)`) : 1 Coin, 2 Test,
  3 Service, 4 Start, 5 vue 1 (ViewChange), 6 vue 2 (MusicChange), 7 Boost, 8 BoostRight, 9 GearUp, 10 GearDown,
  11 carte. Appliqué aux `controls.ini` de `build-mingw` et `build-msvc/Release`, touches clavier gardées (Échap
  pour quitter) ; la combinaison vJoy de sortie (boutons 11+12) est retirée.

### Mode agent (demandes 39 et 40)
- `linuxloader --agent JEU` (fenêtre cachée, pas de cadence imposée, aucun périphérique, son muet) ou
  `--agent-show JEU` (fenêtre, son, cadence du jeu) : le jeu est piloté par un autre programme sur stdin/stdout, une
  commande par ligne, avec le protocole des modes agent de sm2-emu et de Supermodel (`src/loader/agent/agent.c` le
  décrit en tête). La sortie du jeu et du loader passe sur stderr.
- Image par image : le jeu est retenu dans `blitStretch`, après la copie de son image dans le FBO du loader, jusqu'à
  la commande suivante (`step N`) ; `ready GAME W H` à la première image.
- Commandes : `step`, `set`/`setraw`/`release`/`get`/`inputs` (les noms de controls.ini, `Steering` et `Accelerator`
  comme les autres modes agent, appliqués par le même chemin que les manettes, donc avec les adaptations par jeu),
  `obs W H` et `shot PATH` (l'image lue dans le FBO : marche fenêtre cachée ou session verrouillée, et R-Tuned que la
  capture Windows voit noir), `ffb` (les effets du modèle de la carte servo, à chaque changement), `servo` (les
  trames écrites à la carte), `tel` (JSON : image, i/s, jeu, interrupteurs, voies analogiques, pièces, retour de
  force), `mem ADRESSE LONGUEUR` (la mémoire du jeu, son programme est à ses propres adresses), `perf`, `frame`,
  `quit`. `save`/`load` répondent `err` : on ne fige pas un programme natif.
- En mode caché : le rendu hors écran est forcé, la fenêtre n'est jamais montrée, l'intervalle de swap est mis à 0,
  le limiteur coupé, FAudio et l'audio SDL à volume 0 (le son tourne, muet), le volant n'est pas ouvert (le modèle
  de la carte servo est tenu pour le journal). Le relais segaboot est coupé (l'agent relance lui-même).
- Limites : les jeux se cadencent eux-mêmes (60 i/s même sans limiteur, Initial D 4 37 i/s) ; leurs threads (son,
  réseau) tournent pendant que l'agent réfléchit, donc pas de déterminisme strict ; pas d'horloge virtuelle pour
  l'instant ; télémétrie générique (pas encore de vitesse ni de position par jeu).
- Client : `scripts/agent/llagent.py` (`LLAgent`, une méthode par commande) ; `scripts/agent/tour.py` fait le tour
  d'un jeu : images au démarrage et en démo, une pièce et Start, images après, télémétrie et retour de force.
- Essai sur les 5 jeux (MinGW, caché) : prêts en 5 à 11 s ; OutRun jusqu'au choix du nombre de pilotes, SRTV jusqu'à
  « Select car », Hummer jusqu'à « Choose a car », R-Tuned jusqu'à « Select your car », Initial D 4 en démo (il faut
  2 crédits). Pièce comptée partout ; journal de retour de force : OutRun 603 changements, SRTV 4, R-Tuned 8,
  Hummer et Initial D 4 aucun sur ces séquences. Version MSVC : même essai court sur OutRun, identique.
- `--agent-show` essayé sur SRTV : la fenêtre continue pendant que l'agent attend.

### controls.ini du dossier du jeu (trouvé avec le mode agent)
- `saveGuidsToIni` écrivait les GUID des manettes dans `controls.ini` du dossier courant (celui du jeu), même quand
  les liaisons venaient d'un autre fichier ou des valeurs intégrées : chaque jeu avait un `controls.ini` avec la seule
  section `[ControllerGUIDs]`. La page Contrôles de F10 lit ce fichier en jeu : aucune liaison à associer. C'est sans
  doute la vraie cause de la demande 32 en jeu. Corrigé : les GUID vont dans le fichier chargé (rien sans fichier),
  le test de réussite était inversé (`iniSave` renvoie 1), et la page complète un fichier sans `[Common]` avec les
  liaisons par défaut en gardant ses autres valeurs. Non essayé dans l'interface (session verrouillée).

### Dead Heat (demandes 37 et 42)
- Ce qu'il a fallu, dans l'ordre où le jeu s'arrêtait :
  - `sysBridge.cpp` (nouveau) : epoll et eventfd (descripteurs « virtuels » du loader, interceptés dans read, write et
    close), pipe, statvfs64, readdir64, clock (microsecondes), gmtime, timegm, sysconf (dont
    `_SC_THREAD_SAFE_FUNCTIONS`, que boost::filesystem lit pour prendre readdir_r), syscall (gettid), getpwuid_r,
    catopen/catgets, strerror_r (GNU), getpeername, if_nametoindex, inet_ntop, pthread_kill, pthread_sigmask...
  - SDL 1.2 (`graphics/sdl12Bridge.c`, nouveau) : les 18 fonctions du jeu au-dessus de SDL 3 et de la fenêtre du
    loader (SDL_SetVideoMode, SDL_GL_SwapBuffers avec la mise à l'échelle, l'overlay et l'agent, les événements
    traduits au format SDL 1.2, clavier, souris, manettes) ; `libSDL-1.2.so.0` et `librt.so.1` enregistrées.
  - ALSA : le pilote son de Namco (`nsAdrv.dll`, une bibliothèque Linux) demande 37 fonctions de plus (mixeur vide,
    infos de carte, taille de tampon et de période, `snd_pcm_wait`) et le format S32 ; le tampon arrondi au-dessus
    (255 trames au lieu de 256 faisait quitter le jeu).
  - Une entrée de jeu (`DEAD_HEAT_US`, CRC 0x7A3A5554) et les patchs de `dh_emu.c` : PCB ID (1, ou `DH_PCB_ID`), groupe réseau, deux arrêts d'objets.
  - Shaders : le jeu quitte si un message de compilation n'est pas vide ; le pilote Intel avertit du `#version`
    absent et refuse `gl_TexCoord[i]` sans taille déclarée (écrit pour NVIDIA). Pour Dead Heat, `#version 110` et
    `varying vec4 gl_TexCoord[8];` sont ajoutés en tête, et le message d'un shader compilé est vidé.
  - `glHooks` : 9 fonctions de plus (glUniform2f/2i/3i/4f/4i, glGetQueryiv, glMultiDrawArrays,
    glStencilFuncSeparate, glStencilOpSeparate).
  - Fichiers ouverts en binaire sous Windows (fopen, fopen64, fdopen) : en mode texte, un fichier CRLF lu dans un
    tampon de sa taille laissait la fin non écrite (un shader de Dead Heat finissait par des octets au hasard).
  - `config.csv` de la copie locale : `USE_CAMERA_DEVICE` à FALSE (pas de caméra) ; `USE_JAMMA_DEVICE` est déjà à
    FALSE, donc le jeu lit manette et clavier par SDL 1.2, sans carte d'entrées-sorties.
- Le mode agent a eu besoin d'un correctif : son thread lisait stdin avec `fgets`, et le `fflush(NULL)` du jeu
  attendait le verrou de stdin indéfiniment ; stdin est maintenant lu par `ReadFile`.
- `bridgeExit` note l'adresse de l'appelant dans le jeu : c'est ce qui a mené aux shaders.
- État : démarrage (« STEERING CHECK », PCB ID), avertissement, démo (caméra, photo, course en 3D) à 60 i/s, version
  MinGW ; la version MSVC a planté une fois au démarrage (comme R-Tuned, irrégulier). Suite (commandes, partie,
  plantage, `su`/`sudo`) : demande 47 ci-dessous.

### Dead Heat : bornes émulées, partie, plantage MSVC (demande 47)
- Deux chemins d'entrée dans le jeu : une manette SDL 1.2 (axe 0 pour le volant, accélérateur et frein en boutons
  tout-ou-rien, pas de monnayeur) ou la borne (USE_JAMMA_DEVICE). Choisi : la borne, émulée dans
  `hardware/namco/deadHeatIo.c`.
  - Carte d'E/S N2 : le jeu lui parle par port série (bibliothèque `n2Jvio` de Namco) et garde son état dans le bloc
    de `clSystemN2` (0x09033470). Les fonctions de démarrage et de service par image de `clSystemN2` sont remplacées :
    le bloc est écrit depuis l'état JVS du loader (controls.ini, l'agent). Les contacts ont la disposition JVS du
    loader : Service 0x4000, Haut/Bas (menu de test), bouton 1 Entrée, bouton 3 frein tout-ou-rien, 4 nitro, 5 vue,
    6 à 9 les quatre rapports du levier (Montée/Descente de rapport y sont converties), Test dans l'octet système.
  - Volant, accélérateur, frein : comptes 16 bits selon la calibration du jeu ; une sauvegarde jamais calibrée (des
    zéros, venue d'une machine sans la carte) reprend les valeurs par défaut du jeu (28600/4000/55000…).
  - Monnayeur : compteurs cumulés (le jeu ajoute la différence).
  - Carte volant Kickback : sur son propre port série, laissé fermé ; son type de couple lu comme 0 (pas de moteur),
    ce qui fait passer le « STEERING CHECK » du démarrage. Ses effets (ressort, viscosité, reflect, centre), fixés à
    chaque image de course par `clGameInput::update`, deviennent des trames de la carte servo Sega du modèle FFB :
    volant, journal `ffb`/`servo` de l'agent et sorties réseau suivent comme pour les jeux Lindbergh.
  - Test : interrupteur à bascule sur les bornes Namco (le menu dure tant qu'il est enclenché) : l'action Test est
    une bascule pour Dead Heat, avec un message à l'écran.
  - SDL 1.2 : plus aucune manette présentée au jeu (une manette n'est pas lue deux fois), les événements vont au
    loader (F10, F11, Échap, liaisons).
- Essais en mode agent (MinGW) : démarrage sans erreur, démo, « STEP ON THE GAS TO START » ; choix de voiture, de
  couleur et de ville au volant et à l'accélérateur ; photo (pas de caméra) ; course à San Francisco, 2e à
  152 km/h en boîte auto ; ressort et amortisseur envoyés au volant pendant la course ; menu de test (MENU, I/O TEST
  avec « I/F INITIALIZE (STEERING & GAS) ») entré par Test, parcouru avec Bas et Start, quitté en relâchant Test.
  Le reflect (couple) est resté à 0 pendant mes courses : son sens n'est pas vérifié.
- Plantage MSVC (6 lancements sur 10) : une exception Boost « Year is out of valid range: 1400..10000 ». Trouvé par
  un crochet temporaire sur l'affectation de l'année : `clTestMode` lit ses décalages d'horloge (+0x4dc..0x4e8)
  pendant sa construction, avant le chargement de la sauvegarde ; Linux donne de la mémoire neuve à zéro, Windows non
  (année ~50000). `malloc` et `operator new` du jeu rendent maintenant de la mémoire à zéro : 12 lancements sur 12.
  Cela peut expliquer d'autres plantages irréguliers (R-Tuned sous MSVC).
- `system()` sous Windows : seules les commandes traduites par le loader passent à cmd.exe. Les autres sont des
  commandes Linux (Dead Heat : `su -c 'date …'`, `sudo route del default`, `sudo ifconfig`, `sudo rm`,
  `sudo mount`…) : elles ne sont plus lancées et reçoivent le code de `/bin/sh` pour une commande introuvable (127).
  Avec le sudo de Windows activé, certaines auraient tourné en administrateur.
- Reste : le son à écouter (en mode agent caché il est coupé), le sens du reflect, une partie au volant réel.

### Dead Heat : étude (demande 37)
- `\\racecab1\C\racecab\Games\Dead Heat - Namco ES1` : `a.elf` (US DRIVE rév. 6273), `dh_emu.c` (patchs PCB ID,
  caméra, son), lancé par TeknoParrot (BudgieLoader). Copié : `games/deadheat/a.elf` seul.
- Bibliothèques : libSDL-1.2, libGL, libGLU, libstdc++.so.6, libpthread, librt, libz, libm, libgcc_s, libc, libdl.
- Manque au loader : les 18 fonctions SDL 1.2 utilisées (fenêtre OpenGL, événements, clavier, souris, manettes),
  une vingtaine de fonctions système (epoll, eventfd, pipe, `pthread_kill`, `pthread_sigmask`, `statvfs64`,
  `getpwuid_r`, `catopen`/`catgets`, `if_nametoindex`, `timegm`, `syscall`, `mlockall`...), les patchs de
  `dh_emu.c` aux adresses de cette version, une entrée de jeu, et sans doute le son 5.1 et la caméra (à couper dans
  `data/csv/config.csv`). Les commandes passent par une manette SDL d'après le README.

### Rapports d'aspect étirés et recadrés (demande 69)
- Avant l'alignement sur windowsloader (matin du 22/10), `4:3` et `16:9` remplissaient le cadre en déformant l'image ;
  l'alignement leur a donné les bandes noires. Les deux remplissages déformés reviennent sous leurs propres noms :
  `4:3_STRETCH` (un jeu 16:9 comprimé dans un cadre 4:3), `16:9_STRETCH` (un jeu 4:3 élargi).
- `4:3_CROP` et `16:9_CROP` : l'image remplit le cadre à ses proportions, la partie qui déborde coupée (les côtés d'un
  jeu 16:9 en 4:3, le haut et le bas d'un jeu 4:3 en 16:9) ; `CROP_POSITION` (−100 à gauche ou en haut, 0 au milieu,
  100 à droite ou en bas) place la partie gardée. Lu à chaque image : le curseur de F10 agit en direct.
- `blitPresent` : le cadre a la forme du rapport (la fenêtre aussi en `WINDOW`), placé par le mode d'affichage ; dans
  le cadre, l'image avec bandes, étirée ou recadrée (rectangle source du blit, qui garde aussi le recadrage de
  Chihiro).
- Vérifié en mode agent (`screen`, configurations par `-c`) : Tuning 720×540 en 16:9 (bandes, étiré, recadré à −100,
  0 et 100) ; Dead Heat Riders 1360×768 en 4:3 (bandes, étiré, recadré à −100, 0 et 100) ; F10 vu en lancement
  normal (liste et curseur).
- `CROP_BARREL` (demande 70) : le milieu du cadre (`BARREL_CENTER` % de lui) comme le recadrage le montre, les parties
  coupées comprimées sur les bords comme sur un cylindre vu de face : un point à l'arc s du bord du milieu se montre à
  sin(s / R), R le rayon (`BARREL_RADIUS` % du cadre), mis à l'échelle pour que le bord de l'image tombe sur celui du
  cadre, un quart de tour au plus (petit rayon : forte courbure au bord ; grand : compression presque uniforme). Un
  bord qui a moins d'image que de place s'étire seulement. `CROP_POSITION` déplace le milieu.
- Dessin : une bande de quadrilatères texturés (la texture du FBO), 64 pas par bord, en fonction fixe ; l'état GL du
  jeu sauvé et rendu autour (attributs, matrices, programme GLSL, programmes ARB et NV, combineurs NV).
- Vérifié en mode agent : Dead Heat Riders en 4:3 recadré (l'astérisque du coin, coupé sans courbure, revient au bord ;
  milieu 60/30/100/0 %, rayon 20/50/300 %, position −100) ; Tuning en 16:9 recadré (l'horloge en haut et « credits »
  en bas reviennent, comprimés ; les arêtes se courbent près des bords avec un petit rayon).

### Réglages par jeu et `--set` (demandes 71 et 72)
- `config.c` : `initConfig` connaît le jeu avant de lire le fichier ; quand le fichier est `linuxloader.ini` (celui du
  dossier courant ou du dossier d'écriture, pas un `-c` à un autre nom), `<nom court>.ini` du même dossier est lu à sa
  place s'il existe (« Settings of this game » dans le journal). C'est le même fichier que le picker cherchait déjà à
  côté du programme. `getConfigFilePath()` donne le fichier lu ; F10 y sauvegarde.
- F10 « Sauvegarder pour ce jeu » : `<nom court>.ini` à côté du fichier en cours, copié la première fois, puis écrit ;
  les sauvegardes suivantes y vont.
- `--set SECTION.CLE=VALEUR` (ou `--set=`), pris par `mainW.cpp` avant les arguments du jeu, appliqué par
  `iniSetValue` sur le fichier lu (ou sur les valeurs par défaut s'il n'y a pas de fichier) ; section sans casse, clé
  en majuscules ; jusqu'à 32. Décrit dans `--help`.
- Essais (mode agent, dossier de test) : `--set Display.ASPECT_RATIO=16:9_STRETCH` donne 960×540 sur Tuning ;
  `gaelcotuning.ini` présent : 960×540, absent : 720×540 ; fichier du jeu plus `--set …=4:3` : 720×540.
- Spécification commune (rapports, recadrage courbé, réglages par jeu, `--set`) envoyée à windowsloader, Flycast,
  Supermodel et sm2-emu à la demande de l'utilisateur.

### 4:3 avec bandes noires et résolution interne (demandes 44 à 46)
- `ASPECT_4_3_LETTERBOX` (3) : la fenêtre ou la zone d'écran prend la forme 4:3 (`blitDisplayAspect`), puis
  `blitPresent` place l'image à ses propres proportions dans ce cadre (bandes en haut et en bas pour une image plus
  large que 4:3, sur les côtés pour une plus étroite). Les bandes sont calculées en parts du cadre : en mode étiré,
  le cadre 4:3 est étiré à la fenêtre et les bandes le suivent (cas d'un écran 4:3 qui reçoit un signal 16:9).
- Résolution interne : `WIDTH`/`HEIGHT` de `[Display]` (`AUTO` = la taille native du jeu), appliqués par
  `patchResolution.c` quand le jeu a un patch ; la liste de F10 écrit ces deux clés. Prise en compte au lancement.
- Info-bulle de la liste (fermée et sur chaque entrée), d'après `patchResolution.c` :
  - essayés ici : OutRun au-delà de 800×480 (640×480 = mode Chihiro), SRTV, R-Tuned, Initial D 4 (le menu de
    service reste en 1360×768), Hummer et Hummer Extreme à toutes les tailles. Hummer ne se limite pas au
    2560×1440 du `kernel.nut` de TeknoParrot : `hummerRespatch` impose la taille choisie (demandes 25 et 28) ;
  - patchés, pas essayés : After Burner Climax, Harley-Davidson, Rambo, Too Spicy, Virtua Fighter 5,
    House of the Dead 4 et EX, Let's Go Jungle (toute taille), Initial D 5 (1360×768 et plus), HOTD4 Special
    (au-delà de 1024×768), Primeval Hunt (au-delà de 1280×480), Virtua Tennis 3 (au-delà de 1360×768),
    Let's Go Jungle Special (la hauteur suit la largeur en 16:9) ;
  - taille fixe : Ghost Squad Evolution, Mahjong Fight Club 4 ; les autres, Dead Heat compris : laisser Native.
- Commande d'agent `screen PATH` : l'image telle que la fenêtre la montre (aspect, mode, bandes), en BMP à la taille
  de la fenêtre ; `shot` reste l'image du jeu. Essais (`scratchpad/aspect_test.py`) :
  - Initial D 4, natif, 4:3 avec bandes, fenêtre : 1360×1020, image 1360×768 au centre, bandes de 126 pixels ;
  - même chose en fenêtre étirée : fenêtre 1360×768, le cadre 4:3 étiré, l'image sur 578 lignes au centre ;
  - OutRun, 1920×1080, 4:3 avec bandes : image du jeu 1920×1080, fenêtre 1920×1440, bandes de 180 pixels.
  Le premier essai d'OutRun restait en 800×480 : l'ini de test n'avait pas de ligne `WIDTH`, le script la
  remplaçait sans l'ajouter.

### Comparaison avec les autres forks (demande 20)
- **VooDooUdo2** (fusion d'Arkhist/main) : n'ouvre que les périphériques à rumble (`LEFTRIGHT`), donc ni vJoy ni la
  plupart des volants DirectInput ; effets recréés à chaque trame ; `81` ignoré, `83` → gain du périphérique, `85` →
  rumble, `87`/`88` journalisés, `8B` → autocentrage. Point fort : les pages `9D`/`9E` mémorisées et rejouées par `FB`.
  Leur `84` donne gauche = niveau positif, et c'est juste (voir plus bas) : le mien était inversé.
- **hyp36rmax** (`research/aer-01c-driveboard-recorder`) : enregistreur de trames et analyse du code d'OutRun 2 SP SDX
  (`DrCtrlDataSet`, `SetOutFactor`, tables de motifs, bit de sens `0x10` de `FB`). Pas de sortie SDL. Polarité moteur
  notée « OPEN — HARDWARE REQUIRED ». Sa capture a servi à reconstituer les pages d'OutRun.

### Pages 9D/9E/FB et sens du couple (demande 21)
- `DRIVEBOARD.md` : `9D index page` sélectionne un paramètre, `9E` l'écrit sur 14 bits ; 16 pages de 16 valeurs.
- Pages d'OutRun (capture hyp36rmax) : index 0 = `0x0010` partout, puis 15 échantillons autour de `0x80`. Exemples :
  page 0 `50 B0 B0 B0 B0` puis zéros (choc), pages C à F alternances `8C/72` ou `98/68` (vibrations). En partie,
  `FB 00 00` domine, puis `02`, `14`, `10`, `0B`, `04` ; le bit `0x10` joue la page dans l'autre sens.
- `forceFeedback.c` : table `pages[16][16]` dans `ServoBoard` (pages muettes au reset), `FB` lance la page, un
  échantillon toutes les `index 0` ms (16 ms, durée supposée, non mesurée), d'après le temps écoulé depuis le `FB`.
  L'échantillon s'ajoute au couple de `84`, puis gain, plafond et `FFB_STRENGTH` comme le reste. VooDooUdo2 jouait
  aussi l'index 0 comme un couple.
- Une partie d'OutRun (3 min) : 416 `FB`, premier pas 16-17 ms après, puis un pas toutes les 15-17 ms. Dans cette
  partie, la page 0 n'a pas reçu son index 1 (`9D 01 00` sans `9E`) ; la capture de hyp36rmax perd aussi des index 1.
- Sens : pour SDL, une direction cartésienne (1, 0) est une force venant de la droite, et `STEERING_AXIS` vaut la même
  chose (0x4000 sous Linux, 90° côté DirectInput, vu dans le journal vJoy). Un niveau positif pousse donc à gauche,
  comme le + de la carte : le signe est maintenant direct. BackForceFeeder lit aussi 90° comme « tourner à gauche ».
- `FFB_INVERT` (`[ForceFeedback]`, faux par défaut) et la case « Inverser le sens » de F10 retournent le couple
  (`84` et pages), pas le centre du ressort, qui est une position sur l'axe.

### Thread FFB (demande 22)
- Constat de flycast (session « Multi-Board », correctif `e815f019f`) : avec un SideWinder, Initial D tombait de 60 à
  30 images/s sur les vibreurs, CPU et GPU au repos. Chaque appel haptique SDL est un ou plusieurs rapports HID
  synchrones (DirectInput `SetParameters`, `Run`), envoyés presque à chaque image depuis le thread d'émulation.
- Ici, avant : trames appliquées dans le thread du jeu qui écrit sur la carte, timer des pages qui gardait le mutex
  pendant ses appels SDL, mode court vérifié dans la boucle d'événements.
- Maintenant : le thread du jeu met seulement à jour `ServoBoard` (drapeau `dirty`) et réveille le thread « FFB ».
  Ce thread attend un changement ou la prochaine échéance (pas de page, coupure du mode court), copie l'état sous
  `boardLock`, puis fait les appels SDL sans le verrou. Le dernier état gagne : un volant lent fait sauter des états
  (et des échantillons de page) au lieu de retarder le jeu. `sdlFfbTick` supprimé.
- Envois : un effet n'est renvoyé que s'il change (`memcmp`), et lancé (`Run`) seulement s'il ne tourne pas. Après
  une mise à jour en échec, il est arrêté puis renvoyé et relancé au changement suivant. Effets créés arrêtés.
- Partie d'OutRun identique, paquets reçus par vJoy : `Constant` 4 076 → 1 807, `EffectReport` 3 839 → 5,
  `Condition` 1 798 → 349.
- Pas de `SDL_LockJoysticks` autour des appels (piste de la session flycast contre la réacquisition DirectInput
  concurrente) : la boucle d'événements tourne dans le thread de rendu du jeu, qui attendrait de nouveau l'USB.
- Ne pas faire tourner deux programmes sur le FFB de vJoy en même temps : flycast a planté dans `pid.dll` pendant
  que linuxloader l'utilisait.

### Résolutions et rapports d'aspect (demande 28)
- Méthode : `scratchpad/matrix.ps1` lance chaque jeu avec un `-c test.ini` par combinaison (WIDTH, HEIGHT,
  DISPLAY_MODE, ASPECT_RATIO) et une capture interne temporaire (`LL_SHOT_EVERY`, lecture du framebuffer 0), puis
  `sheet.ps1` fait une planche par jeu. Écran physique 3072×1920 (affichage à 150 %).
- Fenêtre étirée, 640×480 à 1920×1080 :
  - OutRun : bon de 800×600 à 1920×1080 ; **noir en 640×480** (mode Chihiro : le jeu rend en 800×480 et le loader
    en garde le centre, mais la redirection du framebuffer 0 vers le FBO n'existait pas sous Windows).
  - SRTV : bon partout ; en 16:9 le jeu met lui-même des bandes noires (image 4:3 au centre de son framebuffer).
  - R-Tuned, Initial D 4 : bons partout (Initial D 4 a une démo en format cinéma).
  - Hummer : **bon en 1360×768 et 1920×1080**, rogné de 640×480 à 1280×720. Le patch de résolution
    (`hummerRespatch`) n'était appliqué qu'au-dessus de 1280×768 ; il marche donc avec le dump TeknoParrot malgré son
    `kernel.nut` en 2560×1440. Mes écrans « noirs » de la veille avec le patch forcé venaient des captures GDI
    (noires sur ces fenêtres OpenGL), pas du jeu : patch rétabli à toutes les tailles.

- Après correctifs (rendu hors écran, patch de Hummer à toutes les tailles) :
  - OutRun 640×480 (Chihiro) s'affiche ; OutRun, R-Tuned et SRTV en 3840×2160 : fenêtre réduite à 3050×1715,
    image complète mise à l'échelle ;
  - Hummer 640×480 à 1280×720 : image complète ;
  - fenêtre 1280×720 en ORIGINAL / 4:3 / 16:9 : en 4:3 la fenêtre passe à 1280×960 et l'image prend cette forme ;
  - plein écran étiré 1024×768 : l'image couvre les 3072×1920 ; plein écran 4:3 en 1280×720 : image de
    2560×1920 centrée, bandes sur les côtés. SRTV 1024×768 en plein écran étiré remplit enfin l'écran.
  - Tous les essais à 48–60 i/s.

### Rendu hors écran (demande 29)
- `blitStretching.c` : si l'image du jeu ne tient pas dans la fenêtre (mode Chihiro d'OutRun, fenêtre réduite,
  résolution plus grande que l'écran), le jeu dessine dans `fboId` (couleur + profondeur/stencil
  `GL_DEPTH24_STENCIL8`) à sa taille, et la seconde copie le met à l'échelle de la fenêtre. Activation à la volée
  (`blitOffscreen`), Windows seulement.
- `glHooks.cpp` : `glBindFramebuffer(EXT)(…, 0)` → `fboId` ; `glDrawBuffer` / `glReadBuffer` de `GL_BACK`,
  `GL_FRONT`… → `GL_COLOR_ATTACHMENT0` quand `fboId` est lié. Après le swap, `blitAfterSwap` rend au jeu sa liaison ;
  pendant le swap la fenêtre reste liée pour les surimpressions (FPS, F10).
- `blitWindowedSize` : une fenêtre plus grande que la zone utile de l'écran est réduite à celle-ci, proportions
  gardées (le jeu passe alors hors écran).

### Initial D 4 : shaders (demande 29)
- Initial D 4 importe `glProgramStringARB` : sous Windows il aboutissait au hook générique, sans passer par
  `gl_ProgramStringARB` et ses correctifs d'Initial D. Il y passe maintenant (`wrap_glProgramStringARB`).
- Les deux « invalid program header » : le jeu demande à Cg la chaîne d'un programme NULL (des centaines de fois) et
  `bridgeCgGetProgramString` renvoie le dernier programme compilé. Deux fois, c'était un programme de fragment
  (`!!ARBfp1.0`) pour une cible de sommets. `gl_ProgramStringARB` garde le dernier programme valide de chaque type et
  le réutilise quand l'en-tête ne correspond pas à la cible : plus aucun programme rejeté.
- Essayé sans effet sur les taches noires : les ombres en 2D (`idFsAti` : `ARB_fragment_program_shadow` retiré,
  `SHADOW2D` → `2D`), retiré. Cg compile tous les programmes (avertissements seulement).
- Les taches apparaissent aussi en l'air près des roues : ce sont des feuilles mortes qui volent, un effet visuel
  voulu (automne), confirmé par l'utilisateur. Rien à corriger.

### Alignement de pile hôte → jeu (demande 29)
- MSVC ne garde qu'un alignement de pile de 4 octets, alors que le code Linux i386 suppose `esp % 16 == 0` à chaque
  appel (accès SSE alignés à la pile). `elfLoader/elfCall.h` : `elfCall0` à `elfCall4` (MSVC, `__asm`) réalignent la
  pile avant d'appeler le jeu ; avec GCC/MinGW les appels restent directs (`#ifdef _MSC_VER`).
- Points d'appel hôte → jeu trouvés et alignés : callbacks GLUT (affichage, redimensionnement, visibilité, idle —
  la boucle principale d'OutRun), `__libc_start_main` (init, main, fini), `DT_INIT` / `DT_INIT_ARRAY`,
  entrée de thread (ancien `CallLinuxAligned`, remplacé), `pthread_once` (les deux versions enregistrées ; la seconde
  remplace la première), destructeurs de clés TLS, comparateurs de `qsort` / `bsearch` (`qsort_s` / `bsearch_s` avec
  le comparateur du jeu en contexte), gestionnaires de `signal` / `sigaction` (appelés par la CRT via
  `hostSignalHandler`, qui passe aussi le numéro Linux : SIGABRT vaut 6, pas 22).
- Non concernés : `__cxa_atexit` (gestionnaires jamais appelés), `dl_iterate_phdr` et `XSetErrorHandler` (jamais
  rappelés), l'entrée `_start` (pile Linux préparée et alignée par `LinuxStack::Setup`).

### R-Tuned et Initial D 4 (demande 27)
- Copiés avec robocopy (`/S /E /MT:16`) dans `games/rtuned` et `games/initiald4` (ignorés par git).
- Initial D 4 (`games/initiald4/id4.elf`, 3,05 Go, 9 147 fichiers) : détecté « Initial D Arcade Stage 4 Rev B »,
  60 i/s, mode démo affiché (logo CRIWARE, avertissement, voitures, titre). Taches noires sur la carrosserie
  et la route (des feuilles mortes, voulues, voir demande 29) ; et deux programmes ARB rejetés au chargement (« Error, line 1: invalid program header », position 0 :
  en-tête non reconnu, peut-être d'anciens programmes NVIDIA). La correction de shaders d'Initial D (`idFsAti`, qui
  retire `ARB_fragment_program_shadow`) n'est appliquée que sur ATI. Carte servo non émulée en `AUTO`
  (`emulateDriveboard = 0`), donc pas de retour de force par défaut.
- R-Tuned (`games/rtuned/dsr`, variantes TeknoParrot `dsr_HD`, `dsr_VGA`, `*_FFB`) : 1,37 Go ; 4 756 fichiers non
  copiés, tous dans `drv/` et `drv.old/` (pilote NVIDIA de la borne, liens Linux), inutiles ici.
  - Premier lancement : « Unresolved symbol called: ldiv », puis `rmdir`. Liste des imports de `dsr` comparée aux
    ponts (`MAP`, `m_VTables`) : 12 fonctions de la libc manquaient. Ajoutées : `ldiv`, `difftime`, `ldexp`,
    `roundf` (mathBridge), `rmdir`, `rewinddir`, `readdir64_r`, `glob64`, `globfree64` (filesystemBridge, `glob64`
    gérant les jokers du dernier composant du chemin), `mount`, `umount`, `mtrace`, `muntrace` (sans effet).
  - `div` / `ldiv` renvoient une structure : l'ABI i386 Linux la renvoie par un pointeur caché passé en premier, que
    l'appelé dépile (`ret $4`, vu au point d'appel de `dsr`), alors que MSVC la renverrait dans edx:eax. L'ancien
    `bridge_div` était donc faux (aucun jeu testé ne l'appelait) : remplacé par un thunk en assembleur, MSVC et GCC.
  - Résultat : 50 i/s, démarrage système, logo SEGA et scènes de démo sans défaut visible.
- Hummer importe aussi `readdir64_r` (maintenant fourni) : toujours 60 i/s, après ~70 s de chargement lent comme
  avant.
- Capture : la capture GDI des fenêtres OpenGL est noire ici ; captures faites depuis le loader (aide temporaire,
  retirée).

### Page de contrôles façon Flycast (demande 26)
- Référence : `core/ui/settings_controls.cpp` de Flycast (« Périphériques Physiques » avec Lier / Préférences, page
  plein écran « Liaisons Contrôleur » avec Fermer, Réinitialiser…, le jeu de contrôles, puis Lier / Délier par action).
- Onglet Contrôles (`guiControls.cpp`, réécrit) :
  - **Périphériques** : clavier, souris, puis chaque manette (GCn / JOYn) ou joystick (JOYn), vJoy compris, avec
    leur préfixe dans `controls.ini` et un bouton « Lier » ; « (retour de force) » sur le premier quand son haptique
    est ouvert ;
  - **Retour de force** : intensité et inversion du sens (l'onglet Retour de force est supprimé) ;
  - **Zones mortes et options** : les clés de `[Config]` dans l'ordre du fichier (curseurs pour `*_DeadZone`, cases
    pour `*_Toggle`, nombres sinon).
- Page d'un périphérique (popup plein écran opaque) : Fermer (enregistre `controls.ini` et recharge les liaisons en
  jeu), Réinitialiser… (liaisons de ce périphérique reprises d'un `controls.ini` par défaut généré par
  `createDefaultControlsIni`), type de jeu. Puis « Tous les jeux » et le type choisi, une barre de titre par joueur ;
  par action : la liaison de ce périphérique seul en clair (« Axe 1 - », « Bouton 4 », « Chapeau 0 haut »…), une jauge
  en direct (barre centrée avec zone morte, barre de pédale, ou voyant), Lier / Délier. Lier et Délier ne touchent
  qu'aux alternatives de ce périphérique : celles des autres restent.
- Capture limitée au périphérique de la page ; la souris annule par Échap seulement (un clic serait sa commande) et
  lie `MOUSE_AXIS_X/Y` pour les actions analogiques.
- L'indication « Jeu en pause » passe derrière les fenêtres, pour ne pas chevaucher la page.
- Piège : `iniSave` renvoie 1 en cas de succès (son commentaire dit 0).
- Test : captures faites par le loader (la capture GDI des fenêtres OpenGL est noire ici, même hors premier plan) et
  clics simulés ; l'affichage est à 150 %, un PowerShell sans prise en charge du DPI voit des coordonnées / 1,5.

### Hummer : carte servo en AUTO et résolution (demandes 24 et 25)
- `gameData.c` : les 4 entrées Hummer avaient `emulateDriveboard = 0`, donc en `EMULATE_DRIVEBOARD = AUTO` le port série
  de la carte n'était jamais ouvert et le volant ne recevait rien (il fallait `-c hummer.ini`). Passées à 1 :
  `patch.c` prévoyait déjà, pour chacune, un patch de carte servo appliqué seulement si elle est émulée. Vérifié sur
  Extreme avec la config par défaut (ressort, amortisseur, 77 salves de sinus). Harley et Initial D 4/5 ont le même
  `0`, laissé tel quel : pas de dump de Harley, et Initial D partage ses ports série avec le lecteur de cartes.
- Résolution : le dump TeknoParrot de Hummer Extreme a son `data-hummer/config/kernel.nut` modifié en 2560×1440
  (`kernel.nut.org` = 1280×768) et un ELF « pas propre ». En `AUTO`, le loader ouvre une fenêtre de 1280×768 et le jeu
  y dessine du 2560×1440 : seul le quart inférieur gauche est visible. Le patch de résolution (`hummerRespatch`,
  appels `clSQObject::get<int>("SCREEN_XSIZE"...)`) est sauté en ≤ 1280×768.
- Essayé puis annulé : appliquer toujours `hummerRespatch`, et servir un `kernel.nut` réécrit en 1280×768 (copie
  identique hors tailles). Dans les deux cas le jeu reste bloqué au démarrage (écran noir, aucune initialisation de
  la carte servo vers 40 s). Ce dump ne tourne qu'en 2560×1440.
- Piège de test : Hummer reste noir jusqu'à ~190 s sans pièce, même avec l'ancienne release ; comparer aux mêmes
  instants et avec les entrées vJoy.
- Correctif proposé en tâche séparée : faire rendre le jeu dans un FBO à sa taille puis le mettre à l'échelle de la
  fenêtre (comme la redirection du FB0 du mode Chihiro d'OutRun).

### Pause du jeu avec F10 (demande 23)
- Avant : la fenêtre était dessinée par-dessus l'image à chaque image, le jeu continuait, et elle restait invisible
  en partie.
- `blitStretching.c` : la copie de l'image du jeu vers la fenêtre devient `blitPresent`. Si F10 est ouvert,
  `blitSettingsPause` garde le thread du jeu dans son swap : boucle à ~60 Hz qui réaffiche la dernière image du jeu
  (gardée dans le FBO, toujours à la bonne taille même si la fenêtre change), dessine les paramètres, échange et
  traite les événements. À la fermeture, l'image du jeu est réaffichée sans les paramètres, puis le jeu repart.
- Pendant la pause : forces du volant nulles (`sdlFfbPause`), moteur FAudio de libsegaapi arrêté (`segaapiPause`),
  périphérique SDL d'alsa2sdl en pause (`alsaPause`, et `snd_pcm_start` ne le relance pas).
- `guiOverlay.cpp` : tout l'état fixe est empilé (`glPushAttrib`/`glPushClientAttrib`) puis neutralisé autour
  d'ImGui : brouillard, test alpha, éclairage, plans de coupe, alpha-to-coverage, sRGB, toutes les unités de
  texture, matrice de texture, équation de mélange, tableaux d'attributs génériques.
- Indication en haut à gauche : « Jeu en pause - F10 : fermer les paramètres ».
- Vérifié avec F10 simulé en pleine course (aide de test retirée ensuite), capture lue depuis le framebuffer 0 :
  fenêtre et indication visibles devant l'image figée sur OutRun et SRTV ; reprise normale (OutRun : chrono 0'15"07
  à l'ouverture, 0'18"02 trois secondes après la fermeture, 5 s de pause) ; ressort et amortisseur à zéro pendant
  la pause puis rétablis (journal vJoy). Hummer (`-c hummer.ini`) : pause et reprise, sinus `85` à 203 s.
- Une première capture lisait le FBO (l'image du jeu seule) et faisait croire la fenêtre absente.

### Maximum Tune 3 / 3DX+ : LINK = AUTO (05/12)
- `[Game.mt3]` / `[Game.mt3dx]` `LINK` : `OFF` (le menu de test décide, comme avant) ou `AUTO` ; `LINK_WAIT` (ms,
  2500 par défaut). Le lanceur SOLO/LAN passe `--set Game.LINK=AUTO`.
- `redirections/lanLink.c` : comme le LINK = AUTO de windowsloader. Broadcast UDP 50766 (le jeu prend 50765) sur le
  réseau de `sharedLanAddress`, message `LLLINK1 <jeu> <tag> <numéro> <choisi> <âge>`. Écoute LINK_WAIT ms, puis le
  plus petit numéro libre ; les bornes qui choisissent en même temps sont départagées par l'ordre de démarrage
  (l'âge, à 300 ms près), puis l'adresse, puis le tag ; conflit vérifié 600 ms (4 essais). Ensuite annonce toutes
  les 500 ms ; une borne qui se tait 5 s n'est plus comptée.
- `patch.c` : `clTestMode::getPcbId` rend numéro - 1, `clTestMode::getTotalMachine` le plus grand numéro entendu
  (trouvés par `findStaticFnAddr`, les mêmes symboles dans MT3 et 3DX+). `maximumTuneLinked` est vrai en AUTO :
  eth0 est l'adresse du PC même seul, une borne qui démarre plus tard rejoint.
- Vérifié ici avec 3 copies (dossiers d'écriture séparés) : bornes 1, 2, 3 dans l'ordre de démarrage, TOTAL MACHINE
  3, PCB ID 0/1/2, le jeu démarre. Pas essayé entre deux bornes (les copies d'un PC ont la même adresse, le lien du
  jeu ne peut pas s'y faire) ; le pare-feu doit laisser passer UDP 50766 pour linuxloader.exe.

- Dead Heat et Maximum Heat 3D (même moteur, ELF avec symboles `clNet`) : `[Game.deadheat]` / `[Game.maxheat3d]`
  LINK = AUTO. `clNet::setPcbId` (0 pour la borne 1, borné 0..3) et `clNet::setTotalMachine` (borné à 4) reçoivent
  ceux du lien quoi que passe le menu de test (`trampolineHook`), `clNet::getTotalMachine` rend les bornes liées
  maintenant ; l'adresse de Maximum Heat 3D va dans le réseau du PC même seul (`namcoLinkAddress`). Ici : borne 1
  et 2 trouvées, puis le jeu s'arrête sur son contrôle de processeur Intel (« not built to run on the processor »,
  ce PC), comme sans AUTO : pas vu en jeu.

- Fenêtre de lancement (choix du propriétaire, 05/12) : l'écoute du début dure jusqu'à LINK_WAIT (10 s par défaut)
  après le démarrage de la première borne encore en train de choisir (âge dans les messages) ; toutes les bornes
  lancées dans la fenêtre choisissent ensemble et connaissent leur nombre (`lanLinkStartCount`), une borne lancée
  quand les autres jouent attend 1,5 s. `lanLinkAddress(k)` donne l'adresse de la borne k. Essayé ici : deuxième
  copie lancée 3 à 4 s après la première, les deux choisissent au même moment, total 2.
- R-Tuned : sa SRAM (dossier d'écriture) prend LINK ID et nombre de bornes du lien (CRC refait, bloc recopié en
  0x1c000), les adresses `rtunedIPs` celles des bornes trouvées. Ici, 2 copies : SRAM 1/2 et 2/2, le jeu démarre.
  Sans SRAM (premier lancement), rien n'est changé : le jeu la fait, l'AUTO vaut au lancement suivant.
- Tokyo Cop et Tuning Race : leurs `switch.bin` (save0 et save1, somme refaite). Tokyo Cop : maître (borne 1) ou
  esclave, adresse du maître en +0x34, la sienne en +0x2c, 2 bornes au plus. Tuning Race : numéro de link en +0x5c,
  `save0|1/switch.bin` relatifs au dossier du jeu. La copie de Tokyo Cop de la bibliothèque n'a que `home` : la
  racine de l'image n'était pas reconnue (il faut `home`, `etc`, `lib`, `bin`), le jeu ne trouvait pas ses
  `switch.bin` (« ERROR: Unable to open file! », aussi sans AUTO). La racine est maintenant aussi le dossier dont
  `home` contient le jeu. Ici, 2 copies de Tokyo Cop : maître et esclave, le jeu démarre. Tuning Race plante ici
  peu après le démarrage avec ou sans AUTO (accès mémoire, pas cherché) : `switch.bin` écrits, pas vu en jeu.
- Cruis'n Blast : ses réglages `networked` (1) et `machineID` (numéro - 1) écrits comme le jeu les sauve (trois
  copies, 0x14, SHA-1 du texte avec son zéro final par CryptoAPI, longueur, texte) ; son link trouve ensuite les
  autres, une borne lancée plus tard aussi. Ici : fichiers lus par le jeu (« Network adjustment is on »), la
  seconde copie s'arrête sur « Net_Init failed » (même port UDP 46500 sur un seul PC, attendu).
- Hummer Extreme (SBST) : `clSqAppConf::setTotalMachine` (0x8159214) détourné. Il met LINK ID = numéro - 1
  (`clSqAppConf` +8 et sauvegarde +0x50), TOTAL MACHINE = bornes lancées dans la fenêtre (+0xc, sauvegarde +0x54) et
  le drapeau link (+4). Sa table de quatre adresses (0x9C2FE90) prend celles des bornes trouvées. Son eth0 est
  l'adresse de la borne. Ici, 2 copies : LINK ID 1 et 2, TOTAL 2, les deux démarrent.
- Sega Race TV : `CGameAssignSetting::GetCabinetID` (0x8178850, seul lecteur du CABINET ID, scène de connexion)
  rend numéro - 1 (0 MAIN, 1 à 3 SUB), ou 4 (Stand Alone) pour une borne lancée seule. Le réglage du menu de test
  n'est pas touché. `inet_addr` change 192.168.49.k (l'adresse du CABINET ID k - 1) en l'adresse de la borne k ;
  eth0 et `GetLanParam` prennent celle de la borne. Ici, 2 copies : MAIN et SUB, les deux démarrent ; la recherche
  du MAIN n'est pas vue (un seul PC).
- OutRun 2 SP SDX Rev A : `asgGetLinkId` et `asgGetTotalMachine` (0x80598c2, 0x80598d6) rendent le numéro et les
  bornes lancées dans la fenêtre (1 seul : pas de link). Trampoline sur `nlCbPrepare` (0x8107924) :
  - l'adresse et le masque passés au jeu (ceux de l'EEPROM) deviennent ceux du PC, pour son broadcast ;
  - après l'appel, la table des adresses des nœuds (0x8670c70, textes en 0x8670c80) prend celles des bornes
    trouvées. Le jeu les calculait « adresse - LINK ID + n », et `recvThread` reconnaît chaque nœud à l'adresse
    source : les PC n'ont donc plus besoin d'adresses qui se suivent.

  Ici, 2 copies : LINK ID 1 et 2, TOTAL 2, « network ready » nœud 1 et 2 sur 2. Pas la Rev 0 (`OUTRUN_2_SP_SDX_SBMB`,
  autres adresses).
- Initial D 4 Export Rev B à D et Initial D 5 Export 2.0 (et Rev A) : deux sièges. Le numéro du link devient
  `ID_SEAT` (1 ou 2, le détour de `getSeatNumber` existant), les deux adresses `ID_IP_SEAT_1` et 2 (la table du jeu,
  patchée aussi sans `ENABLE_NETWORK_PATCHES`), eth0 l'adresse de la borne ; une borne lancée seule joue seule
  (`ID_SEAT` S). Les autres versions (Initial D 4 japonais, sans table) n'ont pas l'option. Ici, 2 copies de chacun
  (ID4 Export Rev D, ID5 Export 2.0) : sièges 1 et 2 lus par le jeu, les deux démarrent.

## Diagnostic temporaire
Tout retiré le 19/10 (hooks SRTV, captures BMP, journal des trames, aides de test du picker).
