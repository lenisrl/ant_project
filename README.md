# ant_project
Ethan Le Neindre & Léni Sorel

Vous pouvez, ici, installer la [dernière version](https://gitlab.ecole.ensicaen.fr/le-neindre/ant_project/-/releases) en fonction de votre OS (Linux, MacOS ou Windows) sous le nom dédié. C'est mis à jour en même temps que la branche master.


## Lancer la simulation

`make native` puis `./build/simulator` (depuis la racine du dépôt, pour trouver `assets/`)
ouvre l'interface graphique SFML 3. Sans SFML, `make linux` puis `./build/simulator-linux`
lance l'interface textuelle : un rapport par semaine simulée et une carte de 31×31 cases
autour du nid (`#` obstacle, `*` nourriture, `N` nid, `.` exploré, `Q` reine, `o` ouvrière,
`e` éclaireur, `s` soldat, `X` esclavagiste).

## Interface graphique

Le panneau de gauche affiche la date simulée, la population par type, le stock et la
nourriture rapportée, les cases explorées, les esclavagistes et le détail de la case
survolée. Sur la carte, chaque fourmi est entourée de la couleur de son rôle (orange pour
une ouvrière chargée) ; les zones inexplorées sont assombries. Le calque peut montrer les
phéromones actuelles ou le trafic cumulé, qui révèle les chemins les plus empruntés.
À la fin de la simulation, la fenêtre reste ouverte sur l'état final.

| Commande | Action |
|---|---|
| `Espace` | pause / reprise |
| `N` ou `→` | avancer d'une heure pendant la pause |
| `+` / `-` (ou `↑` / `↓`) | vitesse de 1 à 720 heures par image |
| `P` | calque : aucun, phéromones, trafic cumulé |
| `B` | brouillard sur les cases inexplorées |
| `C` | capture `capture_heure_<n>.png` |
| Molette / clic gauche glissé | zoom / déplacement |
| `Origine` (`Home`) | revenir à la vue entière |
| `Échap` | quitter |

## Courbes d'évolution

Chaque heure ajoute une ligne à `evolution.txt` (population par type, stock, nourriture
rapportée, larves, combats, cases explorées…). `gnuplot scripts/evolution.gp` produit
`evolution.png`.

## Paramètres

Les paramètres sont regroupés dans `src/config.hpp` (`SimulationConfig`) :
dimensions impaires, capacités, nourriture, obstacles, durée et phéromones.
`seed` facultative permet de reproduire une carte avec le même générateur aléatoire.

Par défaut : 211×201 cases, nid et reine au centre, 2 unités de nourriture au nid.
Les quotas sont arrondis à l'entier le plus proche : 12 723 cases d'obstacles et
8 stocks isolés de 10 unités. Les pourcentages 50/30/10/5/4/1 portent sur le nombre
de blocs d'obstacles de 1/2/3/4/5/6 cases, avec un arrondi contraint conservant le
quota total de cases. Deux blocs distincts ne se touchent pas par un côté.
Les deux gros stocks ont chacun 5 cases compactes contenant 20 000 unités par case ;
au moins une case du bloc est à 2 cases au plus d'une bordure. Le 4-voisinage
s'applique aussi à l'isolement de la nourriture et à l'expansion du nid.
Une configuration impossible à placer est rejetée, jamais remplacée par un terrain
avec des quotas incomplets.
