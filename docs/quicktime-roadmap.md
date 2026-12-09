# D4RLING — feuille de route QuickTime 7 et QTKit

Date de cadrage : 9 décembre 2026.
Statut : décision de pilotage et propositions de lots, non qualification technique.
Base documentaire : `ba1140656032aea1b037073ed486724933556f6d` (fork D4rling, master).

## 1. Finalité et périmètre

Reconstruire des briques multimédias réutilisables dans Darling, plutôt qu'une succession de contournements propres à Logic. QuickTime 7 (Movie Toolbox i386) et QTKit forment un chantier autonome. Les applications historiques SoundHack, Logic Pro 8, Soundtrack Pro 2, MainStage et WaveBurner sont des cibles de validation, pas des compatibilités acquises. D'autres applications pourront bénéficier des mêmes API.

Le jalon musical visé pour décembre 2027 est ambitieux et non contractuel : première fenêtre de Logic Pro 8 sous Linux, projet simple et première restitution de notes par EXS24 authentique. Ne pas attendre la couverture exhaustive de QuickTime pour tenter un scénario pertinent quand ses prérequis sont prêts et que son exécution est autorisée.

**Arbitrage du 9 décembre :** concentrer le développement direct sur QuickTime/QTKit. Mettre les développements locaux Carbon et Cocoa/AppKit en pause, conserver leurs candidats et leurs preuves, suivre les travaux de Darling upstream. Intégrer ensuite des révisions cohérentes et qualifier les interfaces effectivement nécessaires. Ne pas supposer que l'amont résoudra tous les blocages. Cette orientation remplace l'ordre des prochains travaux Carbon/SoundHack proposé dans la consolidation antérieure du même jour ; elle n'efface aucun échec ni critère de qualification. Une exception se décide sur un obstacle exécuté et documenté, sans doublonner un travail amont.

## 2. Tableau de bord initial

Les valeurs ci-dessous reprennent la grille de pilotage discutée avec le responsable, à dix familles de poids égaux. Elles sont des **indices heuristiques de maturité**, pas un pourcentage des API Apple implémentées, du code ou du temps restant. Le 0 signifie « couverture non établie dans cette grille », non « aucun code existant ». Le 100 signifiera que le périmètre fonctionnel explicitement convenu est terminé, qualifié et intégré, non que toutes les API historiques d'Apple sont reproduites.

| Identifiant | Brique QuickTime | Indice initial | Acquis ou limite | Prochain résultat utile |
| --- | --- | ---: | --- | --- |
| B01 | TimeRecord, TimeBase, synchronisation | 50 % | Candidat i386 construit ; horloge comparée, écarts de conversion subsistants | Une conversion commune, contrat normal documenté, contributions séparées |
| B02 | Lecture de fichiers et conteneurs | 25 % | Chemins MOV bornés ; couverture des formats non exhaustive | Ouvrir un média original de test, lire pistes/durée, propager les erreurs |
| B03 | Création, écriture et montage | 25 % | Témoins d'écriture et listes d'édition ; limites connues | Écrire puis rouvrir un MOV, préserver les durées, exercer une édition |
| B04 | Audio multimédia | 25 % | PCM et lecture audio bornés sur les bancs historiques | Extraire et restituer un PCM identifié via la route audio qualifiée |
| B05 | Moteur et contrôleur de lecture | 25 % | Horloge et transport partiellement qualifiés ; contrôleur non établi | Play/pause/seek/stop/fin de segment, puis contrôleur utilisable |
| B06 | Graphisme et images | 25 % | Témoin graphique/TIFF et intégrations ciblées ; pas de rendu vidéo complet | Image et dimensions correctes, erreurs et cycle de vie |
| B07 | Vidéo et codecs | 0 % | Couverture de décodage vidéo non établie dans cette grille | Première piste vidéo synthétique décodée et chronométrée |
| B08 | Importateurs et convertisseurs génériques | 0 % | Contrats et fournisseurs à inventorier, sans présumer l'absence de code | Un import/export sur format choisi pour un besoin réel |
| B09 | Capture et streaming | 0 % | Non évalué | Définir un cas d'usage et un protocole avant d'implémenter |
| B10 | Effets et médias spécialisés | 0 % | Non évalué | Sélectionner les fonctionnalités nécessaires à une application |
| K01 | QTKit (façade Objective-C) | Non évalué | Couverture fonctionnelle actuelle non établie | Inventaire réutilisé puis cycle de vie et lecture sur le moteur QuickTime |

Indice provisoire QuickTime seul : (50 + 5 × 25) / 10 = **17,5 %**, ordre de grandeur 15–20 %. QTKit est suivi séparément : pas de nouveau dénominateur ni de score arbitraire. Ce barème n'est pas pondéré par la complexité. Un progrès de 25 à 75 % sur deux familles augmente l'indice de dix points, sans démontrer dix points de compatibilité supplémentaires avec Apple.

