#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>

#define LARGEUR 900
#define HAUTEUR 720
#define MAX_RESSOURCE 200

#define MAX_HUMAIN 200
#define NB_HUMAIN_DEBUT 70
#define MAX_ZOMBIE 200
#define NB_IMAGES_INTRO 9

int pause = 0;
int DELAI_MS = 30;
float vitesse_simulation = 1.0;
int simulation_finie = 0;
int confirmation_quitter = 0;



typedef struct {
    int x;
    int y;
    int active;
} Herbe;


typedef struct {
    int x;
    int y;

    int dx;
    int dy;
    int active;
} VIRUS;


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
    int taille;
    int experience;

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
    int taille;

    int delai_reproduction;

    int vivant;

    int immortel;

} Zombie;

//============fonction========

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

            zombi[k].vitesse = 2;             // nouveau stats
            zombi[k].robustesse = 1;
            zombi[k].immortel = 1;

            break;
        }
    }
}


void reset_simulation(Individu humain[], Zombie zombi[], Herbe ressource[], VIRUS *virus, int *annee, int *virus_deja_apparut, Uint32 *dernier_temps_virus)
{
    for (int i = 0; i < MAX_HUMAIN; i++) {
        humain[i].vivant = 0;
    }

    for (int i = 0; i < NB_HUMAIN_DEBUT; i++) {
        humain[i].x = rand() % 900;
        humain[i].y = rand() % 700;
        humain[i].dx = rand()%3 - 1;
        humain[i].dy = rand()%3 - 1;
        humain[i].vivant = 1;
        humain[i].age = 1;
        humain[i].delai_reproduction = 0;
        humain[i].taille = rand()%2;

        if (humain[i].taille == 0) {
            humain[i].pv_max = 10;
            humain[i].robustesse = 1;
            humain[i].vitesse = 4;
        } else {
            humain[i].pv_max = 15;
            humain[i].vitesse = 3;
            humain[i].robustesse = 2;
        }
        humain[i].pv = humain[i].pv_max;
    }

    for (int i = 0; i < MAX_ZOMBIE; i++) {
        zombi[i].vivant = 0;
    }

    for (int i = 0; i < MAX_RESSOURCE; i++) {
        ressource[i].x = rand() % 900;
        ressource[i].y = rand() % 700;
        ressource[i].active = 1;
    }

    virus->x = rand() % 900;
    virus->y = rand() % 700;
    virus->dx = rand()%3 - 1;
    virus->dy = rand()%3 - 1;
    virus->active = 0;

    *virus_deja_apparut = 0;
    *dernier_temps_virus = SDL_GetTicks();  // repart le timer du virus
    *annee = 1;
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
        "Jeu de la vie",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720,
        0
    );

    SDL_Renderer *ren = SDL_CreateRenderer(
        win, -1,
        SDL_RENDERER_ACCELERATED
    );

    

    SDL_Texture *fond_menu = IMG_LoadTexture(ren, "image/image_menu_principale.png");
    SDL_Texture *fond = IMG_LoadTexture(ren, "/home/othmane/Downloads/tele.png");   // charger les polices

    Mix_Music *musique_menu = Mix_LoadMUS("BO1_soundtrack/01 - Damned.mp3");   // charger les musiques
    Mix_PlayMusic(musique_menu, -1); 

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
    TTF_Font *font_title = TTF_OpenFont("/usr/share/fonts/truetype/inconsolata/Inconsolata.otf", 130);
    TTF_Font *font_menu = TTF_OpenFont("/usr/share/fonts/truetype/inconsolata/Inconsolata.otf", 80);
    TTF_Font *font_panel = TTF_OpenFont("/usr/share/fonts/truetype/inconsolata/Inconsolata.otf", 22);
    
   

    if (!font_title || !font_menu) {
        fprintf(stderr, "Erreur font: %s\n", TTF_GetError());
        return 1;
    }

    SDL_Color blanc = {255, 255, 255, 255};

    int running = 1;
    int ecran = 0;    /* 0 = menu, 1 = simulation */
    SDL_Event event;

    //=====initalisation des ressources

    Herbe ressource[MAX_RESSOURCE];
    for(int i = 0 ; i < MAX_RESSOURCE ; i++){
        ressource[i].x = rand() %900;          // faire spawn aleatoirement des ressource
        ressource[i].y = rand() %700;
        ressource[i].active = 1;  // peut etre manger , sinon =0
    }

    VIRUS virus;
    virus.x = rand() %900;
    virus.y = rand() %700;

    virus.dx = rand()%3 -1;
    virus.dy = rand()%3 -1;

    virus.active = 0;  // pas de virus
    
    Individu humain[MAX_HUMAIN];
    Zombie zombi[MAX_ZOMBIE];

    for(int i = 0; i< MAX_HUMAIN; i++){
        humain[i].vivant = 0;   // crée une reserve de place a humain, a chaque naissance je pioche.toutes les place sont ini a 0.
    }

    for (int i = 0; i < MAX_ZOMBIE; i++) {
        zombi[i].vivant = 0;          //pareil toutes les place sont init a 0
    }

    for(int i = 0 ; i < NB_HUMAIN_DEBUT ; i++){
       
        humain[i].x = rand() %900;
        humain[i].y = rand() %700;

        humain[i].dx = rand()%3 -1;
        humain[i].dy = rand()%3 -1;
        
        humain[i].vivant = 1;
        humain[i].age = 1;
        humain[i].delai_reproduction = 0;

        humain[i].taille = rand()%2;
     
        if(humain[i].taille == 0) {
            humain[i].pv_max = 10;
            humain[i].robustesse = 1;      // petit  carre
            humain[i].vitesse = 4;
        }
        else{
            humain[i].pv_max = 15;                 // gros carre
            humain[i].vitesse =3;
            humain[i].robustesse = 2;
        }

        humain[i].pv = humain[i].pv_max;
    }

    

    Uint32 dernier_temps_pv = SDL_GetTicks();
