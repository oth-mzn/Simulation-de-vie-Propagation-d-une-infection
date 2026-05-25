# Simulation Humains / Zombies

## Présentation du projet

Ce projet est une simulation graphique réalisée en langage C avec la bibliothèque SDL2.

Le programme met en scène une population d'humains dans un environnement contenant des ressources, un virus et des zombies. Les humains doivent survivre en se nourrissant, en se reproduisant et en évitant l'infection. Les zombies cherchent les humains pour les contaminer. Un virus peut également apparaître après un certain temps et transformer directement les humains touchés en zombies.

Le projet contient aussi :
- un menu principal ;
- un menu de paramètres ;
- trois niveaux de difficulté ;
- une cinématique d’introduction ;
- une simulation en temps réel ;
- un panneau de statistiques ;
- un graphique d’évolution des populations ;
- des musiques et effets sonores.

---

## Objectif de la simulation

L’objectif est d’observer l’évolution d’un écosystème simplifié composé de :

- humains ;
- zombies ;
- ressources ;
- virus.

La simulation permet de voir si les humains arrivent à survivre, à se reproduire et à maintenir leur population face aux zombies, au manque de ressources, à la vieillesse et au virus.

---

## Technologies utilisées

Le projet utilise :

- le langage C ;
- SDL2 pour l’affichage graphique ;
- SDL_ttf pour l’affichage du texte ;
- SDL_image pour charger les images ;
- SDL_mixer pour gérer les musiques et les sons.

---

## Installation des bibliothèques

Sur Ubuntu, installer les dépendances avec :

```bash
sudo apt update
sudo apt install gcc libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev libsdl2-mixer-dev
```

---

## Compilation

Depuis le dossier contenant le fichier `main.c`, compiler avec :

```bash
gcc main.c -o mon_prog $(sdl2-config --cflags --libs) -lSDL2_image -lSDL2_ttf -lSDL2_mixer
```

## Lancement

Après compilation, lancer le programme avec :

```bash
./mon_prog
```

---

## Fichiers nécessaires

Le programme utilise plusieurs ressources externes. Elles doivent être placées dans les bons dossiers.

### Images

```text
image/image_menu_principale.png
image/background.png
image/fond.png
```

### Images de la cinématique

```text
intro_debut/image_1.png
intro_debut/image_2.png
intro_debut/image_3.png
intro_debut/image_4.png
intro_debut/image_5.png
intro_debut/image_6.png
intro_debut/image_7.png
intro_debut/image_8.png
intro_debut/image_9.png
```

### Sons et musiques

```text
SOUND/01 - Damned.mp3
SOUND/news.mp3
SOUND/button_sound.mp3
```

### Police d’écriture

Le programme charge actuellement la police avec un chemin absolu :

```c
steve/Steven.ttf
```

## Structure générale du programme

Le programme est divisé en plusieurs grandes parties :

1. les constantes ;
2. les structures ;
3. les fonctions principales ;
4. l’initialisation de SDL ;
5. le menu principal ;
6. le menu des paramètres ;
7. la cinématique ;
8. la simulation ;
9. l’affichage graphique ;
10. la gestion des événements.

---

## Constantes principales

Les constantes définissent les limites principales de la simulation :

```c
#define LARGEUR 900
#define HAUTEUR 720
#define MAX_RESSOURCE 300
#define MAX_HISTORIQUE 355
#define MAX_HUMAIN 200
#define MAX_ZOMBIE 300
#define NB_IMAGES_INTRO 9
```

Elles permettent de fixer :
- la taille de la zone de simulation ;
- le nombre maximum d’humains ;
- le nombre maximum de zombies ;
- le nombre maximum de ressources ;
- le nombre d’images utilisées dans l’introduction ;
- la taille maximale de l’historique du graphique.

---

## Structures principales

### Structure `Herbe`

```c
typedef struct {
    int x;
    int y;
    int active;
} Herbe;
```

Elle représente une ressource présente sur la carte.

- `x` et `y` indiquent sa position.
- `active` vaut `1` si la ressource est disponible.
- `active` vaut `0` si la ressource a été consommée.

---

### Structure `VIRUS`

```c
typedef struct {
    int x;
    int y;
    int dx;
    int dy;
    int active;
    int nb_toucher;
} VIRUS;
```

Elle représente le virus mobile.