Pour les mises à jour, conserver le même périmètre et remplacer progressivement les estimations par des contrats fonctionnels vérifiables. Publier pour chaque brique le périmètre retenu, le nombre de contrats implémentés, qualifiés en invité i386 et intégrés upstream (trois états distincts), les limites, la révision et le prochain critère. Un simple export de symbole, un stub, une compilation ou un grand nombre de mesures ne justifie pas une hausse de maturité. Une évolution du dénominateur doit être explicite. Aucun pourcentage global de Logic n'est déduit de cette grille.

## 3. Acquis et limites à préserver

Les résultats suivants sont **rapportés** par les lots privés et consignés dans [PROJECT_STATE](../PROJECT_STATE.md), pas rejoués pour cette note :

- QT-UP17-E-R9 / oracle 13 : six témoins i386 et cible QuickTime CMake sur base amont `501f4df2`. Résultats bornés ; intégration générale non démontrée.
- Oracles 14–17 : continuité du corpus de référence Apple après changement de build Mojave, comparaison temporelle et divergences numériques conservées. Pas de conformité Apple générale.
- La revue du 9 décembre propose de supprimer la double arithmétique. Les gains sont prévisionnels : une seule vérification du candidat corrigé reste nécessaire. AddTime/SubtractTime gardent leur besoin de preuve propre.
- Les travaux audio et graphiques SoundHack démontrent des chemins partiels, pas un SoundHack intégralement utilisable.
- Logic : le banc privé du 18 novembre a atteint le chargement des images de sa fermeture, mais pas le point d'entrée ; sa reprise n'est pas établie. La résolution d'un symbole sur témoin ne prouve pas le franchissement dans Logic.

Conserver les rapports, recettes, sources licites et entrées nécessaires en stockage persistant. Les preuves et inventaires dérivés de logiciels propriétaires restent privés ; aucune publication de binaires Apple, de tables d'imports privées, de médias ou de traces brutes. [AGENTS.md](../AGENTS.md) et AGT-015 restent applicables.

## 4. Séquence de développement et critères de sortie