Uint32 dernier_temps_age = SDL_GetTicks();
Uint32 dernier_temps_reproduction = SDL_GetTicks();
Uint32 dernier_temps_ressource = SDL_GetTicks();
Uint32 dernier_temps_ressource_spawn = SDL_GetTicks();
Uint32 dernier_temps_annee = SDL_GetTicks();
Uint32 dernier_temps_virus = SDL_GetTicks();

int annee = 1;
int virus_deja_apparut = 0;
int frame_intro = 0;
int avancer_frame = 0;
Uint32 dernier_changement_intro = SDL_GetTicks();
int delai_intro = 3000;

    


    while (running) {

        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        /* Events */
        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_f) {
                    avancer_frame = 1;
                }
            }



        if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_UP) {

            vitesse_simulation *= 2;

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


             if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_SPACE) {
        pause = !pause;
        } 


            if (event.type == SDL_QUIT){
                running = 0;
            }

            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_RETURN && ecran == 1) {
                     ecran = 3;
                    simulation_finie = 1;
                    annee = 1;
                    dernier_temps_pv = SDL_GetTicks();
                    dernier_temps_age = SDL_GetTicks();
                    dernier_temps_reproduction = SDL_GetTicks();
                    dernier_temps_ressource = SDL_GetTicks();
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
                  if (ecran == 2) {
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

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_q) {

                vitesse_simulation = 1;   // remettre les frame comme avant
                DELAI_MS = 30;

                reset_simulation(humain, zombi, ressource, &virus, &annee, &virus_deja_apparut, &dernier_temps_virus);
                ecran = 0; // retour menu
                Mix_PlayMusic(musique_menu, -1); // remettre la music

                confirmation_quitter = 0;  // enlever le message
                pause = 0;   // remettre la simulation en marche
            }
                
            if(ecran == 0) {
                if (event.type == SDL_MOUSEBUTTONDOWN) {
                int x = 120;
                int y = 300;
                int w, h;

                TTF_SizeUTF8(font_menu, "LANCER", &w, &h);
                 x = 640 - w / 2;
                 y = 260;

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h) {
                    ecran = 1;
                    frame_intro = 0;
                    dernier_changement_intro = SDL_GetTicks();
                    simulation_finie = 0;

                    Mix_HaltMusic();                    // arreter la music quand je lance la simulation
                }


                TTF_SizeUTF8(font_menu, "PARAMETRE", &w, &h);
                x = 640 - w / 2;
                y = 260 + 120;

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h) {
                    ecran = 2;
                }


                TTF_SizeUTF8(font_menu, "QUITTER", &w, &h);
                x = 640 - w / 2;
                y = 260 + 2 * 120;

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h) {
                    running = 0;
                }
                
               }
            }
        }

        if (ecran == 0) {


            // image en fond//


            SDL_Rect ecran_noir = {205, 115, 820, 455};
            SDL_SetRenderDrawColor(ren, 130, 130, 130, 255);   // carre noir
            SDL_RenderFillRect(ren, &ecran_noir);

            SDL_RenderClear(ren);
            SDL_Rect dst_fond = {0, 0, 1280, 720};

            SDL_RenderCopy(ren, fond, NULL, NULL);
        

            /* === TITRE === */
            SDL_Surface *surf_title = TTF_RenderUTF8_Blended(font_title, "Menu Principal", blanc);
            SDL_Texture *tex_title = SDL_CreateTextureFromSurface(ren, surf_title);

            int tw, th;
            SDL_QueryTexture(tex_title, NULL, NULL, &tw, &th);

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

                SDL_Color color = {255, 255, 255, 255};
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
                SDL_RenderCopy(ren, fond_menu, NULL, &dst_fond);

                SDL_Rect dst = {x, y, w, h};
                SDL_RenderCopy(ren, tex, NULL, &dst);

                SDL_FreeSurface(surf);
                SDL_DestroyTexture(tex);
            }

        }

        else if (ecran == 1) {    // cinematique

         Uint32 maintenant = SDL_GetTicks();
         // mettre une music de cinematique

            if (maintenant - dernier_changement_intro >= delai_intro) {
            frame_intro++;
            dernier_changement_intro = maintenant;

            if (frame_intro >= NB_IMAGES_INTRO) {
            ecran = 3; // après l'intro, on lance la simulation
            frame_intro = NB_IMAGES_INTRO - 1;
            simulation_finie = 1;
            annee = 1;                                  // on met ca pour que la simulation commence apres la cinematique
            dernier_temps_annee = SDL_GetTicks();
            dernier_temps_pv = SDL_GetTicks();          
            dernier_temps_age = SDL_GetTicks();     
            dernier_temps_reproduction = SDL_GetTicks();
            dernier_temps_ressource = SDL_GetTicks();   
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
        else if (ecran == 3  ) { // simulation


            //===============dessiner l'interface droit=================/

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

            int nb_ressource = 0;

            for (int i = 0; i < MAX_RESSOURCE; i++) {
                if (ressource[i].active) {
                    nb_ressource++;            // compteur de ressources
                }
            }

            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);      
            SDL_RenderClear(ren);

            SDL_Rect rect = {0, 0, LARGEUR, HAUTEUR};
            SDL_SetRenderDrawColor(ren, 40, 40, 40, 255);  // carre gris
            SDL_RenderFillRect(ren, &rect);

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

            // humains
            char texte_humain[50];
            sprintf(texte_humain, "Humains : %d", nb_humains);
            SDL_Color beige = {240, 220, 180, 255};
            SDL_Surface *surf_humain = TTF_RenderUTF8_Blended(font_menu, texte_humain, beige);
            SDL_Texture *tex_humain = SDL_CreateTextureFromSurface(ren, surf_humain);
            SDL_Rect dst_humain = {910, 50, 250, 40};
            SDL_RenderCopy(ren, tex_humain, NULL, &dst_humain);
            SDL_FreeSurface(surf_humain);
            SDL_DestroyTexture(tex_humain);

            // ressources
            char texte_ressource[50];
            sprintf(texte_ressource, "Ressources : %d", nb_ressource);
            SDL_Color bleu = {50, 0, 200, 255};
            SDL_Surface *surf_ressource = TTF_RenderUTF8_Blended(font_menu, texte_ressource, bleu);
            SDL_Texture *tex_ressource = SDL_CreateTextureFromSurface(ren, surf_ressource);
            SDL_Rect dst_ressource = {910, 110, 250, 40};
            SDL_RenderCopy(ren, tex_ressource, NULL, &dst_ressource);
            SDL_FreeSurface(surf_ressource);
            SDL_DestroyTexture(tex_ressource);

            // zombis
            char texte_zombi[50];
            sprintf(texte_zombi, "Zombies : %d", nb_zombi);
            SDL_Color vert = {0, 255, 0, 255};
            SDL_Surface *surf_zombi = TTF_RenderUTF8_Blended(font_menu, texte_zombi, vert);
            SDL_Texture *tex_zombi = SDL_CreateTextureFromSurface(ren, surf_zombi);
            SDL_Rect dst_zombi = {910, 170, 250, 40};
            SDL_RenderCopy(ren, tex_zombi, NULL, &dst_zombi);
            SDL_FreeSurface(surf_zombi);
            SDL_DestroyTexture(tex_zombi);

            // indicateur vitesse
            char texte_etat_vitesse[50];

           sprintf(texte_etat_vitesse, "Vitesse x%f", vitesse_simulation);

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
                    SDL_Rect rect_ressource = {ressource[i].x, ressource[i].y, 5, 5};
                    SDL_SetRenderDrawColor(ren, 50, 0, 200, 255);
                    SDL_RenderFillRect(ren, &rect_ressource);
                }

                // ligne separation simulation / panneau droit
                SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
                SDL_RenderDrawLine(ren, 900, 0, 900, 720);
            }
            
            //==============Gestion timer virus===========
            if (virus_deja_apparut == 0 && SDL_GetTicks() - dernier_temps_virus >= 3000) {  // au bout de 2 sec il apparait
                virus.active = 1;
                virus_deja_apparut = 1;
            }

            if ( pause == 0 || avancer_frame ==1) {


                if (SDL_GetTicks() - dernier_temps_annee >= 15000 / vitesse_simulation) {
                    annee++;
                    dernier_temps_annee = SDL_GetTicks();             // gerer le temp en anné
                }



            // ========déplacement du virus AVANT les collisions
            if(virus.active == 1) {
                if(rand()%2 == 0) {  // utilise rand pour ralentire et etre fluide(eviter tremblement)
                    virus.x += virus.dx;
                    virus.y += virus.dy;
                } 
                
                if (rand() % 50 == 0) {
                    virus.dx = rand()%3 - 1;
                    virus.dy = rand()%3 - 1;
                }      

                if (virus.x < 0) virus.x = 0;
                if (virus.x >= 900) virus.x = 899;    //empecher les virus de deborder de la fenetre grise
                if (virus.y < 0) virus.y = 0;
                if (virus.y >= 720) virus.y = 719;
            }

            // déplacement des zombies AVANT les collisions
            for(int i = 0; i < MAX_ZOMBIE; i++) {
            if(zombi[i].vivant == 1) {

                    int cible = -1;
                    int plus_court = 999999;

                    // chercher l'humain le plus proche
                    for (int j = 0; j < MAX_HUMAIN /2 ; j++) {   // pour chaque humain
                        if (humain[j].vivant) {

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

                    // aller vers lui
                    if (cible != -1 && rand()%100 < 20) {

                        if (humain[cible].x > zombi[i].x)
                            zombi[i].x += zombi[i].vitesse * boost_deplacement;

                        if (humain[cible].x < zombi[i].x)
                            zombi[i].x -= zombi[i].vitesse * boost_deplacement;

                        if (humain[cible].y > zombi[i].y)
                            zombi[i].y += zombi[i].vitesse * boost_deplacement;

                        if (humain[cible].y < zombi[i].y)
                            zombi[i].y -= zombi[i].vitesse * boost_deplacement;
                    }

                    if (zombi[i].x < 0) zombi[i].x = 0;
                    if (zombi[i].x >= 900) zombi[i].x = 899;
                    if (zombi[i].y < 0) zombi[i].y = 0;
                    if (zombi[i].y >= 720) zombi[i].y = 719;
                }
            }
            //==============gestion timer pv(simuler la faim=========)
            if (SDL_GetTicks() - dernier_temps_pv >= 15000 / vitesse_simulation) {
                for (int i = 0; i < MAX_HUMAIN; i++) {
                    if (humain[i].vivant) {
                        humain[i].pv -= 1; //tt les 10 sec il perd -1pv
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
            if (SDL_GetTicks() - dernier_temps_ressource_spawn >= 15000 / vitesse_simulation) {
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

                    if(rand()%4 == 0) {
                    humain[i].x += humain[i].dx * humain[i].vitesse * boost_deplacement;
                    humain[i].y += humain[i].dy * humain[i].vitesse * boost_deplacement;
}
                    if (rand() % 30 == 0) {
                        humain[i].dx = rand()%3 - 1;
                        humain[i].dy = rand()%3 - 1;
                    }      

                    if (humain[i].x < 0) humain[i].x = 0;
                    if (humain[i].x >= 900) humain[i].x = 899;
                    if (humain[i].y < 0) humain[i].y = 0;
                    if (humain[i].y >= 720) humain[i].y = 719;

                    if (humain[i].pv <= 0) {
                        humain[i].vivant = 0;
                    }

                    if (humain[i].vivant == 0) {
                        continue;
                    }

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

                            virus.active = 0;
                            transformer_en_zombi(humain, zombi, i);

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

                                if(humain[i].robustesse > zombi[l].robustesse && humain[i].age > 3) {
                                    zombi[l].vivant = 0; 
                                    humain[i].robustesse--;
                                }
                                else {
                                     transformer_en_zombi(humain, zombi, i);  // infecte uniquement si l'humain est faible   
                                }

                                break;
                            }
                        }
                    }

                    if (humain[i].vivant == 0) {
                        continue; // l'humain vient d'être transformé donc stop
                    }

                    // reproduction humain + humain seulement après les contaminations
                    if (humain[i].age > 5 && humain[i].delai_reproduction == 0){
                                    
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

                        SDL_Rect rect_humain = {humain[i].x, humain[i].y, a, b};
                        SDL_SetRenderDrawColor(ren, 240, 220, 180, 255);  // couleur beige
                        SDL_RenderFillRect(ren, &rect_humain);
                        }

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

            // dessin zombies
            for(int i = 0; i < MAX_ZOMBIE; i++) {
                if(zombi[i].vivant == 1) {       // si il y a une zombi dans le tableau, j'en dessine un a l'ecran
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
        else if (ecran == 2) {

    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
}

        SDL_RenderPresent(ren);
        SDL_Delay(DELAI_MS);
    }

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