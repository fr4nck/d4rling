# QT-SYNC-01 — QuickTime amont et checkpoint QT-UP14-R11 (28 novembre 2026)

**SRC (GitHub) + TEST rapporté (5700X), non rejoué depuis GitHub.**
Capitalisation documentaire uniquement. Ni intégration de QT-UP14, ni
synchronisation du code de production, ni nouvelle PR amont.

## Références Git observées

| Référence | SHA |
| --- | --- |
| D4rling master avant checkpoint | `45fadb00eb086bed35471b4c01b18abb2a1ff027` |
| Darling master consulté | `e7f5b46052768d9064ac647afadcf0e3fd8e3525` |
| Ancêtre commun | `36536a662356001194a7cfad2b42b509003d6bd8` |
| Fusion amont #2687 | `d56c6c1fa0f8ee5e52ad7bfbe2362fb373151ec8` |
| Fusion amont #2732 | `7c00fc83e5fb8c581ffbe2705257aa219a069d46` |

Comparaison GitHub : 1 954 commits propres à l'amont, 444 propres à
D4rling. Ne pas effectuer de fusion générale ni remplacer un fichier
de D4rling par la version amont sans examiner les divergences.

- [#2687](https://github.com/darlinghq/darling/pull/2687), fusionnée :
  reprend les contributions #2681, #2682, #2683 avec les compléments
  du mainteneur (notamment le FSSpec de racine de volume).
- [#2732](https://github.com/darlinghq/darling/pull/2732), fusionnée :
  reprend #2726, #2727, #2728 et #2730 en conservant les commits et leurs
  auteurs. Lecture/écriture MOV PCM i386, navigation des médias,
  sélection de pistes, PtrToXHand. Limites annoncées par le mainteneur :
  absence de listes d'édition et de films en fork de ressources ;
  PCM 16 bits twos/sowt, plafond 64 MiB, écriture partielle possible
  en cas d'erreur du File Manager.

**SRC — HEAD amont plus récent que #2732.** Les fichiers
`qt_timeline.c/.h` et `QTGraphicsImporter.c` existent maintenant dans
QuickTime. La lecture de
[`QuickTime.c`](https://github.com/darlinghq/darling/blob/e7f5b46052768d9064ac647afadcf0e3fd8e3525/src/frameworks/QuickTime/src/QuickTime.c)
confirme que DeleteTrackSegment, InsertEmptyTrackSegment, SetTrackOffset,
TrackTimeToMediaTime, GetTrackEditRate et GetTrackNextInterestingTime
restent des stubs à cette révision. InsertMediaIntoTrack limite
l'insertion à la fin de la piste, à la vitesse normale. SetMovieTimeScale
utilise le nouveau modèle qt_timeline. QT-UP14 reste pertinent, mais
un nouveau delta doit tenir compte de ces changements.

## Checkpoint privé QT-UP14 R7–R11

D'après les rapports opérateur du 28/11/2026 (Debian WSL2 sur 5700X),
sans exécution ni accès direct au banc depuis la session GitHub :

| Élément | Résultat rapporté |
| --- | --- |
| R7 régressions / writer / temps MOV | 15 786 / 416 / 1 080 contrôles réutilisés |
| R7 modèle natif / frontières publiques | 877 339 / 4 098 contrôles réutilisés |
| R9 compilation du témoin natif original | PASS, ASan + UBSan, 3 wrappers d'allocation, sans adaptateur |
| R9 fuzzing original | PASS, 4 000 itérations, 5 410 allers-retours, 95 592 mutations, 40 fixtures, 0 violation |
| R9 traces | PASS sur deux traces reconstruites ; traces historiques non retrouvées |
| R9 comparaison des frontières | 12/12 observations concordent avec le modèle reconstruit ; oracle Apple non établi |
| R9 intégrité | 27 entrées protégées inchangées ; manifeste de 95 exports vérifié |
| R10 relecture | 11 entrées contrôlées, 0 changement |
| R11 | témoin original et version numérotée récupérés, 0 changement |

Empreintes SHA-256 rapportées :
- QuickTime corrigé : `550abb52d30dd4ebb200ccefa271e70b3762b3e0b71d0066a807d3198c588682`.
- Source corrigée (identifiant de campagne) : `4b212be13c3cc371e8de90a4369d4de1b4f149be434a0f48d937a9a3a42357c4`.
- Témoin public original C : `01a0a5007f66a287ad30be8105e67b0a47a025d50536a9da56cc81880ea9f85f`.
- Observations originales : `ca81832c8bb56aa6c9247c0f5ec472e7a49705a70d91cd27ba556cdafe0cdb7f`.
- Revue des frontières R9 : `689c9547c6583bb3c9b1c39fcb43d8602737ea3f56b86a72fbcbb6de2c5c0d00`.

Les 4 échecs du témoin public historique (4 417 contrôles) ne sont pas
convertis en PASS. Ils correspondent à la même assertion de
`compare_track`, ligne 67 (`CHECK(at == 420 * multiplier)`).

| Ligne d'appel | Attendu | Observé |
| --- | --- | --- |
| 185, construction | 420 | 420 |
| 195, retrait du silence ajouté | 420 | 420 |
| 202, réinsertion | 420 | 220 |
| 206, après opérations invalides | 420 | 220 |
| 213, changement d'échelle | 840 | 440 |
| 232, réouverture MOV | 840 | 440 |

La réinsertion restitue les correspondances temporelles et conserve
des frontières d'édition supplémentaires. Les quatre assertions
supposent une fusion des segments contigus. Le comportement de QuickTime
Apple à cet égard n'est pas établi ; les observations du moteur D4rling
et du modèle indépendant ne remplacent pas cet oracle. Aucune assertion
historique modifiée. Les 288 000 octets PCM comparés ne prouvent pas
une compatibilité générale des formats ni une écoute humaine.

**Verdict :** QT_UP14_LOCAL_EVIDENCE_READY_REVIEW, intégration bloquée
par la revue indépendante et la convergence avec le nouvel amont ;
réserve de compatibilité Apple maintenue. R9 n'a ni reconstruit le
framework Darwin ni relancé l'invité. Ne pas rejouer les campagnes
natives déjà qualifiées sans changement pertinent.

## Prochaine action

Reprendre de manière ciblée les changements amont #2687 et #2732,
puis ceux intervenus depuis dans les fichiers QuickTime concernés.
Comparer les blobs exacts avec master D4rling, conserver les
implémentations et tests spécifiques (dont qt_mov_pcm), préparer
un candidat privé avec résolution explicite des recouvrements. Les
fichiers FileManager.cpp et MacMemory.cpp nécessitent une attention
particulière aux contrats D4rling existants. Ne pas porter de manière
aveugle le CMake ou les en-têtes.

Pour QT-UP14, conserver en privé le delta terminal R8 et la campagne R9
avec ses manifestes, commandes, sources et fixtures ; vérifier la
reprise dans un espace neuf sans dépendre d'un ancien stage temporaire
(AGT-015). **REPRISE depuis Git seul : BLOCKED**, candidat source complet
et recettes exactes non publiés. Aucun chemin privé, binaire, SDK ou
journal brut publié. La source complète du candidat n'est pas accessible
à la session GitHub ; le delta n'est donc pas archivé dans le dépôt par ce
checkpoint.

Avant intégration : qualification ciblée du port sur une installation
privée cohérente, revue indépendante du diff, régressions des API et
tests D4rling concernés ; ne publier que les corrections qualifiées.
QT-UP14 reste distinct des fonctionnalités amont déjà fusionnées.
Toute nouvelle PR amont requiert une décision séparée. Aucun résultat
SoundHack supplémentaire n'est affirmé ici ; le checkpoint SH55/SH56
existant est préservé.
