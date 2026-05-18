#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL_image.h>

#define LARGEUR 900
#define HAUTEUR 720

int main(void)
{      
     /* 1. Init */
    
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

    SDL_Renderer *ren = SDL_CreateRenderer(
        win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    ); 

    /* 3. Charger police (UNE SEULE FOIS) */

    TTF_Font *font_title = TTF_OpenFont("/home/othmane/Downloads/vt323/VT323-Regular.ttf", 60);
    TTF_Font *font_menu  = TTF_OpenFont("/home/othmane/Downloads/vt323/VT323-Regular.ttf", 40);
   
    SDL_Color blanc = {255, 255, 255, 255};

    int running = 1;
    int ecran = 0;    /* 0 = menu, 1 = simulation */
    SDL_Event event;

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

                SDL_Color color = {255, 255, 255, 255};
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