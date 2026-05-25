#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>


#define LARGEUR 900
#define HAUTEUR 720

#define MAX_RESSOURCE 300

#define MAX_HISTORIQUE 355 // Nombre maximum de points sauvegardes pour le graphique
#define MAX_HUMAIN 200
#define MAX_ZOMBIE 300

#define NB_IMAGES_INTRO 9

int pause = 0;      // pause = 1 : simulation arretee, pause = 0 : simulation en marche
int DELAI_MS = 30;
float vitesse_simulation = 1.0;
int confirmation_quitter = 0;
int niveau = 1; // 0 = facile, 1 = normal, 2 = difficile
int nb_ressources_depart = 180;
int nb_humains_depart = 70;

// ========================== STRUCTURES ==========================
typedef struct {
    int x;
    int y;
    int active; // active == 1 peut etre manger
} Herbe;

typedef struct {
    int x;
    int y;

    int dx;  // direction en x;
    int dy;
    int active;
    int nb_toucher;
} VIRUS;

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

// ========================== FONCTIONS ==========================

void transformer_en_zombi(Individu humain[], Zombie zombi[], int i) {

    int x = humain[i].x;            // enregistre les coordone de l'ancien humain
    int y = humain[i].y;

    humain[i].vivant = 0; // on enlève l'humain

    for (int k = 0; k < MAX_ZOMBIE; k++) {     //on parcourt la boucle
        if (zombi[k].vivant == 0) {    // si on a une place de libre
            zombi[k].x = x;
            zombi[k].y = y;           // on copie les coordonée
            zombi[k].vivant = 1;

            zombi[k].dx = rand()%3 - 1;
            zombi[k].dy = rand()%3 - 1;

            if(niveau == 0) {
                zombi[k].vitesse = 1;             //stats niveau facile
                zombi[k].robustesse = 3;
                zombi[k].immortel = 1;
            }
            if(niveau == 1) {
                zombi[k].vitesse = 2;             // stats niveau moyen
                zombi[k].robustesse = 4;
                zombi[k].immortel = 1;
            }
            if(niveau == 2) {
                zombi[k].vitesse = 3;             //stats pour niveau difficile
                zombi[k].robustesse = 4;
                zombi[k].immortel = 1;
            }

            break;   // on sort
        }
    }
}

void reset_simulation(Individu humain[], Zombie zombi[], Herbe ressource[], VIRUS *virus, int *annee, int *virus_deja_apparut, Uint32 *dernier_temps_virus)
{
    for (int i = 0; i < MAX_HUMAIN; i++) {
        humain[i].vivant = 0;                // on nettoie le tableau
    }

    for (int i = 0; i < nb_humains_depart; i++) {        // on remplie le tableau
        humain[i].x = rand() % 900;
        humain[i].y = rand() % 700;
        humain[i].dx = rand()%3 - 1;
        humain[i].dy = rand()%3 - 1;
        humain[i].vivant = 1;
        humain[i].age = 1;
        humain[i].delai_reproduction = 0;
        humain[i].taille = rand()%2;

        if (humain[i].taille == 0) {

            if (niveau == 0) {        // facile
                humain[i].pv_max = 15 + rand()%2;
                humain[i].vitesse = 5 + rand()%2;
                humain[i].robustesse = 2 + rand()%2;
            }
            else if (niveau == 1) {   // normal
                humain[i].pv_max = 10 +rand()%2 ;
                humain[i].vitesse = 4 +rand()%2 ;
                humain[i].robustesse = 1 +rand()%2 ;
            }
            else  if(niveau == 2 ){                    // difficile
                humain[i].pv_max = 6 +rand()%2 ;
                humain[i].vitesse = 3 +rand()%2 ;
                humain[i].robustesse = 1 +rand()%2 ;
            }

        } else {

            if (niveau == 0) {        // facile
                humain[i].pv_max = 20 +rand()%2 ;
                humain[i].vitesse = 4 +rand()%2 ;
                humain[i].robustesse = 3 +rand()%2 ;
            }
            else if (niveau == 1) {   // normal
                humain[i].pv_max = 15 +rand()%2 ;
                humain[i].vitesse = 3 +rand()%2 ;
                humain[i].robustesse = 2 +rand()%2 ;
            }
            else if (niveau == 2) {                    // difficile
                humain[i].pv_max = 10 +rand()%2 ;
                humain[i].vitesse = 2 +rand()%2 ;
                humain[i].robustesse =  1+rand()%2 ;
            }

        }

        humain[i].pv = humain[i].pv_max;              
    }
                                                // on fais pareils pour les zombies, ressources et virus;
    for (int i = 0; i < MAX_ZOMBIE; i++) {
        zombi[i].vivant = 0;
    }

    for (int i = 0; i < MAX_RESSOURCE; i++) {
        ressource[i].active = 0;
    }
    for (int i = 0; i < nb_ressources_depart; i++) {
        ressource[i].x = rand() % 900;
        ressource[i].y = rand() % 700;
        ressource[i].active = 1;
    }

    virus->x = rand() % 900;
    virus->y = rand() % 700;
    virus->dx = rand()%3 - 1;
    virus->dy = rand()%3 - 1;
    virus->active = 0;
    virus ->nb_toucher = 0;

    *virus_deja_apparut = 0;     // renitialiser le temps pour la simulation
    *dernier_temps_virus = SDL_GetTicks();  // repart le timer du virus
    *annee = 1;
}

//   dessiner a l'ecran            tab de pts a afficher                                    couleur rgb
void dessiner_courbe(SDL_Renderer *ren, int historique[], int nb_points, int max_valeur, int r, int g, int b) {

    if (nb_points < 2) {
        return;              // si on a moins de 2 points ---> pas possible de tracer de lignes.
    }

    SDL_SetRenderDrawColor(ren, r, g, b, 255);   // couleur

    for (int i = 0; i < nb_points - 1; i++) {       // on parcours le tableau pour relier le point i au point i+1.

        // Comme on a 355 points et 355 pixels,
        // on avance juste de 1 pixel à chaque point
        int x1 = 910 + i;
        int x2 = 910 + i + 1;
                                                                 // ca me permet de tracer un point par apport a la hauteur en fonction des nombre d'individus
        int y1 = 288 + 180 - (historique[i] * 180) / max_valeur;
        int y2 = 468 - (historique[i + 1] * 180) / max_valeur;

        SDL_RenderDrawLine(ren, x1, y1, x2, y2); // on trace la ligne entre les points de coordonne x1,y1 et le points x2,y2
        SDL_RenderDrawLine(ren, x1, y1 + 1, x2, y2 + 1);
        SDL_RenderDrawLine(ren, x1, y1 - 1, x2, y2 - 1);
        SDL_RenderDrawLine(ren, x1, y1 + 2, x2, y2 + 2);           // j'en met plusieur pour que le trait parait plus gros parraisse plus gros
        SDL_RenderDrawLine(ren, x1, y1 - 2, x2, y2 - 2);
    }
}