- `x` et `y` indiquent sa position.
- `dx` et `dy` indiquent sa direction.
- `active` indique si le virus est présent dans la simulation.
- `nb_toucher` compte le nombre d’humains infectés par le virus.

---

### Structure `Individu`

```c
typedef struct {
    int x;
    int y;
    int dx;
    int dy;
    int pv;
    int age;
    int vitesse;
    int robustesse;
    int taille;
    int pv_max;
    int delai_reproduction;
    int vivant;
} Individu;
```

Elle représente un humain.

Chaque humain possède :
- une position ;
- une direction ;
- des points de vie ;
- un âge ;
- une vitesse ;
- une robustesse ;
- une taille ;
- un délai de reproduction ;
- un état vivant ou mort.

---

### Structure `Zombie`

```c
typedef struct {
    int x;
    int y;
    int dx;
    int dy;
    int pv;
    int pv_max;
    int age;
    int vitesse;
    int robustesse;
    int delai_reproduction;
    int vivant;
    int immortel;
} Zombie;
```

Elle représente un zombie.

Le zombie possède :
- une position ;
- une direction ;
- une vitesse ;
- une robustesse ;
- un état vivant ou mort ;
- une capacité à contaminer les humains.

---

## Fonctions principales

### Fonction `transformer_en_zombi`

```c
void transformer_en_zombi(Individu humain[], Zombie zombi[], int i)
```

Cette fonction transforme un humain en zombie.

Elle :
1. récupère la position de l’humain ;
2. désactive l’humain ;
3. cherche une place libre dans le tableau des zombies ;
4. crée un zombie à la même position ;
5. attribue au zombie des statistiques selon le niveau de difficulté.

Cette fonction est appelée lorsqu’un humain touche le virus ou lorsqu’il perd un combat contre un zombie.

---

### Fonction `reset_simulation`

```c
void reset_simulation(Individu humain[], Zombie zombi[], Herbe ressource[], VIRUS *virus, int *annee, int *virus_deja_apparut, Uint32 *dernier_temps_virus)
```

Cette fonction remet toute la simulation à zéro.

Elle permet de :
- supprimer les anciens humains ;
- supprimer les anciens zombies ;
- recréer les humains de départ ;
- recréer les ressources ;
- désactiver le virus ;
- réinitialiser l’année ;
- réinitialiser les timers.

Elle est utilisée au lancement d’une nouvelle partie ou lors du retour au menu.

---

### Fonction `dessiner_courbe`

```c
void dessiner_courbe(SDL_Renderer *ren, int historique[], int nb_points, int max_valeur, int r, int g, int b)
```

Cette fonction dessine une courbe dans le panneau de droite.

Elle sert à afficher l’évolution :
- du nombre d’humains ;
- du nombre de zombies.

Le graphique est mis à jour pendant la simulation.

---

## Les différents écrans

Le programme utilise une variable `ecran` pour savoir quelle partie afficher.

```c
int ecran = 0;
```

Les valeurs utilisées sont :

```text
0 : menu principal
1 : cinématique
2 : menu paramètres
3 : simulation
```

---

## Menu principal

Le menu principal contient trois choix :

```text
LANCER
PARAMETRE
QUITTER
```

- `LANCER` démarre la simulation.
- `PARAMETRE` ouvre le menu de difficulté.
- `QUITTER` ferme le programme.

Le menu contient aussi :
- une image de fond ;
- une musique ;
- un effet sonore au clic ;
- un effet visuel de type glitch ;
- un effet de survol lorsque la souris passe sur un bouton.

---

## Menu paramètres

Le menu paramètres permet de choisir la difficulté :

```text
FACILE
NORMAL
DIFFICILE
```

Chaque niveau modifie les conditions de départ.

### Niveau facile

- Ressources abondantes.
- Plus d’humains au départ.
- Virus plus lent à apparaître.
- Zombies moins dangereux.
- Survie plus simple.

### Niveau normal

- Ressources équilibrées.
- Nombre d’humains standard.
- Virus avec délai moyen.
- Difficulté réaliste.

### Niveau difficile

- Ressources rares.
- Moins d’humains au départ.
- Virus plus rapide.
- Zombies plus agressifs.
- Survie plus difficile.

---

## Cinématique d’introduction

Avant la simulation, une cinématique est affichée avec plusieurs images :

