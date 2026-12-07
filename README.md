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

## Le menu

- `1` à `4` : lancer un défi (on voit si c'est *Non tenté*, *Échec* ou *Résolu*)
- `R` : voir les règles
- `C` : voir le classement
- `H` : voir l'historique de ce qu'on a fait
- `Q` : quitter
Dans un défi, on peut taper `abandon` pour s'arrêter.

## Les 4 défis et comment ils sont programmés
 
### Défi 1 : Le Compte est Bon (40 points max)
On a 6 nombres et une cible (3 tirages possibles, par exemple `[2, 3, 5, 7, 10, 25]` et la cible 133).
Le joueur tape une opération comme `25 * 5`.
- Les nombres disponibles sont dans une **liste chaînée** ; les étapes validées sont dans une **pile**.
- `calculer` vérifie l'opération (opérateur connu, soustraction positive, division exacte).
- On retire les deux nombres utilisés de la liste, on ajoute le résultat, et on empile l'étape.
- `annuler` dépile la dernière étape, retire son résultat et remet les deux nombres.
- Points : 25 + bonus (15 − 3 par étape en plus de la première).
 
### Défi 2 : Mastermind Algorithmique (30 points max)
Il faut deviner un code secret de 4 chiffres (de 1 à 6) en 10 essais.
- Le code secret est un tableau alloué avec `malloc`.
- Chaque essai est ajouté à une **liste chaînée** (numéro, proposition, bien placés, mal placés).
- `evaluer_proposition` compte d'abord les chiffres bien placés, puis les mal placés avec deux tableaux de comptage (le minimum de chaque chiffre), pour ne pas compter deux fois le même chiffre.
- Affichage : ● vert = bien placé, ○ jaune = mal placé, · gris = rien.
- Les couleurs des chiffres servent seulement à les reconnaître (1 rouge, 2 orange, 3 jaune, 4 vert, 5 cyan, 6 magenta).
- Points : 30 − 2 par essai en plus du premier (10 au minimum).
 
### Défi 3 : Course de Robots (50 points max)
Il faut guider le robot de `S` à `E` avec `N`, `S`, `E`, `O`, sans toucher un mur (`██`).
- La grille est un `char **` alloué dynamiquement.
- Les mouvements tapés sont mis dans une **file FIFO**, puis exécutés un par un dans l'ordre.
- `deplacer_robot` renvoie 0 (déplacement fait), 1 (sortie de la grille) ou 2 (mur).
- Le parcours est marqué par `•` et le robot avance case par case à l'écran. 3 tentatives.
- Exemple gagnant : `SSSSSSEEEEEE`.
- Points : 50 − 2 par coup au-delà du chemin le plus court − 5 par tentative en plus (10 au minimum).
 
### Défi 4 : Tri Ultime (20 points max)
Il faut trier 8 nombres par ordre croissant avec 10 échanges au maximum.
- Le tableau est alloué avec `malloc` et rempli au hasard.
- `echanger(int *a, int *b)` est le `swap` du cours ; `comparer` augmente un compteur par pointeur.
- Le programme compte précisément les comparaisons et les échanges, et affiche le tableau en barres colorées.
- Points : 10 + bonus selon les échanges (jusqu'à 5) et les comparaisons (jusqu'à 5).
 
## Pourquoi ces structures de données ?
 
| Besoin                                         | Structure               | Pourquoi                                                                 |
|------------------------------------------------|-------------------------|--------------------------------------------------------------------------|
| Historique des actions                         | **Pile** (LIFO)         | On veut voir la dernière action en premier ; ajouter en tête est rapide. |
| Étapes du Compte est Bon                       | **Pile** (LIFO)         | `annuler` retire naturellement la dernière étape.                        |
| Mouvements du robot                            | **File** (FIFO)         | Ils doivent s'exécuter dans l'ordre où ils ont été tapés.                |
| Nombres, essais, scores, profils               | **Liste chaînée**       | La taille change tout le temps ; on insère sans décaler ni recopier.     |
| Classement des joueurs                         | **Liste chaînée triée** | La liste est le classement : le rang est la position dans la liste.      |
| Tableau du tri, code secret                    | **Tableau dynamique**   | Taille connue, accès direct par indice, échange par pointeurs.           |
| Grille du robot                                | **`char **`**           | Tableau à 2 dimensions dont la taille est choisie à l'exécution.         |
 
**Pourquoi les pointeurs de pointeurs (`**`) ?** Quand on insère au début d'une liste ou qu'on la vide, le pointeur de tête change. Avec `NoeudScore **tete`, la fonction modifie le vrai pointeur et pas une copie. Toutes les fonctions `liberer_xxx(&tete)` remettent le pointeur à `NULL` après `free`, ce qui évite les doubles libérations.
 
Nous n'avons pas utilisé `realloc` : les listes chaînées grandissent d'un maillon à la fois, donc ce n'était pas nécessaire.
 
## Les fonctions principales
 
| Groupe                 | Fonctions                                                                                 | Rôle |
|------------------------|-------------------------------------------------------------------------------------------|------|
| Utilitaires            | `reserver`, `copier_chaine`, `nouveau_tampon`, `lire_ligne`, `pause_entree`               | `malloc` sécurisé, copies de texte, saisie propre |
| Interface              | `afficher_ligne`, `afficher_texte`, `afficher_titre`, `afficher_menu`                     | cadres `+===+`, titres, menu |
| Effets visuels         | `imprimer_glitch`, `afficher_banniere`, `animer_victoire`, `animer_echec`, `animer_cible` | couleurs et animations |
| Historique (pile)      | `empiler_action`, `afficher_historique`, `liberer_historique`                             | actions récentes en premier |
| Scores (liste triée)   | `inserer_score`, `charger_scores`, `sauvegarder_scores`, `liberer_scores`                 | fichier `scores.txt` |
| Profils (liste triée)  | `connecter_utilisateur`, `mettre_a_jour_utilisateur`, `inserer_utilisateur_trie`, `detacher_utilisateur`, `charger_utilisateurs`, `sauvegarder_utilisateurs` | fichier `utilisateurs.txt`, classement |
| Défi 1                 | `ajouter_nombre_fin`, `retirer_nombre`, `empiler_etape`, `depiler_etape`, `calculer`      | liste + pile |
| Défi 2                 | `ajouter_essai`, `evaluer_proposition`, `proposition_valide`, `afficher_essais`           | liste + comptage |
| Défi 3                 | `creer_grille`, `enfiler_mouvement`, `defiler_mouvement`, `deplacer_robot`, `executer_mouvements` | grille + file |
| Défi 4                 | `echanger`, `comparer`, `est_trie`, `afficher_tableau`                                    | tableau + pointeurs |
| Fin de défi            | `terminer_defi`                                                                           | statut, points, animation, historique, profil |
 
## Sauvegarde, profils et classement
 
- Au début, on tape son nom (16 caractères maximum, sans `;`). Le profil est retrouvé s'il existe, sinon il est créé.
- `utilisateurs.txt` : profils (nombre de parties, statut et meilleur score de chaque défi).
- `scores.txt` : meilleurs scores individuels.
- Le classement général trie les joueurs par **somme de leurs meilleurs scores par défi** : rejouer un défi ne fait pas gonfler le total. Un message indique un nouveau record personnel et le rang du joueur.
- Ces deux fichiers doivent rester à côté du programme (ils sont créés automatiquement).