int main(void)
{
    srand(time(NULL));
    /* 1. Init */

    Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init: %s\n", TTF_GetError());
        return 1;
    }

    if (IMG_Init(IMG_INIT_PNG) == 0) {
        fprintf(stderr, "IMG_Init: %s\n", IMG_GetError());   // pour l'image
        return 1;
    }

    /* 2. Fenetre + renderer */

    SDL_Window *win = SDL_CreateWindow(
    "SIMULATION",
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    1280, 720,
    0
    );

    SDL_Renderer *ren = SDL_CreateRenderer(
    win, -1,
    SDL_RENDERER_ACCELERATED
    );

    SDL_Texture *fond_menu = IMG_LoadTexture(ren, "image/image_menu_principale.png");
    SDL_Texture *fond_ville = IMG_LoadTexture(ren, "image/background.png");
    SDL_Texture *fond_simulation = IMG_LoadTexture(ren, "image/fond.png");

    Mix_Music *musique_menu = Mix_LoadMUS("SOUND/01 - Damned.mp3");
    Mix_Music *musique_news = Mix_LoadMUS("SOUND/news.mp3");    // charger les musiques
    Mix_PlayMusic(musique_menu, -1);
    Mix_Chunk *son_clic = Mix_LoadWAV("SOUND/button_sound.mp3");

    if (musique_menu == NULL) {
        fprintf(stderr, "Erreur musique : %s\n", Mix_GetError());
    }

    if (fond_menu == NULL) {
        fprintf(stderr, "Erreur chargement image : %s\n", IMG_GetError());
        return 1;
    }
    // charger la video

    SDL_Texture *intro[NB_IMAGES_INTRO];
    char chemin_intro[100];

    for (int i = 0; i < NB_IMAGES_INTRO; i++) {

        sprintf(chemin_intro, "intro_debut/image_%d.png", i + 1);

        intro[i] = IMG_LoadTexture(ren, chemin_intro);

        if (intro[i] == NULL) {
            fprintf(stderr, "Erreur chargement %s : %s\n", chemin_intro, IMG_GetError());
            return 1;
        }

    }

    /* 3. Charger police (UNE SEULE FOIS) */
    TTF_Font *font_title = TTF_OpenFont("steve/Steven.ttf", 130);
    TTF_Font *font_menu = TTF_OpenFont("steve/Steven.ttf", 80);
    TTF_Font *font_panel = TTF_OpenFont("steve/Steven.ttf", 22);

    if (!font_title || !font_menu) {
        fprintf(stderr, "Erreur font: %s\n", TTF_GetError());
        return 1;
    }

    SDL_Color blanc = {255, 255, 255, 255};
    SDL_Color noir = {0, 0, 0, 255};

    int running = 1;
    int ecran = 0;    /* 0 = menu, 1 = simulation */
    SDL_Event event;

    //=====initalisation des ressources

    Herbe ressource[MAX_RESSOURCE];
    // on désactive toutes les ressources
    for(int i = 0 ; i < MAX_RESSOURCE ; i++){
        ressource[i].active = 0;
    }

    // on active seulement le nombre voulu au départ
    for(int i = 0 ; i < nb_ressources_depart ; i++){      //parcourt seulement les ressource qu'ona en fct du niveau
        ressource[i].x = rand() % 900;
        ressource[i].y = rand() % 700;
        ressource[i].active = 1;   // peut etre manger
    }

    VIRUS virus;
    virus.x = rand() %900;
    virus.y = rand() %700;

    virus.dx = rand()%3 -1;
    virus.dy = rand()%3 -1;

    virus.active = 0;  // pas de virus
    virus.nb_toucher = 0;

    Individu humain[MAX_HUMAIN];
    Zombie zombi[MAX_ZOMBIE];

    int historique_humain[MAX_HISTORIQUE];     // faire un tableau pour le graphique
    int historique_zombie[MAX_HISTORIQUE];

    int nb_points_historique = 0;  // sert à savoir combien de points sont deja enregistre dans le graphique.
    Uint32 dernier_graphique = 0;   // sert à ajouter un point seulement toutes les X secondes pour que ca se remplisse pas en 5 sec frame par frame

    for(int i = 0; i< MAX_HUMAIN; i++){
        humain[i].vivant = 0;   // crée une reserve de place a humain, a chaque naissance je pioche.toutes les place sont initialiser a 0.
    }

    for (int i = 0; i < MAX_ZOMBIE; i++) {
        zombi[i].vivant = 0;          //pareil toutes les place sont init a 0
    }

    for(int i = 0 ; i < nb_humains_depart; i++){

        humain[i].x = rand() %900;
        humain[i].y = rand() %700;
                                      // donne coordone et direction random
        humain[i].dx = rand()%3 -1;
        humain[i].dy = rand()%3 -1;

        humain[i].vivant = 1;
        humain[i].age = 1;
        humain[i].delai_reproduction = 0;

        humain[i].taille = rand()%2;

        if (humain[i].taille == 0) {

            if (niveau == 0) {        // facile
                humain[i].pv_max = 15 + rand()%2;
                humain[i].vitesse = 5 + rand()%2;
                humain[i].robustesse = 2 + rand()%2;
            }
            else if (niveau == 1) {   // normal
                humain[i].pv_max = 10 +rand()%2 ;
                humain[i].vitesse = 4 +rand()%2 ;
                humain[i].robustesse = 1 +rand()%2 ;
            }
            else  if(niveau == 2 ){                    // difficile
                humain[i].pv_max = 6 +rand()%2 ;
                humain[i].vitesse = 3 +rand()%2 ;
                humain[i].robustesse = 1;
            }

        } else {

            if (niveau == 0) {        // facile
                humain[i].pv_max = 20 +rand()%2 ;
                humain[i].vitesse = 4 +rand()%2 ;
                humain[i].robustesse = 3 +rand()%2 ;
            }
            else if (niveau == 1) {   // normal
                humain[i].pv_max = 15 +rand()%2 ;
                humain[i].vitesse = 3 +rand()%2 ;
                humain[i].robustesse = 2 +rand()%2 ;
            }
            else if (niveau == 2) {                    // difficile
                humain[i].pv_max = 10 +rand()%2 ;
                humain[i].vitesse = 2 +rand()%2 ;
                humain[i].robustesse =  2+rand()%2 ;
            }

        }

        humain[i].pv = humain[i].pv_max;
    }

    Uint32 dernier_temps_pv = SDL_GetTicks();
    Uint32 dernier_temps_age = SDL_GetTicks();
    Uint32 dernier_temps_reproduction = SDL_GetTicks();
    Uint32 dernier_temps_ressource_spawn = SDL_GetTicks();
    Uint32 dernier_temps_annee = SDL_GetTicks();
    Uint32 dernier_temps_virus = SDL_GetTicks();

    int annee = 1;

    int virus_deja_apparut = 0;
    int delai_virus;

    if (niveau == 0) {
        delai_virus = 60000;
    }
    else if (niveau == 1) {
        delai_virus = 30000;
    }
    else {
        delai_virus = 15000;
    }

    int delai_ressource;   // plus le niveau est facile plus il y a des ressources

    if (niveau == 0) {
        delai_ressource = 2000;
    }
    else if (niveau == 1) {
        delai_ressource = 3000;
    }
    else {
        delai_ressource = 4000;
    }


    int frame_intro = 0;
    int avancer_frame = 0;
    Uint32 dernier_changement_intro = SDL_GetTicks();
    int delai_intro = 3000;

    while (running) {

        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        // ========================== EVENEMENTS ==========================
        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_f) {     // si la touche f est appuyer
                    avancer_frame = 1;
                }
            }

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_UP) {

                vitesse_simulation *= 2;                                   // la touche fleche haut --> accelerer

                if (vitesse_simulation > 8) {
                    vitesse_simulation = 8;
                }

                DELAI_MS = 30 / vitesse_simulation;
            }

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_DOWN) {

                vitesse_simulation /= 2;

                if (vitesse_simulation < 0.25) {
                    vitesse_simulation = 0.25;
                }

                DELAI_MS = 30 / vitesse_simulation;
            }

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_SPACE && ecran == 3) {
                pause = !pause;
            }

            if (event.type == SDL_QUIT){
                running = 0;
            }

            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_RETURN && ecran == 1) { // touche entrée
                    ecran = 3;
                    annee = 1;
                    Mix_HaltMusic();  // libere la musique 

                    dernier_temps_pv = SDL_GetTicks();                       // je saute la cinematique donc je renitialise tous les timer 
                    dernier_temps_age = SDL_GetTicks();                        // pour que la simulation commence vrmt a cet instant la 
                    dernier_temps_reproduction = SDL_GetTicks();
                    dernier_temps_ressource_spawn = SDL_GetTicks();
                    dernier_temps_annee = SDL_GetTicks();
                    dernier_temps_virus = SDL_GetTicks();
                }
            }

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {

                if (ecran == 1) {
                    ecran = 0; // retour au menu principal depuis les paramètres
                    Mix_PlayMusic(musique_menu, -1);  // relance la musique quand on reviens au menu
                }
                // ========================== MENU PARAMETRE ==========================
                else if (ecran == 2) {
                    ecran = 0; // retour au menu principal depuis les paramètre
                }
                else if(ecran == 3) {

                    if (confirmation_quitter == 0) {
                        pause = 1;                  // on met la simulation en pause
                        confirmation_quitter = 1;   // on affiche la question
                    }
                    else {
                        confirmation_quitter = 0;   // si on ré-appuie sur ESC, on annule
                        pause = 0;
                    }

                }
                else
                running = 0;

            }

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_q && confirmation_quitter == 1) {

                vitesse_simulation = 1;   // remettre les frame comme avant
                DELAI_MS = 30;

                reset_simulation(humain, zombi, ressource, &virus, &annee, &virus_deja_apparut, &dernier_temps_virus);
                nb_points_historique = 0;
                dernier_graphique = SDL_GetTicks();   // on vide le graphique
                ecran = 0; // retour menu
                Mix_PlayMusic(musique_menu, -1); // remettre la music

                confirmation_quitter = 0;  // enlever le message
                pause = 0;   // remettre la simulation en marche
            }

            if (ecran == 0 && event.type == SDL_MOUSEBUTTONDOWN) {

                int x = 120;
                int y = 300;
                int w, h;

                TTF_SizeUTF8(font_menu, "LANCER", &w, &h);
                x = 640 - w / 2;
                y = 260;

                if (mouseX >= x && mouseX <= x + w &&
                mouseY >= y && mouseY <= y + h) {

                    Mix_PlayChannel(-1, son_clic, 0);   // faire jouer le son clic quand je clic sur les mots

                    vitesse_simulation = 1.0;
                    DELAI_MS = 30;

                    if (niveau == 0) {            // gerer les niveaux
                        delai_virus = 60000;
                        delai_ressource = 1000;
                        nb_ressources_depart = 300;
                        nb_humains_depart = 90;
                    }
                    else if (niveau == 1) {
                        delai_virus = 30000;
                        delai_ressource = 1000;
                        nb_ressources_depart = 200;
                        nb_humains_depart = 70;
                    }
                    else {
                        delai_virus = 15000;
                        delai_ressource = 2000;
                        nb_ressources_depart = 100;
                        nb_humains_depart = 50;
                    }

                    reset_simulation(humain, zombi, ressource, &virus, &annee, &virus_deja_apparut, &dernier_temps_virus);

                    historique_humain[0] = nb_humains_depart;
                    historique_zombie[0] = 0;

                    nb_points_historique = 1;
                    dernier_graphique = SDL_GetTicks();

                    ecran = 1;
                    frame_intro = 0;
                    dernier_changement_intro = SDL_GetTicks();

                    dernier_temps_pv = SDL_GetTicks();             // renitialiser le timer pour que ce commence a partir du lancement
                    dernier_temps_age = SDL_GetTicks();
                    dernier_temps_reproduction = SDL_GetTicks();
                    dernier_temps_ressource_spawn = SDL_GetTicks();
                    dernier_temps_annee = SDL_GetTicks();
                    dernier_temps_virus = SDL_GetTicks();

                    Mix_PlayMusic(musique_news, -1);// je lance la musique des news
                }

                TTF_SizeUTF8(font_menu, "PARAMETRE", &w, &h);
                x = 640 - w / 2;
                y = 260 + 120;

                if (mouseX >= x && mouseX <= x + w &&
                mouseY >= y && mouseY <= y + h) {

                    ecran = 2;
                    Mix_PlayChannel(-1, son_clic, 0);   // faire jouer le son clic quand je clic sur les mots
                }

                TTF_SizeUTF8(font_menu, "QUITTER", &w, &h);
                x = 640 - w / 2;
                y = 260 + 2 * 120;

                if (mouseX >= x && mouseX <= x + w &&
                mouseY >= y && mouseY <= y + h) {

                    Mix_PlayChannel(-1, son_clic, 0);   // faire jouer le son clic quand je clic sur les mots
                    running = 0;
                }

            }
            //===========gestion des evenement dans le menu parametre====

            else  if (ecran == 2 && event.type == SDL_MOUSEBUTTONDOWN) {

                if (mouseX >= 240 && mouseX <= 460 && mouseY >= 230 && mouseY <= 530) {
                    Mix_PlayChannel(-1, son_clic, 0);   // faire jouer le son clic quand je clic sur les mots
                    niveau = 0;
                }
                if (mouseX >= 510 && mouseX <= 730 && mouseY >= 230 && mouseY <= 530) {
                    Mix_PlayChannel(-1, son_clic, 0);   // faire jouer le son clic quand je clic sur les mots
                    niveau = 1;
                }
                if (mouseX >= 780 && mouseX <= 1000 && mouseY >= 230 && mouseY <= 530) {
                    Mix_PlayChannel(-1, son_clic, 0);   // faire jouer le son clic quand je clic sur les mots
                    niveau = 2;
                }
            }
        }

        // ========================== MENU PRINCIPAL ==========================
        if (ecran == 0) {

            // image en fond//

            SDL_Rect ecran_noir = {205, 115, 820, 455};
            SDL_SetRenderDrawColor(ren, 130, 130, 130, 255);   // carre noir
            SDL_RenderFillRect(ren, &ecran_noir);

            SDL_RenderClear(ren);
            SDL_Rect dst_fond = {0, 0, 1280, 720};

            SDL_RenderCopy(ren, fond_ville, NULL, NULL);

            /* === TITRE === */
            SDL_Surface *surf_title = TTF_RenderUTF8_Blended(font_title, "Menu Principal", blanc);
            SDL_Texture *tex_title = SDL_CreateTextureFromSurface(ren, surf_title);

            int tw, th;
            SDL_QueryTexture(tex_title, NULL, NULL, &tw, &th);

            SDL_Surface *surf_title_ombre = TTF_RenderUTF8_Blended(font_title, "Menu Principal", noir);
            SDL_Texture *tex_title_ombre = SDL_CreateTextureFromSurface(ren, surf_title_ombre);

            SDL_Rect dst_title_ombre = {640 - tw/2 + 10, 100 + 10, tw, th};
            SDL_RenderCopy(ren, tex_title_ombre, NULL, &dst_title_ombre);

            SDL_FreeSurface(surf_title_ombre);
            SDL_DestroyTexture(tex_title_ombre);

            SDL_Rect dst_title = {640 - tw/2, 100, tw, th};
            SDL_RenderCopy(ren, tex_title, NULL, &dst_title);

            SDL_FreeSurface(surf_title);
            SDL_DestroyTexture(tex_title);

            /* === MENU GAUCHE === */
            const char *menu[] = {
                "LANCER",
                "PARAMETRE",
                "QUITTER",
            };

            for (int i = 0; i < 3; i++) {

                int y = 260 + i * 120;

                SDL_Surface *surf = TTF_RenderUTF8_Blended(font_menu, menu[i], blanc);
                SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);

                int w, h;
                SDL_QueryTexture(tex, NULL, NULL, &w, &h);

                int x = 640 - w / 2;

                if (mouseX >= x && mouseX <= x + w &&
                mouseY >= y && mouseY <= y + h)
                {
                    SDL_Rect fond_hover = {160, y - 12, 1000, h + 20};

                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                    SDL_SetRenderDrawColor(ren, 100, 100, 100, 170);
                    SDL_RenderFillRect(ren, &fond_hover);

                }

                // effet glitch  qui bougent
                if (rand() % 10== 0) {
                    int glitch_y = rand() % 720;
                    int glitch_h = rand() % 15 + 2;
                    SDL_Rect glitch = {0, glitch_y, 1280, glitch_h};
                    SDL_SetRenderDrawColor(ren, 100, 100, 100, 30);  // teinte gris
                    SDL_RenderFillRect(ren, &glitch);
                }

                SDL_RenderCopy(ren, fond_menu, NULL, &dst_fond);

                SDL_Surface *surf_ombre = TTF_RenderUTF8_Blended(font_menu, menu[i], noir);
                SDL_Texture *tex_ombre = SDL_CreateTextureFromSurface(ren, surf_ombre);

                SDL_Rect dst_ombre = {x + 10, y + 10, w, h};
                SDL_RenderCopy(ren, tex_ombre, NULL, &dst_ombre);

                SDL_FreeSurface(surf_ombre);
                SDL_DestroyTexture(tex_ombre);

                SDL_Rect dst = {x, y, w, h};
                SDL_RenderCopy(ren, tex, NULL, &dst);

                SDL_FreeSurface(surf);
                SDL_DestroyTexture(tex);
            }

        }

        // ========================== CINEMATIQUE ==========================
        else if (ecran == 1) {    // cinematique

            Uint32 maintenant = SDL_GetTicks();
            // mettre une music de cinematique

            if (maintenant - dernier_changement_intro >= delai_intro) {
                frame_intro++;
                dernier_changement_intro = maintenant;

                if (frame_intro >= NB_IMAGES_INTRO) {
                    ecran = 3; // après l'intro, on lance la simulation
                    frame_intro = NB_IMAGES_INTRO - 1;
                    Mix_HaltMusic();  // on libere les music
                    annee = 1;                                  // on met ca pour que la simulation commence apres la cinematique
                    dernier_temps_annee = SDL_GetTicks();
                    dernier_temps_pv = SDL_GetTicks();
                    dernier_temps_age = SDL_GetTicks();
                    dernier_temps_reproduction = SDL_GetTicks();
                    dernier_temps_ressource_spawn = SDL_GetTicks();
                    dernier_temps_annee = SDL_GetTicks();
                    dernier_temps_virus = SDL_GetTicks();
                }
            }

            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);

            SDL_Rect dst_intro = {190, 75, 910, 575};

            if (frame_intro < NB_IMAGES_INTRO) {
                SDL_RenderCopy(ren, intro[frame_intro], NULL, &dst_intro);
            }
            SDL_Rect dst_bord = {0, 0, 1280, 720};
            SDL_RenderCopy(ren, fond_menu, NULL, &dst_bord);
        }
        // ========================== SIMULATION ==========================
        else if (ecran == 3  ) { // simulation

            //===============dessiner l'interface gauche=================/

            int nb_humains = 0;

            for (int i = 0; i < MAX_HUMAIN; i++) {
                if (humain[i].vivant) {            // compteur de humains
                    nb_humains++;
                }
            }

            int nb_zombi = 0;

            for (int i = 0; i < MAX_ZOMBIE; i++) {
                if (zombi[i].vivant) {            // compteur de zombi
                    nb_zombi++;
                }
            }

            if (pause == 0 && SDL_GetTicks() - dernier_graphique >= 1000 / vitesse_simulation) {   // si la simulation est pas en pause
                // on trace un points tous les x temps pour eviter que ce ce finnisse en 5 sec
                dernier_graphique = SDL_GetTicks();                                    // on peut donc gerer le graphique comme ca

                if (nb_points_historique < MAX_HISTORIQUE) {

                    historique_humain[nb_points_historique] = nb_humains;
                    historique_zombie[nb_points_historique] = nb_zombi;

                    nb_points_historique++;
                }
            }

            int nb_ressource = 0;

            for (int i = 0; i < MAX_RESSOURCE; i++) {
                if (ressource[i].active) {
                    nb_ressource++;            // compteur de ressources
                }
            }

            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);

            SDL_Rect dest_fond = {0, 0, LARGEUR, HAUTEUR};
            SDL_RenderCopy(ren, fond_simulation, NULL, &dest_fond);

            //===============dessiner l'interface droit=================/

            SDL_Rect rect_droit = {900, 0, 380, 720};
            SDL_SetRenderDrawColor(ren, 100, 120, 130, 255);
            SDL_RenderFillRect(ren, &rect_droit);

            // ligne separation simulation / panneau droit
            SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
            SDL_RenderDrawLine(ren, 900, 0, 900, 720);

            // lignes de separation sections
            SDL_RenderDrawLine(ren, 900, 240, 1280, 240);
            SDL_RenderDrawLine(ren, 900, 480, 1280, 480);

            SDL_Color blanc = {255, 255, 255, 255};

            //============= SECTION 1 : STATS + TEMPS =============

            // temps en haut a droite (en annee = age timer)
            char texte_temps[50];
            sprintf(texte_temps, "An : %d", annee);
            SDL_Surface *surf_temps = TTF_RenderUTF8_Blended(font_menu, texte_temps, blanc);
            SDL_Texture *tex_temps = SDL_CreateTextureFromSurface(ren, surf_temps);
            SDL_Rect dst_temps = {1150, 5, 120, 35};
            SDL_RenderCopy(ren, tex_temps, NULL, &dst_temps);
            SDL_FreeSurface(surf_temps);
            SDL_DestroyTexture(tex_temps);

            // ===== Affichage des stats triées du plus grand au plus petit =====

            const char *noms_stats[3] = {
                "Humains",
                "Ressources",
                "Zombies"
            };

            
            int valeurs_stats[3] = {
                nb_humains,               // leur compteur associer
                nb_ressource,
                nb_zombi
            };

                                         // Les 3 couleurs associées
            SDL_Color couleurs_stats[3] = {
                {240, 220, 180, 255}, // humains : beige
                {50, 0, 200, 255},   // ressources : bleu
                {0, 255, 0, 255}     // zombies : vert
            };

                                            // Les 3 positions possibles en y dans le panneau droit
            int positions_y[3] = {     
                50,   // première ligne
                110,  // deuxième ligne
                170   // troisième ligne
            };

            // On trie les stats du plus grand au plus petit
            for (int i = 0; i < 3; i++) {
                for (int j = i + 1; j < 3; j++) {    // on regarde chaque stat pour chaque position i

                    if (valeurs_stats[j] > valeurs_stats[i]) {

                        // échange des valeurs
                        int temp_valeur = valeurs_stats[i];
                        valeurs_stats[i] = valeurs_stats[j];
                        valeurs_stats[j] = temp_valeur;

                        // échange des noms
                        const char *temp_nom = noms_stats[i];
                        noms_stats[i] = noms_stats[j];
                        noms_stats[j] = temp_nom;

                        // échange des couleurs
                        SDL_Color temp_couleur = couleurs_stats[i];
                        couleurs_stats[i] = couleurs_stats[j];
                        couleurs_stats[j] = temp_couleur;
                    }
                }
            }

            // On affiche les 3 stats dans l'ordre trié
            for (int i = 0; i < 3; i++) {

                char texte_stat[50];
                sprintf(texte_stat, "%s : %d", noms_stats[i], valeurs_stats[i]);

                SDL_Surface *surf_stat = TTF_RenderUTF8_Blended(font_menu, texte_stat, couleurs_stats[i]);
                SDL_Texture *tex_stat = SDL_CreateTextureFromSurface(ren, surf_stat);

                SDL_Rect dst_stat = {910, positions_y[i], 250, 40};

                SDL_RenderCopy(ren, tex_stat, NULL, &dst_stat);

                SDL_FreeSurface(surf_stat);
                SDL_DestroyTexture(tex_stat);
            }

            // indicateur vitesse
            char texte_etat_vitesse[50];

            sprintf(texte_etat_vitesse, "Vitesse x%.2f", vitesse_simulation);

            SDL_Surface *surf_etat_vitesse = TTF_RenderUTF8_Blended(font_menu, texte_etat_vitesse, blanc);
            SDL_Texture *tex_etat_vitesse = SDL_CreateTextureFromSurface(ren, surf_etat_vitesse);
            SDL_Rect dst_etat_vitesse = {910, 5, 200, 35};  // y=5 pour tout en haut
            SDL_RenderCopy(ren, tex_etat_vitesse, NULL, &dst_etat_vitesse);
            SDL_FreeSurface(surf_etat_vitesse);
            SDL_DestroyTexture(tex_etat_vitesse);

            //============= SECTION 2 : HISTORIQUE POPULATION =============

            SDL_Surface *surf_hist = TTF_RenderUTF8_Blended(font_menu, "Historique population", blanc);
            SDL_Texture *tex_hist = SDL_CreateTextureFromSurface(ren, surf_hist);
            SDL_Rect dst_hist = {910, 248, 340, 35};
            SDL_RenderCopy(ren, tex_hist, NULL, &dst_hist);
            SDL_FreeSurface(surf_hist);
            SDL_DestroyTexture(tex_hist);

            // zone graphique (vide pour l'instant)
            SDL_Rect zone_graph = {910, 288, 355, 180};
            SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
            SDL_RenderFillRect(ren, &zone_graph);

            dessiner_courbe(ren, historique_humain, nb_points_historique, MAX_HUMAIN, 220, 200, 160);
            dessiner_courbe(ren, historique_zombie, nb_points_historique, MAX_ZOMBIE, 0, 255, 0);

            //============= SECTION 3 : COMMANDES =============

            SDL_Surface *surf_cmd = TTF_RenderUTF8_Blended(font_menu, "Commandes", blanc);
            SDL_Texture *tex_cmd = SDL_CreateTextureFromSurface(ren, surf_cmd);
            SDL_Rect dst_cmd = {910, 488, 200, 35};
            SDL_RenderCopy(ren, tex_cmd, NULL, &dst_cmd);
            SDL_FreeSurface(surf_cmd);
            SDL_DestroyTexture(tex_cmd);

            const char *touches[] = {
                "Pause        : ESPACE",
                "Accelere     : HAUT",
                "Ralentit     : BAS",
                "Frame x frame: F",
            };

            for (int i = 0; i < 4; i++) {
                SDL_Surface *surf_t = TTF_RenderUTF8_Blended(font_menu, touches[i], blanc);
                SDL_Texture *tex_t = SDL_CreateTextureFromSurface(ren, surf_t);
                SDL_Rect dst_t = {910, 530 + i * 45, 355, 35};
                SDL_RenderCopy(ren, tex_t, NULL, &dst_t);
                SDL_FreeSurface(surf_t);
                SDL_DestroyTexture(tex_t);
            }

            //============dessiner ressources======//

            for (int i = 0; i < MAX_RESSOURCE; i++) {

                if(ressource[i].active !=0) {

                    SDL_Rect ombre_ressource = {ressource[i].x + 2, ressource[i].y + 2, 5, 5};
                    SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);    // dessiner l'ombre de la ressource
                    SDL_RenderFillRect(ren, &ombre_ressource);

                    SDL_Rect rect_ressource = {ressource[i].x, ressource[i].y, 5, 5};
                    SDL_SetRenderDrawColor(ren, 50, 0, 200, 255);       // dessiner la ressource
                    SDL_RenderFillRect(ren, &rect_ressource);
                }

            }

            // ligne separation simulation / panneau droit
            SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
            SDL_RenderDrawLine(ren, 900, 0, 900, 720);

            //==============Gestion timer virus===========
            if (virus_deja_apparut == 0 && SDL_GetTicks() - dernier_temps_virus >= delai_virus / vitesse_simulation) {  // au bout d'un certain temp il spawn
                virus.active = 1;
                virus_deja_apparut = 1;
                virus.nb_toucher =0;
            }

            if ( pause == 0 || avancer_frame ==1) {

                if (SDL_GetTicks() - dernier_temps_annee >= 15000 / vitesse_simulation) {
                    annee++;
                    dernier_temps_annee = SDL_GetTicks();             // gerer le temp en anné
                }

                // ========déplacement du virus AVANT les collisions
                if(virus.active == 1) {

                    int boost_deplacement = vitesse_simulation / 2;

                    if (boost_deplacement < 1) {
                        boost_deplacement = 1;
                    }

                    if(rand()%2 == 0) {  // utilise rand pour ralentire et etre fluide(eviter tremblement)
                        virus.x += virus.dx*boost_deplacement;
                        virus.y += virus.dy*boost_deplacement;
                    }

                    if (rand() % 50 == 0) {
                        virus.dx = rand()%3 - 1;
                        virus.dy = rand()%3 - 1;
                    }

                    if (virus.x < 20) virus.x = 20;
                    if (virus.x > 870) virus.x = 870;    // empêcher le virus de toucher les rebords

                    if (virus.y < 20) virus.y = 20;
                    if (virus.y > 690) virus.y = 690;
                                    }

                // déplacement des zombies AVANT les collisions
                for(int i = 0; i < MAX_ZOMBIE; i++) {
                    if(zombi[i].vivant == 1) {

                        int cible = -1;
                        int plus_court = 999999;

                        // chercher l'humain le plus proche
                        for (int j = 0; j < MAX_HUMAIN ; j++) {   // pour chaque humain. je divise par un nombre pour diviser le tableau et gerer a chaque fois si
                            if (humain[j].vivant) {                                         // ils chassent plus ou moins d'humains

                                int dx = humain[j].x - zombi[i].x;
                                int dy = humain[j].y - zombi[i].y;

                                int distance = dx*dx + dy*dy; // distance sans sqrt

                                if (distance < plus_court) {
                                    plus_court = distance;
                                    cible = j;
                                }
                            }
                        }

                        int boost_deplacement = vitesse_simulation / 2;

                        if (boost_deplacement < 1) {
                            boost_deplacement = 1;
                        }

                        int valeur;
                        if(niveau == 0){
                            valeur =3;
                        }
                        else if(niveau == 1) {
                            valeur =10;
                        }
                        else  if(niveau == 2)  {
                            valeur = 25;
                        }
                        // aller vers lui
                        if (cible != -1 && rand()%100 < valeur) {   //
                            if (humain[cible].x > zombi[i].x)
                            zombi[i].x += zombi[i].vitesse * boost_deplacement;

                            if (humain[cible].x < zombi[i].x)
                            zombi[i].x -= zombi[i].vitesse * boost_deplacement;

                            if (humain[cible].y > zombi[i].y)
                            zombi[i].y += zombi[i].vitesse * boost_deplacement;

                            if (humain[cible].y < zombi[i].y)
                            zombi[i].y -= zombi[i].vitesse * boost_deplacement;
                        }

                        if (zombi[i].x < 20) zombi[i].x = 20;
                        if (zombi[i].x > 870) zombi[i].x = 870;
                        // empecher le zombie de depasser l'ecran
                        if (zombi[i].y < 20) zombi[i].y = 20;
                        if (zombi[i].y > 690) zombi[i].y = 690;
                    }
                }
                //==============gestion timer pv(simuler la faim=========)
                if (SDL_GetTicks() - dernier_temps_pv >= 15000 / vitesse_simulation) {
                    for (int i = 0; i < MAX_HUMAIN; i++) {
                        if (humain[i].vivant ) {
                            if (niveau == 0) {
                                humain[i].pv -= 1; // facile
                            }
                            else if (niveau == 1) {
                                humain[i].pv -= 1; // normal
                            }
                            else if (niveau == 2) {
                                humain[i].pv -= 2; // difficile
                            }
                        }
                    }
                    dernier_temps_pv = SDL_GetTicks();
                }

                //==============gestion timer age(simuler la viellesse=========)
                if (SDL_GetTicks() - dernier_temps_age >= 15000 / vitesse_simulation) {
                    for (int i = 0; i < MAX_HUMAIN; i++) {
                        if (humain[i].vivant) {
                            humain[i].age += 1;

                            if (humain[i].age >= 20) {
                                humain[i].vivant = 0;
                            }
                        }
                    }
                    dernier_temps_age = SDL_GetTicks();
                }
                //==============gestion timer rep(simuler la reproduction=========)
                if (SDL_GetTicks() - dernier_temps_reproduction >= 15000 / vitesse_simulation) {
                    for (int i = 0; i < MAX_HUMAIN; i++) {
                        if (humain[i].vivant && humain[i].delai_reproduction > 0) {
                            humain[i].delai_reproduction -= 1;  // permet de mettre un peux de temp avant de
                        }                                        //se reproduire a nv
                    }
                    dernier_temps_reproduction = SDL_GetTicks();
                }

                //==============gestion timer ressource (reapparition=========)
                if (SDL_GetTicks() - dernier_temps_ressource_spawn >= delai_ressource / vitesse_simulation) {
                    for (int i = 0; i < MAX_RESSOURCE; i++) {
                        if (ressource[i].active == 0) {
                            ressource[i].x = rand() %900;
                            ressource[i].y = rand() %700;
                            ressource[i].active = 1;  // elle reapparait
                            break;
                        }
                    }
                    dernier_temps_ressource_spawn = SDL_GetTicks();
                }

                for (int i = 0; i < MAX_HUMAIN; i++) {

                    if (humain[i].vivant == 1) {

                        // déplacement humain
                        int boost_deplacement = vitesse_simulation / 2;

                        if (boost_deplacement < 1) {
                            boost_deplacement = 1;
                        }

                        // SI L'HUMAIN A FAIM : il va vers la nourriture
                        if (humain[i].pv < humain[i].pv_max / 2 ) {

                            // chercher la ressource la plus proche
                            int ressource_proche = -1;
                            int distance_plus_courte = 999999999;

                            for (int j = 0; j < MAX_RESSOURCE; j++) {

                                if (ressource[j].active == 1) {

                                    int dx = ressource[j].x - humain[i].x;
                                    int dy = ressource[j].y - humain[i].y;

                                    int distance = dx * dx + dy * dy;     // car distance c'est un carré (pythagore)

                                    if (distance < distance_plus_courte) {
                                        distance_plus_courte = distance;
                                        ressource_proche = j;
                                    }
                                }
                            }

                            if (ressource_proche != -1  && rand()%100 < 20) {

                                if (humain[i].x < ressource[ressource_proche].x) {
                                    humain[i].x += humain[i].vitesse;
                                }

                                if (humain[i].x > ressource[ressource_proche].x) {
                                    humain[i].x -= humain[i].vitesse;
                                }

                                if (humain[i].y < ressource[ressource_proche].y) {
                                    humain[i].y += humain[i].vitesse;
                                }

                                if (humain[i].y > ressource[ressource_proche].y) {
                                    humain[i].y -= humain[i].vitesse;
                                }
                            }
                        }

                        // SINON : il garde le déplacement aléatoire comme avant
                        else {

                            if(rand()%4 == 0) {
                                humain[i].x += humain[i].dx * humain[i].vitesse* boost_deplacement;
                                humain[i].y += humain[i].dy * humain[i].vitesse* boost_deplacement;
                            }

                            if (rand() % 30 == 0) {
                                humain[i].dx = rand()%3 - 1;
                                humain[i].dy = rand()%3 - 1;
                            }
                        }

                        if (humain[i].x < 20) humain[i].x = 20;
                        if (humain[i].x > 870) humain[i].x = 870;
                        // pour empecher l'humain de depasser l'ecran
                        if (humain[i].y < 20) humain[i].y = 20;
                        if (humain[i].y > 690) humain[i].y = 690;

                        // manger ressource, tous les i dans chaque j
                        for(int j =0 ; j < MAX_RESSOURCE ; j++){

                            if (humain[i].pv < humain[i].pv_max &&
                            ressource[j].active &&
                            ressource[j].x >= humain[i].x &&
                            ressource[j].x <= humain[i].x + 7 &&   // collision entre humain et herbe
                            ressource[j].y >= humain[i].y &&
                            ressource[j].y <= humain[i].y + 7)
                            {
                                ressource[j].active = 0;  //herbe disparait
                                humain[i].pv += 1;

                                if(humain[i].pv >= humain[i].pv_max) {
                                    humain[i].pv = humain[i].pv_max;
                                }
                            }
                        }

                        // collision virus -> humain
                        if(virus.active == 1) {
                            if (humain[i].x < virus.x + 10 &&
                            humain[i].x + 10 > virus.x &&   // collision entre virus et humain
                            humain[i].y < virus.y + 10 &&
                            humain[i].y + 10 > virus.y) {

                                transformer_en_zombi(humain, zombi, i);
                                virus.nb_toucher++;

                                int seuil;
                                if(niveau == 0) {
                                    seuil = 1;
                                }
                                else if (niveau == 1) {
                                    seuil = 2;

                                }
                                else if(niveau == 3) {
                                    seuil = 3;
                                }

                                if (virus.nb_toucher >= seuil) {
                                    virus.active = 0;
                                }

                                continue; // l'humain est devenu zombie donc il ne peut pas se reproduire
                            }
                        }

                        // collision zombie -> humain
                        // IMPORTANT : avant reproduction
                        for(int l = 0; l < MAX_ZOMBIE; l++) {
                            if (zombi[l].vivant == 1) {

                                if (humain[i].x < zombi[l].x + 10 &&
                                humain[i].x + 10 > zombi[l].x &&
                                humain[i].y < zombi[l].y + 10 &&
                                humain[i].y + 10 > zombi[l].y) {

                                    int chance_humain;

                                    if (niveau == 0) {
                                        chance_humain = 70;
                                    }

                                    else if (niveau == 1) {
                                        chance_humain = 50;
                                    }

                                    else {
                                        chance_humain = 30;
                                    }

                                    int chance_finale = chance_humain + (humain[i].robustesse - zombi[l].robustesse) * 5; //bonus ou malus selon la difference de robustesse

                                    if (chance_finale < 5)  chance_finale = 5;
                                    if (chance_finale > 95) chance_finale = 95;

                                    if (humain[i].age > 3 && rand() % 100 < chance_finale) { // si l'humain est adulte et que le rand tombe dans sa chance
                                        zombi[l].vivant = 0;                                    // l'humain gagne, le zombie meurt
                                    } else {
                                        transformer_en_zombi(humain, zombi, i);

                                        // le zombie s'affaiblit à chaque contamination
                                        zombi[l].robustesse--;
                                        if (zombi[l].robustesse <= 0) {
                                            zombi[l].vivant = 0;  // trop affaibli, il "meurt"
                                        }
                                    }

                                    break;
                                }
                            }
                        }

                        if (humain[i].vivant == 0) {
                            continue; // l'humain vient d'être transformé donc stop
                        }

                        // reproduction humain + humain seulement après les contaminations
                        if (humain[i].age > 3 && humain[i].delai_reproduction == 0){

                            int bebe_cree = 0;

                            for(int j = 0; j < MAX_HUMAIN && bebe_cree == 0; j++) {

                                if(humain[j].vivant == 1 &&
                                i != j &&  // pour pas ce reproduir lui meme
                                humain[j].age > 3 &&
                                humain[j].delai_reproduction == 0){   // condition d'age

                                    if (humain[i].x < humain[j].x + 20 &&
                                    humain[i].x + 20 > humain[j].x &&   //collision
                                    humain[i].y < humain[j].y + 20 &&
                                    humain[i].y + 20 > humain[j].y) {

                                        for(int k = 0; k < MAX_HUMAIN; k++) {  // je parcour un AUTRE tableau avec de la place pour un autre bebe
                                            if (humain[k].vivant == 0 ) {
                                                humain[k].x = humain[i].x + 10;  // je fais spawn le bb a coté
                                                humain[k].y = humain[i].y + 10;

                                                humain[k].dx = rand()%3 - 1;
                                                humain[k].dy = rand()%3 - 1;

                                                humain[k].vivant = 1;  // j'initialise ces donne
                                                humain[k].age = 1;

                                                humain[k].vitesse = (humain[i].vitesse + humain[j].vitesse) / 2;
                                                humain[k].robustesse = (humain[i].robustesse + humain[j].robustesse) / 2;  // je fais un melange genetique de ces deux parents

                                                humain[k].taille = rand()%2;

                                                if (humain[k].taille == 0) {
                                                    humain[k].pv_max = 10;
                                                } else {
                                                    humain[k].pv_max = 15;
                                                }

                                                humain[k].pv = humain[k].pv_max;

                                                humain[k].delai_reproduction = 5;
                                                humain[i].delai_reproduction = 5;
                                                humain[j].delai_reproduction = 5;

                                                bebe_cree = 1;
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // affichege, important de separer si je mais du gestion de temp
                    // dessin humain qui sont viviants

                }

            }

            avancer_frame = 0;  // pour pouvoir re appuyer sur f et passer etape par etape

            // gerer les dessin

            for (int i = 0; i < MAX_HUMAIN; i++) {

                if(humain[i].vivant != 0 ) {

                    int a;
                    int b;

                    if(humain[i].taille == 0) {
                        a = 7;
                        b = 7;
                    }
                    else{
                        a = 14;
                        b = 14;
                    }

                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

                    SDL_Rect ombre_humain = {humain[i].x + 3, humain[i].y + 3, a, b};
                    SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);
                    SDL_RenderFillRect(ren, &ombre_humain);

                    SDL_Rect rect_humain = {humain[i].x, humain[i].y, a, b};
                    SDL_SetRenderDrawColor(ren, 240, 220, 180, 255);  // couleur beige
                    SDL_RenderFillRect(ren, &rect_humain);

                    // =========================passer la souris par dessus un humain
                    if (mouseX >= humain[i].x - 30 && mouseX <= humain[i].x + 30 &&
                    mouseY >= humain[i].y  - 30 && mouseY <= humain[i].y + 30) {   // plus 30 et -30 pour detecter quand la souris est autour du carré (plus fluide)

                        SDL_Rect info = {humain[i].x + 10, humain[i].y - 10,300, 150};

                        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                        SDL_SetRenderDrawColor(ren, 128, 128, 128, 180);
                        SDL_RenderFillRect(ren, &info);

                        // afficher le texte PV ET AGE
                        char texte1[50];
                        sprintf(texte1, "PV: %d      Age: %d", humain[i].pv, humain[i].age);

                        SDL_Color noir = {0, 0, 0, 255};

                        SDL_Surface *surf1 = TTF_RenderUTF8_Blended(font_menu, texte1, noir);
                        SDL_Texture *tex1 = SDL_CreateTextureFromSurface(ren, surf1);

                        SDL_Rect dst1 = {info.x + 5, info.y + 5, 200, 30};

                        SDL_RenderCopy(ren, tex1, NULL, &dst1);

                        SDL_FreeSurface(surf1);
                        SDL_DestroyTexture(tex1);

                        // afficher texte vitesse et robustesse
                        char texte2[50];
                        sprintf(texte2, "Vitesse: %d      Robustesse: %d", humain[i].vitesse, humain[i].robustesse);

                        SDL_Surface *surf2 = TTF_RenderUTF8_Blended(font_menu, texte2, noir);
                        SDL_Texture *tex2 = SDL_CreateTextureFromSurface(ren, surf2);

                        SDL_Rect dst2 = {info.x + 5, info.y + 35, 200, 30};

                        SDL_RenderCopy(ren, tex2, NULL, &dst2);

                        SDL_FreeSurface(surf2);
                        SDL_DestroyTexture(tex2);

                        // afficher texte ETAT de l'individu
                        char texte3[50];
                        sprintf(texte3, "Etat : sain ");

                        SDL_Surface *surf3 = TTF_RenderUTF8_Blended(font_menu, texte3, noir);
                        SDL_Texture *tex3 = SDL_CreateTextureFromSurface(ren, surf3);

                        SDL_Rect dst3 = {info.x + 5, info.y + 65, 200, 30};

                        SDL_RenderCopy(ren, tex3, NULL, &dst3);

                        SDL_FreeSurface(surf3);
                        SDL_DestroyTexture(tex3);

                        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE); // remettre tous en opaque
                    }
                }

            }

            // dessin zombies
            for(int i = 0; i < MAX_ZOMBIE; i++) {
                if(zombi[i].vivant == 1) {       // si il y a une zombi dans le tableau, j'en dessine un a l'ecran

                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

                    SDL_Rect ombre_zombi = {zombi[i].x + 3, zombi[i].y + 3, 10, 10};
                    SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);
                    SDL_RenderFillRect(ren, &ombre_zombi);

                    SDL_Rect rect_zombi = {zombi[i].x, zombi[i].y, 10, 10};
                    SDL_SetRenderDrawColor(ren, 0, 255, 0, 255);  //couleur vert
                    SDL_RenderFillRect(ren, &rect_zombi);

                    //=========== passer la souris sur un zombi=============
                    if (mouseX >= zombi[i].x - 30 && mouseX <= zombi[i].x + 30 &&
                    mouseY >= zombi[i].y  - 30 && mouseY <= zombi[i].y + 30) {   // plus 30 et -30 pour detecter quand la souris est autour du carré (plus fluide)

                        SDL_Rect info = {zombi[i].x + 10, zombi[i].y - 10,300, 150};

                        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                        SDL_SetRenderDrawColor(ren, 0, 255, 128, 180);
                        SDL_RenderFillRect(ren, &info);

                        // afficher le texte PV ET AGE
                        char texte1[50];
                        sprintf(texte1, "PV: %d      Age: %d", zombi[i].pv, zombi[i].age);

                        SDL_Color noir = {0, 0, 0, 255};

                        SDL_Surface *surf1 = TTF_RenderUTF8_Blended(font_menu, texte1, noir);
                        SDL_Texture *tex1 = SDL_CreateTextureFromSurface(ren, surf1);

                        SDL_Rect dst1 = {info.x + 5, info.y + 5, 200, 30};

                        SDL_RenderCopy(ren, tex1, NULL, &dst1);

                        SDL_FreeSurface(surf1);
                        SDL_DestroyTexture(tex1);

                        // afficher texte vitesse et robustesse
                        char texte2[50];
                        sprintf(texte2, "Vitesse: %d      Robustesse: %d", zombi[i].vitesse, zombi[i].robustesse);

                        SDL_Surface *surf2 = TTF_RenderUTF8_Blended(font_menu, texte2, noir);
                        SDL_Texture *tex2 = SDL_CreateTextureFromSurface(ren, surf2);

                        SDL_Rect dst2 = {info.x + 5, info.y + 35, 200, 30};

                        SDL_RenderCopy(ren, tex2, NULL, &dst2);

                        SDL_FreeSurface(surf2);
                        SDL_DestroyTexture(tex2);

                        // afficher texte ETAT de l'individu
                        char texte3[50];
                        sprintf(texte3, "Etat : Infecté ");

                        SDL_Surface *surf3 = TTF_RenderUTF8_Blended(font_menu, texte3, noir);
                        SDL_Texture *tex3 = SDL_CreateTextureFromSurface(ren, surf3);

                        SDL_Rect dst3 = {info.x + 5, info.y + 65, 200, 30};

                        SDL_RenderCopy(ren, tex3, NULL, &dst3);

                        SDL_FreeSurface(surf3);
                        SDL_DestroyTexture(tex3);

                        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE); // remettre tous en opaque
                    }
                }
            }

            // dessin virus
            if(virus.active == 1) {   // si le virus est active je le dessine a l'ecran

                SDL_Rect ombre_virus = {virus.x + 3, virus.y + 3, 10, 10};
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);
                SDL_RenderFillRect(ren, &ombre_virus);

                SDL_Rect rect_virus = {virus.x, virus.y, 10, 10};
                SDL_SetRenderDrawColor(ren, 255, 0, 0, 255);
                SDL_RenderFillRect(ren, &rect_virus);
            }

            //=================== message de confirmation=====================/

            if (confirmation_quitter == 1) {

                // Création du carré noir au milieu de l'écran
                SDL_Rect carre = {390, 250, 500, 220};

                // Remplir le carré en noir
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                SDL_RenderFillRect(ren, &carre);

                // Dessiner le contour du carré en blanc
                SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
                SDL_RenderDrawRect(ren, &carre);

                // -------- Premier texte : QUITTER --------

                // Créer une surface avec le texte "QUITTER"
                SDL_Surface *surface = TTF_RenderUTF8_Blended(font_panel, "voulez vous quitter ?", blanc);

                // Transformer la surface en texture pour pouvoir l'afficher avec SDL
                SDL_Texture *texte = SDL_CreateTextureFromSurface(ren, surface);

                // Récupérer automatiquement la largeur et la hauteur du texte
                int w, h;
                SDL_QueryTexture(texte, NULL, NULL, &w, &h);

                // Position du texte "QUITTER"
                SDL_Rect dst = {520, 300, w, h};

                // Afficher le texte à l'écran
                SDL_RenderCopy(ren, texte, NULL, &dst);

                // Libérer la mémoire utilisée par le texte
                SDL_FreeSurface(surface);
                SDL_DestroyTexture(texte);

                // -------- Deuxième texte : Q --------

                // Créer une surface avec le texte "Q"
                SDL_Surface *surface2 = TTF_RenderUTF8_Blended(font_panel, "appuyer sur 'Q' pour quitter", blanc);

                // Transformer la surface en texture
                SDL_Texture *texte2 = SDL_CreateTextureFromSurface(ren, surface2);

                // Récupérer automatiquement la largeur et la hauteur du texte
                int w2, h2;
                SDL_QueryTexture(texte2, NULL, NULL, &w2, &h2);

                // Position du texte "appuyer sur 'Q' pour quitter"
                SDL_Rect dst2 = {480, 390, w2, h2};

                // Afficher le texte à l'écran
                SDL_RenderCopy(ren, texte2, NULL, &dst2);

                // Libérer la mémoire utilisée par le deuxième texte
                SDL_FreeSurface(surface2);
                SDL_DestroyTexture(texte2);
            }

        }
        // ========================== MENU PARAMETRE ==========================
        else if (ecran == 2) {

            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);

            SDL_RenderCopy(ren, fond_ville, NULL, NULL);

            // titre
            SDL_Surface *s = TTF_RenderUTF8_Blended(font_menu, "CHOIX DU NIVEAU", blanc);
            SDL_Texture *t = SDL_CreateTextureFromSurface(ren, s);
            int w, h;
            SDL_QueryTexture(t, NULL, NULL, &w, &h);
            SDL_Rect d = { 640 - w / 2, 95, w, h };
            SDL_RenderCopy(ren, t, NULL, &d);
            SDL_FreeSurface(s);
            SDL_DestroyTexture(t);

            // ligne sous le titre
            SDL_SetRenderDrawColor(ren, 150, 150, 150, 255);
            SDL_RenderDrawLine(ren, 230, 215, 1050, 215);

            const char *noms[3] = { "FACILE", "NORMAL", "DIFFICILE" };

            const char *descriptions[3][6] = {
                {
                    "Ressources abondantes.",
                    "Le virus arrive tard.",
                    "Les humains ont le",
                    "temps de survivre",
                    "et de se reproduire.",
                    ""
                },
                {
                    "Difficulte realiste.",
                    "Ressources equilibrees.",
                    "Mode de jeux conseille",
                    "pour une simulation",
                    "realiste",
                    ""
                },
                {
                    "Ressources rares.",
                    "Virus plus rapide.",
                    "Zombies agressifs",
                    "et plus intelligents.",
                    "Survie difficile.",
                    ""
                }
            };

            int positions_x[3] = { 240, 510, 780 };

            for (int i = 0; i < 3; i++) {

                SDL_Rect carte = { positions_x[i], 230, 260, 360 };

                // fond de la carte
                if (niveau == i) {
                    SDL_SetRenderDrawColor(ren, 100, 100, 100, 255);
                } else {
                    SDL_SetRenderDrawColor(ren, 50, 50, 50, 255);
                }
                SDL_RenderFillRect(ren, &carte);

                // contour
                if (niveau == i) {
                    SDL_SetRenderDrawColor(ren, 220, 220, 220, 255);
                } else {
                    SDL_SetRenderDrawColor(ren, 80, 80, 80, 255);
                }
                SDL_RenderDrawRect(ren, &carte);

                // nom du niveau
                SDL_Surface *sn = TTF_RenderUTF8_Blended(font_panel, noms[i], blanc);
                SDL_Texture *tn = SDL_CreateTextureFromSurface(ren, sn);
                int wn, hn;
                SDL_QueryTexture(tn, NULL, NULL, &wn, &hn);
                SDL_Rect dn = { positions_x[i] + 110 - wn / 2, 242, wn, hn };
                SDL_RenderCopy(ren, tn, NULL, &dn);
                SDL_FreeSurface(sn);
                SDL_DestroyTexture(tn);

                // ligne sous le nom
                SDL_SetRenderDrawColor(ren, 150, 150, 150, 255);
                SDL_RenderDrawLine(ren, positions_x[i], 275, positions_x[i] + 220, 275);

                // description
                for (int j = 0; j < 6; j++) {

                    // si la ligne est vide, on ne l'affiche pas
                    if (descriptions[i][j][0] != '\0') {

                        SDL_Surface *sd = TTF_RenderUTF8_Blended(font_panel, descriptions[i][j], blanc);
                        SDL_Texture *td = SDL_CreateTextureFromSurface(ren, sd);

                        int wd, hd;
                        SDL_QueryTexture(td, NULL, NULL, &wd, &hd);

                        SDL_Rect dd = { positions_x[i] + 12, 295 + j * 28, wd, hd };
                        SDL_RenderCopy(ren, td, NULL, &dd);

                        SDL_FreeSurface(sd);
                        SDL_DestroyTexture(td);
                    }
                }

                // indicateur selectionne en bas
                if (niveau == i) {
                    SDL_Rect indicateur = { positions_x[i], 545, 220, 35 };
                    SDL_SetRenderDrawColor(ren, 80, 80, 80, 255);
                    SDL_RenderFillRect(ren, &indicateur);
                    SDL_SetRenderDrawColor(ren, 220, 220, 220, 255);
                    SDL_RenderDrawRect(ren, &indicateur);

                    SDL_Surface *ss = TTF_RenderUTF8_Blended(font_panel, "SELECTIONNE", blanc);
                    SDL_Texture *ts = SDL_CreateTextureFromSurface(ren, ss);
                    int ws, hs;
                    SDL_QueryTexture(ts, NULL, NULL, &ws, &hs);
                    SDL_Rect ds = { positions_x[i] + 110 - ws / 2, 553, ws, hs };
                    SDL_RenderCopy(ren, ts, NULL, &ds);
                    SDL_FreeSurface(ss);
                    SDL_DestroyTexture(ts);
                }
            }

            // retour
            SDL_Surface *sr = TTF_RenderUTF8_Blended(font_panel, "ECHAP pour revenir au menu", blanc);
            SDL_Texture *tr = SDL_CreateTextureFromSurface(ren, sr);
            int wr, hr;
            SDL_QueryTexture(tr, NULL, NULL, &wr, &hr);
            SDL_Rect dr = { 640 - wr / 2, 600, wr, hr };
            SDL_RenderCopy(ren, tr, NULL, &dr);
            SDL_FreeSurface(sr);
            SDL_DestroyTexture(tr);

            // effet glitch  qui bougent
            if (rand() % 20 == 0) {
                int glitch_y = rand() % 720;
                int glitch_h = rand() % 15 + 2;
                SDL_Rect glitch = {0, glitch_y, 1280, glitch_h};
                SDL_SetRenderDrawColor(ren, 100, 100, 100, 30);  // teinte gris
                SDL_RenderFillRect(ren, &glitch);
            }

            SDL_RenderCopy(ren, fond_menu, NULL, NULL);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

        }

        SDL_RenderPresent(ren);
        SDL_Delay(DELAI_MS);
    }

    Mix_FreeChunk(son_clic);   // liberer le son
    Mix_FreeMusic(musique_menu);

    TTF_CloseFont(font_title);
    TTF_CloseFont(font_menu);
    TTF_Quit();

    SDL_DestroyTexture(fond_menu);

    for (int i = 0; i < NB_IMAGES_INTRO; i++) {
        SDL_DestroyTexture(intro[i]);
    }

    IMG_Quit();

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();

    return 0;
}