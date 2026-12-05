# Arena de Défis Algorithmiques

Salut ! Ceci est notre projet de programmation en C.
C'est un petit jeu dans le terminal où les étudiants peuvent résoudre des problèmes interactifs et comparer leurs solutions.

## Comment lancer le programme

Il faut d'abord compiler avec gcc :

```
gcc -Wall -Wextra arena.c -o arena
```

Ensuite on lance :

```
./arena
```

Si les accents ou les couleurs ne marchent pas bien, il y a des options :
- `--sans-couleur` pour enlever les couleurs
- `--sans-animation` pour enlever les animations

## Les 4 défis

1. **Le Compte est Bon** (40 points max) : on a 6 nombres et une cible. Il faut trouver la cible avec des opérations (`+`, `-`, `*`, `/`). On peut taper `annuler` si on s'est trompé.
2. **Mastermind** (30 points max) : on doit deviner un code secret de 4 chiffres (de 1 à 6) en 10 essais. Un rond vert veut dire "bien placé" et un rond jaune veut dire "mal placé".
3. **Course de Robots** (50 points max) : on écrit des mouvements (`N`, `S`, `E`, `O`) pour amener le robot de `S` jusqu'à `E` sans toucher les murs. On a 3 tentatives.
4. **Tri Ultime** (20 points max) : on doit trier 8 nombres avec 10 échanges au maximum. Le programme compte les comparaisons et les échanges.

Plus on fait peu d'essais ou de coups, plus on gagne de points.
Si on veut arrêter un défi, on tape `abandon`.

## Le menu

- `1` à `4` : lancer un défi (on voit si c'est *Non tenté*, *Échec* ou *Résolu*)
- `R` : voir les règles
- `C` : voir le classement
- `H` : voir l'historique de ce qu'on a fait
- `Q` : quitter

## Sauvegarde et classement

Au début on tape son nom. Si on a déjà joué, le programme retrouve notre profil.
Les données sont enregistrées dans deux fichiers texte :
- `utilisateurs.txt` : les profils des joueurs
- `scores.txt` : les meilleurs scores

Le classement est fait avec la somme des meilleurs scores de chaque défi, donc rejouer le même défi ne fait pas tricher.
Il faut laisser ces fichiers à côté du programme sinon on perd les scores.

## Ce que nous avons utilisé du cours

- **Pointeurs** partout, avec `*`, `&` et `->`
- **Pointeurs de pointeurs** (`**`) quand une fonction doit changer le début d'une liste
- **malloc / free** pour la grille, le tableau, les listes...
- **Liste chaînée** : pour les essais du Mastermind, les scores et les joueurs
- **Pile** : pour les étapes du calcul et l'historique
- **File** : pour les mouvements du robot