Les identifiants de lots ci-dessous sont des sous-chantiers de pilotage ; ils complètent les jalons existants QT1–QT5 dans [ROADMAP](../ROADMAP.md#q--quicktime--qtkit-jalon-autonome) sans les remplacer.

| Lot | Priorité et dépendances | Livrable / critère de sortie |
| --- | --- | --- |
| QT-R0 | Immédiate, prérequis de toute mutation | Candidat sauvegardé durablement, base exacte, patch et preuves retrouvables ; inventaire Git borné des changements non publiés. Pas de promotion de code non relu. |
| QT-R1 | B01, après R0 | Unifier ConvertTimeScale, AddTime/SubtractTime et TimeBase avec l'arithmétique existante ; définir arrondi et débordement à partir des contrats publics et observations autorisées. Une reconstruction ciblée, une matrice existante et tests négatifs pertinents. Ne pas poursuivre les hypothèses extrêmes sans besoin démontré. |
| QT-R2 | B05, contrat B01 stabilisé | Horloge de film et transport autonome : démarrer, arrêter, positionner, gérer vitesse/segment et fin. Réutiliser témoins ; distinguer horloge et lecture réelle. |
| QT-R3 | B02/B03/B04/B08 ; interfaces partagées fixées | Lecture/écriture MOV et pistes, extraction PCM, édition et import/export choisis pour un scénario utile. Tests de fichiers invalides et aller-retour ; audio réellement confirmé. |
| QT-R4 | B06/B07 ; interfaces médias R2/R3 | Première piste vidéo et image affichée, synchronisation A/V. Évaluer les bibliothèques libres existantes, notamment FFmpeg, licence, ABI et disponibilité i386 avant tout choix ou intégration. |
| QT-R5 | K01 ; contrats du moteur stabilisés | Façade QTKit minimale pour un scénario réel ; cycle de vie, erreurs et lecture à travers le moteur partagé ; aucun doublon de moteur. |
| QT-R6 | B09/B10, en fonction des usages | Lots optionnels ou ultérieurs, uniquement quand un besoin applicatif ou un contrat indépendant justifie l'effort. |
| QT-R7 | Convergence incrémentale, pas un préalable à tout essai | Synchroniser les révisions amont utiles, vérifier les interfaces, qualifier un parcours réel autorisé ; conserver une installation de référence reproductible. |

Découpage des contributions immédiatement envisagées : (1) TimeRecord, (2) TimeBase, (3) horloge de film. Chaque contribution est relue indépendamment, identifie sa base amont et ses limites, et satisfait ses propres critères. Ne pas revendiquer des qualifications anciennes pour un autre binaire. Les PR upstream font l'objet de missions distinctes.

## 5. Organisation parallèle proposée

Une conversation par domaine avec objectif, responsable de fichiers, contrat public et critère de sortie. Le dépôt canonique `master` est le point commun ; pas de nouveaux clones ou branches permanentes pour la seule coordination. Les lots privés utilisent les espaces persistants autorisés ; seul l'intégrateur désigné modifie les fichiers partagés.

| Conversation | Mission | Écritures de production |
| --- | --- | --- |
| Coordination / intégration | Tenir la roadmap, arbitrer, vérifier les bases, intégrer les contributions relues | Documents de pilotage et intégration séquentielle des contrats partagés |
| QuickTime — Temps | B01, QT-R1 : arithmétique commune et TimeBase | Candidat temporel existant, après sauvegarde ; propriétaire unique du contrat temporel |
| QuickTime — Lecture | B05, QT-R2 : horloge de film et transport | Fichiers de lecture dédiés, contrat temporel consommé en lecture seule |
| QuickTime — Médias | B02/B03/B04/B08, QT-R3 : fichiers, pistes, PCM, import/export | Fichiers médias dédiés ; contrats temporels/lecture non modifiés sans coordination |
| QuickTime — Vidéo / QTKit | B06/B07/K01 : conception des interfaces, puis lots distincts | Fichiers dédiés après disponibilité des contrats ; pas de modification de Carbon/Cocoa |
| Référence Apple et intégration amont | Réutiliser Mojave et les oracles acquis ; vérifier les changements upstream et les interfaces | Preuves privées et notes ; pas d'édition simultanée du moteur |

Cette répartition n'autorise aucun agent supplémentaire, build ou lancement de logiciel. Avant de commencer une mission, réserver les **chemins exacts** après lecture du code et du diff réel ; si deux lots touchent QuickTime.c, les headers publics, CMake ou les mêmes tests, sérialiser ces modifications ou les confier à l'intégrateur. Les lots indépendants peuvent progresser en parallèle ; une dépendance bloquée ne doit pas entraîner une nouvelle campagne générale. Le correctif temporel déjà confié à Work n'est pas dupliqué. Claude Code n'est pas engagé dans ces lots ; toute nouvelle revue externe reste un arbitrage séparé.

À chaque livraison : identifiant, base SHA, chemins réservés, correction réelle, preuve proportionnée, limites, statut local/amont, lien du checkpoint et prochaine action. Arrêt après le résultat utile ; réutiliser les acquis, pas de tests massifs sans modification ou question discriminante.

## 6. Jalons applicatifs communs

Les cibles restent dans le périmètre de leurs licences et nécessitent une mission d'exécution explicite. Le succès se mesure par des parcours, pas par le seul chargement de symboles.

| Jalon | Critère observable |
| --- | --- |
| J1 — QuickTime autonome | Cycle ouverture/lecture/fermeture d'un média original de test, erreurs propagées ; critères QT1 et QT3 selon périmètre |
| J2 — Lecture et vidéo | Play/pause/seek, dimensions, cadence, rendu et synchronisation A/V ; QT2 et QT4 quand les prérequis sont présents |
| J3 — SoundHack | Fenêtre, commande de menu, lecture audio puis arrêt/reprise et fermeture normale ; distinguer les défauts de QuickTime et ceux des fournisseurs graphiques |
| J4 — Logic Pro 8 | Banc i386 durable et isolé, point d'entrée puis première fenêtre ; relever le premier obstacle réel |
| J5 — Projet musical | Créer/sauvegarder/rouvrir un projet, MIDI élémentaire, EXS24 authentique et restitution sonore mesurée/entendue ; pas d'équivalence proclamée à un substitut |
| J6 — Autres applications | Soundtrack Pro, MainStage, WaveBurner et autres clients légitimes ; sélectionner un parcours à la fois et réutiliser les correctifs communs |

Les chantiers ProKit/frameworks privés, CoreAudio/Audio Units, CoreMIDI et runtime i386 restent suivis par les axes existants de la roadmap générale. Carbon et Cocoa sont des dépendances de convergence, non des chantiers locaux prioritaires. La première fenêtre ne vaut pas Logic Studio entièrement utilisable.

## Références de reprise

- [État du projet et preuves datées](../PROJECT_STATE.md)
- [Roadmap générale, critères QT1–QT5 et axes R/U/A/M/L](../ROADMAP.md)
- [Contrat de travail et publication](../AGENTS.md)
- [Cible musicale Logic Studio 8](decisions/cible-musicale-logic8-2026-11-08.md)
- [Exigences audio et chantiers](decisions/logic8-exigences-audio-et-chantiers-2026-11-08.md)
- [Suivi historique Logic](logic8-progress.md)

**Limites de la présente publication :** plan documentaire seulement. Aucun nouveau test, build, rebase, exécution Apple/Darling, intégration de candidat ni publication upstream. Les résultats privés restent rapportés et la maturité estimée reste révisable. Les dates sont des cibles, pas des garanties.