```text
intro_debut/image_1.png
intro_debut/image_2.png
intro_debut/image_3.png
intro_debut/image_4.png
intro_debut/image_5.png
intro_debut/image_6.png
intro_debut/image_7.png
intro_debut/image_8.png
intro_debut/image_9.png
```

Chaque image reste affichée quelques secondes.

La touche `ENTREE` permet de passer directement à la simulation.

---

## Fonctionnement de la simulation

Pendant la simulation, plusieurs éléments évoluent en même temps.

---

### Humains

Les humains peuvent :
- se déplacer aléatoirement ;
- chercher de la nourriture lorsqu’ils ont faim ;
- manger des ressources ;
- vieillir ;
- mourir de vieillesse ;
- perdre des points de vie avec le temps ;
- se reproduire lorsqu’ils sont adultes ;
- combattre les zombies ;
- être transformés en zombies.

Un humain meurt lorsqu’il devient trop vieux ou lorsqu’il est transformé en zombie.

---

### Ressources

Les ressources :
- apparaissent sur la carte ;
- peuvent être consommées par les humains ;
- réapparaissent régulièrement selon le niveau de difficulté.

Elles servent à faire remonter les points de vie des humains.

---

### Zombies

Les zombies :
- cherchent les humains les plus proches ;
- se déplacent vers eux ;
- peuvent les contaminer ;
- peuvent mourir si l’humain gagne le combat ;
- s’affaiblissent après certaines contaminations.

---

### Virus

Le virus :
- apparaît après un certain délai ;
- se déplace dans la zone de simulation ;
- transforme les humains touchés en zombies ;
- disparaît après avoir touché un certain nombre d’humains.

---

## Interface de simulation

La fenêtre est divisée en deux parties.

### Partie gauche

Elle contient la simulation visuelle :
- humains ;
- zombies ;
- ressources ;
- virus.

### Partie droite

Elle contient :
- l’année actuelle ;
- la vitesse de simulation ;
- le nombre d’humains ;
- le nombre de ressources ;
- le nombre de zombies ;
- le graphique d’évolution des populations ;
- la liste des commandes.

---

## Commandes

| Touche | Action |
|---|---|
| `ESPACE` | Mettre la simulation en pause ou la reprendre |
| `HAUT` | Accélérer la simulation |
| `BAS` | Ralentir la simulation |
| `F` | Avancer image par image |
| `ENTREE` | Passer la cinématique |
| `ECHAP` | Demander à quitter la simulation ou revenir au menu |
| `Q` | Confirmer le retour au menu après avoir appuyé sur `ECHAP` |

---

## Affichage des informations

Lorsque la souris passe au-dessus d’un humain, une petite fenêtre affiche :

- ses points de vie ;
- son âge ;
- sa vitesse ;
- sa robustesse ;
- son état.

Lorsque la souris passe au-dessus d’un zombie, une fenêtre similaire affiche :

- ses points de vie ;
- son âge ;
- sa vitesse ;
- sa robustesse ;
- son état infecté.

---

## Logique de difficulté

Le niveau choisi influence plusieurs paramètres :

- nombre d’humains au départ ;
- nombre de ressources au départ ;
- délai d’apparition du virus ;
- vitesse de réapparition des ressources ;
- vitesse des zombies ;
- robustesse des zombies ;
- chances de survie des humains.

Cela permet d’obtenir des simulations différentes selon le niveau choisi.

---

## Points importants du code

Le projet montre plusieurs notions importantes du langage C et de SDL :

- utilisation de structures ;
- utilisation de tableaux de structures ;
- gestion d’une boucle principale ;
- gestion des événements clavier et souris ;
- affichage de formes avec SDL ;
- affichage de texte avec SDL_ttf ;
- chargement d’images avec SDL_image ;
- gestion de musique avec SDL_mixer ;
- utilisation de timers avec `SDL_GetTicks()` ;
- simulation d’un comportement autonome ;
- gestion de collisions simples ;
- évolution d’une population dans le temps.

---

## Conclusion

Ce projet est une simulation complète en C avec SDL2. Il combine de l’affichage graphique, de la gestion d’événements, des collisions, des timers, des statistiques et une logique de population.

Il permet d’observer l’évolution d’un groupe d’humains confronté à un virus, des zombies, au manque de ressources et au vieillissement.
