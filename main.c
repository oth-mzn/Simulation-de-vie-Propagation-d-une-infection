#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL_image.h>

#define LARGEUR 900
#define HAUTEUR 720

#define MAX_HUMAIN 200
#define NB_HUMAIN_DEBUT 70
#define MAX_RESSOURCE 200


typedef struct {
    int x;
    int y;
    int active;

} Herbe;

typedef struct {
    int x;
    int y;

    int pv;
    int pv_max;
    int age;


    int vitesse;
    int robustesse;


    int vivant;

} Individu;


int main(void)
{
     /* 1. Init */

    srand(time(NULL));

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
    );                 // cree la fenetre

    if (win == NULL) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(
        win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (ren == NULL) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        return 1;
    }

    /* 3. Charger police (UNE SEULE FOIS) */

    TTF_Font *font_title = TTF_OpenFont("/home/othmane/Downloads/vt323/VT323-Regular.ttf", 60);
    TTF_Font *font_menu  = TTF_OpenFont("/home/othmane/Downloads/vt323/VT323-Regular.ttf", 40);

    if (font_title == NULL || font_menu == NULL) {
        fprintf(stderr, "TTF_OpenFont: %s\n", TTF_GetError());
        return 1;
    }

    SDL_Color blanc = {255, 255, 255, 255};

    int running = 1;
    int ecran = 0;    /* 0 = menu, 1 = simulation */
    SDL_Event event;


    Herbe ressource[MAX_RESSOURCE];
    Individu humain[MAX_HUMAIN];


    for(int i = 0 ; i < MAX_RESSOURCE ; i++){
        ressource[i].x = rand() %900;          // faire spawn aleatoirement des ressource
        ressource[i].y = rand() %700;
        ressource[i].active = 1;  // peut etre manger , sinon =0
    }

    
    for(int i = 0 ; i < NB_HUMAIN_DEBUT ; i++){

        humain[i].x = rand() %900;
        humain[i].y = rand() %700;

        humain[i].vivant = 1;
        humain[i].age = 1;

        humain[i].pv_max = 10;
        humain[i].robustesse = 1;      // petit  carre
        humain[i].vitesse = 4;

        humain[i].pv = humain[i].pv_max;
    }

    int mouseX = 0;
    int mouseY = 0;

    while (running) {

        SDL_GetMouseState(&mouseX, &mouseY);  // prendre en charge la souris

        /* Events */
        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_QUIT)
                running = 0;

            if (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_ESCAPE)
                running = 0;

            if (event.type == SDL_MOUSEBUTTONDOWN) {
                int x = 120;
                int y = 300;
                int w, h;

                int mouseX = event.button.x;
                int mouseY = event.button.y;

                TTF_SizeUTF8(font_menu, "Jouer", &w, &h);

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h) {
                    ecran = 1;
                }

                TTF_SizeUTF8(font_menu, "Quitter", &w, &h);
                y = 300 + 3 * 70;

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h) {
                    running = 0;
                }
            }
        }

        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);

        if (ecran == 0) {

            // image en fond//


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
                "Jouer",
                "Sauvegarde",
                "Parametre",
                "Quitter"
            };

            for (int i = 0; i < 4; i++) {

                int y = 300 + i * 70;

                SDL_Surface *surf = TTF_RenderUTF8_Blended(font_menu, menu[i], blanc);
                SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);

                int w, h;
                SDL_QueryTexture(tex, NULL, NULL, &w, &h);

                int x = 120;

                 if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h)
                {
                    SDL_FreeSurface(surf);
                    SDL_DestroyTexture(tex);

                    SDL_Color hover = {0, 255, 0, 255};

                    surf = TTF_RenderUTF8_Blended(font_menu, menu[i], hover);    // mettre en couleur vert
                    tex = SDL_CreateTextureFromSurface(ren, surf);
                }

                SDL_Rect dst = {x, y, w, h};
                SDL_RenderCopy(ren, tex, NULL, &dst);

                SDL_FreeSurface(surf);
                SDL_DestroyTexture(tex);
            }
        }

        else if (ecran == 1) {

            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);

            SDL_Rect rect = {0, 0, LARGEUR, HAUTEUR};
            SDL_SetRenderDrawColor(ren, 40, 40, 40, 255);  // carre gris
            SDL_RenderFillRect(ren, &rect);

            SDL_Rect rect_droit = {900, 0, 380, 720};
            SDL_SetRenderDrawColor(ren, 100, 120, 130, 255);  // carre bleu
            SDL_RenderFillRect(ren, &rect_droit);

            for (int i = 0; i < MAX_RESSOURCE; i++) {

                if(ressource[i].active !=0) {
                    SDL_Rect rect_ressource = {ressource[i].x, ressource[i].y, 5, 5};
                    SDL_SetRenderDrawColor(ren, 50, 0, 200, 255);
                    SDL_RenderFillRect(ren, &rect_ressource);
                }
            }

            for (int i = 0; i < MAX_HUMAIN; i++) {

                if(humain[i].vivant != 0 ) {

                    SDL_Rect rect_humain = {humain[i].x, humain[i].y, 10, 10};
                    SDL_SetRenderDrawColor(ren, 240, 220, 180, 255);  // couleur beige
                    SDL_RenderFillRect(ren, &rect_humain);
                }
            }
        }

        SDL_RenderPresent(ren);
    }

    TTF_CloseFont(font_title);
    TTF_CloseFont(font_menu);
    TTF_Quit();

    IMG_Quit();

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();

    return 0;
}