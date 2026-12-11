# Gestion automatisée d'une citerne


Automatisme de vidange d'une citerne piloté par un ESP32-S3 : trois détecteurs de niveau, deux pompes, une alarme et un afficheur LCD.
Projet de TP du **BTS CIEL option ER** (cybersécurité, informatique et réseaux, électronique).

> **Partie 1 : simulation.** Ce dépôt contient l'automatisme testé dans le simulateur Mokxi. La **partie 2** ajoutera une page Web de supervision hébergée par l'ESP32 (voir [Suite du projet](#suite-du-projet)).

**▶ [Ouvrir la simulation Mokxi](https://app.mokxi.com/p/DhcmLSLTggX9p4Dd)**

![Câblage dans Mokxi](captures/montage_mokxi.png)

## Sommaire

- [Présentation](#présentation)
- [Fonctionnement](#fonctionnement)
- [Matériel](#matériel)
- [Brochage](#brochage)
- [Démarrage rapide](#démarrage-rapide)
- [Modélisation SysML](#modélisation-sysml)
- [Structure du dépôt](#structure-du-dépôt)
- [Essais](#essais)
- [Limites connues](#limites-connues)
- [Suite du projet](#suite-du-projet)
- [Auteur et remerciements](#auteur-et-remerciements)

## Présentation

Une citerne se remplit par un système extérieur (hors étude). Trois détecteurs de niveau N1, N2 et N3 indiquent la hauteur de l'eau. L'ESP32 :

- met en marche une ou deux pompes de vidange selon le niveau ;
- déclenche une alarme (voyant rouge et sirène) au niveau critique ;
- passe dans un **état sûr** (pompes arrêtées) si les détecteurs donnent une combinaison impossible ;
- affiche le niveau et l'état des pompes sur un écran LCD.

![Schéma de fonctionnement](docs/schema_fonctionnement.png)

<details>
<summary>Chaîne d'information et chaîne d'énergie</summary>

![Chaîne d'information et chaîne d'énergie](docs/chaine_information.png)

</details>

## Fonctionnement

| N1 | N2 | N3 | Niveau | Pompe P1 | Pompe P2 | Voyant | Sirène |
|---|---|---|---|---|---|---|---|
| 0 | 0 | 0 | Niveau 0 | OFF | OFF | OFF | OFF |
| 1 | 0 | 0 | Niveau 1 | ON | OFF | OFF | OFF |
| 1 | 1 | 0 | Niveau 2 | ON | ON | OFF | OFF |
| 1 | 1 | 1 | Critique | ON | ON | ON (fixe) | ON |
| autre (ex. 0 1 0) | | | Erreur capteur | OFF | OFF | clignote 2 Hz | OFF |

- Un détecteur vaut 1 quand son seuil est atteint : contact fermé vers GND, l'entrée lue est LOW (`INPUT_PULLUP`).
- **Erreur verrouillée :** une combinaison incohérente arrête les pompes. L'erreur reste active même si les capteurs redeviennent cohérents. Il faut appuyer sur le bouton **RESET** pour relancer le système. Si les capteurs sont toujours incohérents, l'erreur revient aussitôt.
- **Sirène :** un buzzer actif 5 V sonne en continu au niveau critique. Il est commandé par un transistor, car une GPIO de l'ESP32 (3,3 V) ne peut pas l'alimenter directement.
- **LCD :** la ligne 1 affiche le niveau ou l'alerte, la ligne 2 l'état des pompes.

## Matériel

| Repère | Composant | Rôle |
|---|---|---|
| — | ESP32-S3-DevKitC-1 | traitement |
| N1, N2, N3 | 3 flotteurs à contact (TOR) | détection des seuils de niveau |
| RESET | bouton-poussoir | acquittement du défaut capteur |
| K1, K2 | module 2 relais 5 V (réglé « trigger high ») | commande des pompes |
| P1, P2 | 2 mini pompes 5 V | vidange de la citerne |
| LCD | LCD 1602 I²C, adresse 0x27 | affichage local |
| — | convertisseur de niveaux BSS138 (3,3 V ↔ 5 V) | bus I²C entre l'ESP32 et le LCD |
| V1 | LED rouge + 220 Ω | voyant d'alarme |
| — | LED jaune et LED verte + 220 Ω | témoins des pompes P1 et P2 |
| BZ | buzzer actif 5 V | sirène |
| Q1, R1, R2 | transistor NPN 2N2222, 1 kΩ (base), 10 kΩ (base-GND) | commande du buzzer |
| — | alimentation de breadboard MB102 (5 V) | relais, pompes, LCD |

## Brochage

| Signal | GPIO ESP32 | Branchement |
|---|---|---|
| N1 | 4 | flotteur N1 → GND |
| N2 | 5 | flotteur N2 → GND |
| N3 | 6 | flotteur N3 → GND |
| RESET | 7 | bouton → GND |
| SDA | 8 | LV1 → HV1 → SDA du LCD |
| SCL | 9 | LV2 → HV2 → SCL du LCD |
| P1 | 1 | IN1 du module relais + LED jaune (220 Ω) |
| P2 | 2 | IN2 du module relais + LED verte (220 Ω) |
| V1 | 42 | LED rouge (220 Ω) |
| Sirène | 41 | 1 kΩ → base de Q1 ; 10 kΩ base → GND ; émetteur → GND ; collecteur → buzzer (−) ; buzzer (+) → +5 V |

Côté puissance, COM1 et COM2 vont au +5 V, NO1 et NO2 au V+ des pompes, et le V− des pompes à GND. Les masses sont communes. Le 5 V du MB102 n'est jamais relié à la broche 5V de l'ESP32.

## Démarrage rapide

1. Ouvrir le lien Mokxi ci-dessus, ou créer un projet ESP32-S3 et coller `citerne/citerne.ino` dans `sketch.ino`.
2. Vérifier deux réglages :
   - **MB102** : case `usb` cochée ;
   - **module relais** : `trigger` réglé sur `high`.
3. Cliquer sur **Run**, puis cliquer sur la MB102 pour l'allumer (sa LED verte s'allume).
4. Déplacer les curseurs des flotteurs et observer le LCD, les LED, les pompes et le buzzer (activer le son de Mokxi).

Sur une carte réelle, installer la bibliothèque `LiquidCrystal_I2C` (gestionnaire de bibliothèques de l'IDE Arduino), choisir la carte **ESP32S3 Dev Module**, puis téléverser `citerne/citerne.ino`.

## Modélisation SysML

| Diagramme | Ce qu'il montre |
|---|---|
| [Cas d'utilisation (uc)](docs/sysml/1_cas_utilisation.png) | qui utilise le système et pour quoi faire |
| [Exigences (req)](docs/sysml/2_exigences.png) | ce que le système doit respecter |
| [Définition de blocs (bdd)](docs/sysml/3_definition_blocs.png) | de quoi le système est composé |
| [Blocs internes (ibd)](docs/sysml/4_blocs_internes.png) | comment les blocs échangent information et énergie |
| [États (stm)](docs/sysml/5_etats.png) | les états du système et les transitions entre eux |
| [Séquence (sd)](docs/sysml/6_sequence.png) | l'ordre des messages quand la citerne atteint le niveau critique |

## Structure du dépôt

```
gestion-citerne/
├── citerne/
│   └── citerne.ino               programme ESP32 commenté
├── docs/
│   ├── schema_fonctionnement.png schéma de fonctionnement
│   ├── chaine_information.png    chaîne d'information et chaîne d'énergie
│   └── sysml/                    6 diagrammes SysML (uc, req, bdd, ibd, stm, sd)
├── captures/
│   └── montage_mokxi.png         câblage dans la simulation Mokxi
└── README.md
```

## Essais

| Essai | N1 N2 N3 | Résultat attendu | Résultat observé |
|---|---|---|---|
| Niveau 0 | 0 0 0 | P1 OFF, P2 OFF, voyant OFF, sirène OFF | conforme : LCD « CITERNE:NIVEAU 0 / P1:OFF P2:OFF » |
| Niveau 1 | 1 0 0 | P1 ON, P2 OFF, voyant vert ON, sirène OFF | conforme : LCD « CITERNE:NIVEAU 1 / P1:ON P2:OFF » |
| Niveau 2 | 1 1 0 | P1 ON, P2 ON,  voyant vert, jaune ON, sirène OFF | conforme : LCD « CITERNE:NIVEAU 2 / P1:ON P2:ON » |
| Niveau critique | 1 1 1 | P1 ON, P2 ON, voyant vert, jaune, rouge ON, sirène ON | conforme : LCD « ALERTE CRTIQUE ! / P1:ON P2:ON » |
| Retour 3 → 2 | 1 1 0 |  P1 ON, P2 ON, voyant vert, jaune ON, sirène OFF, deux pompes ON | conforme : LCD « CITERNE:NIVEAU 2 / P1:ON P2:ON » |
| Retour au niveau 1 | 1 0 0 | P1 ON, P2 OFF | conforme : LCD « CITERNE:NIVEAU 1 / P1:ON P2:OFF  |
| Retour au niveau 0 | 0 0 0 | toutes les sorties OFF | conforme : LCD « CITERNE:NIVEAU 0 / P1:OFF P2:OFF  |
| État incohérent | 0 1 0 | anomalie détectée, état sûr appliqué | conforme : LCD « ERREUR NIVEAU / POMPES ARRETÉES » |
| État incohérent | 0 0 1 | anomalie détectée, état sûr appliqué | conforme : LCD « ERREUR NIVEAU / POMPES ARRETÉES » |
| État incohérent | 0 1 1 | anomalie détectée, état sûr appliqué | conforme : LCD « ERREUR NIVEAU / POMPES ARRETÉES » |
| État incohérent | 1 0 1 | anomalie détectée, état sûr appliqué | conforme : LCD « ERREUR NIVEAU / POMPES ARRETÉES » |
| Retourne erreur | 0 0 0 | RESET MANUELLE | conforme : LCD « ERREUR NIVEAU / APPUYER RESET » |
| Retourne erreur | 1 0 0 | RESET MANUELLE | conforme : LCD « ERREUR NIVEAU / APPUYER RESET » |
| Retourne erreur | 1 1 0 | RESET MANUELLE | conforme : LCD « ERREUR NIVEAU / APPUYER RESET » |
| Retourne erreur | 1 1 1 | RESET MANUELLE | conforme : LCD « ERREUR NIVEAU / APPUYER RESET » |


## Limites connues

- **Relais :** un module relais 5 V « active low » à optocoupleurs, piloté en 3,3 V par l'ESP32, peut rester collé. En réel, il faut un module réglable en « high level trigger » ou compatible 3,3 V.
- **Buzzer :** un buzzer actif ne joue qu'une seule fréquence, donc la sirène est un son continu. Une vraie sirène à deux tons demanderait un buzzer passif ou un piezo.

## Suite du projet

| Partie | Contenu | État |
|---|---|---|
| 1. Simulation | automatisme, alarme, état sûr, LCD, essais sous Mokxi | réalisée |
| 2. Supervision Web | page Web consultative servie par l'ESP32 (route JSON `/api/status`, actualisation chaque seconde), développée dans une branche dédiée | à venir |
| 3. Matériel réel | montage et essais sur une vraie carte ESP32-S3 | à venir |

## Auteur et remerciements

**Enzo** : BTS CIEL option ER, 1re année, 2026-2027.

Ce projet a été réalisé avec l'aide de **Claude**, l'assistant IA d'[Anthropic](https://www.anthropic.com). Claude a contribué à la conception du câblage, à l'écriture et à la relecture du programme, aux schémas, aux diagrammes SysML et à cette documentation. Les choix techniques, les tests en simulation et la validation restent ceux de l'auteur. Les commits concernés portent la mention `Co-Authored-By: Claude`.
