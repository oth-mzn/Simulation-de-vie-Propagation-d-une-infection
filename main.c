#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>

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

    /* 2. Fenetre + renderer */
    SDL_Window *win = SDL_CreateWindow(
        "Jeu de la vie",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        800, 600,
        0
    );

    SDL_Renderer *ren = SDL_CreateRenderer(
        win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    /* 3. Charger police (UNE SEULE FOIS) */
    TTF_Font *font_title = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 36);
    TTF_Font *font_menu  = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 20);

    if (!font_title || !font_menu) {
        fprintf(stderr, "Erreur font: %s\n", TTF_GetError());
        return 1;
    }

    SDL_Color blanc = {255, 255, 255, 255};

    int running = 1;
    int ecran = 0;   /* 0 = menu, 1 = simulation */
    SDL_Event event;

    while (running) {

        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        /* Events */
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                running = 0;

            if (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_ESCAPE)
                running = 0;

            if (event.type == SDL_MOUSEBUTTONDOWN) {
                int x = 80;
                int y = 150;
                int w, h;

                TTF_SizeUTF8(font_menu, "Jouer", &w, &h);

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h) {
                    ecran = 1;
                }

                TTF_SizeUTF8(font_menu, "Exit", &w, &h);
                y = 150 + 3 * 60;

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h) {
                    running = 0;
                }
            }
        }

        if (ecran == 0) {
            /* Background */
            SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
            SDL_RenderClear(ren);

            /* === RECTANGLE CONTOUR === */
            SDL_Rect rect = {50, 50, 700, 500};

            SDL_SetRenderDrawColor(ren, 0, 255, 0, 255);
            SDL_RenderDrawRect(ren, &rect);

            /* === LIGNE HORIZONTALE === */
            SDL_RenderDrawLine(ren, 50, 120, 750, 120);

            /* === TITRE === */
            SDL_Surface *surf_title = TTF_RenderUTF8_Blended(font_title, "Menu Principal", blanc);
            SDL_Texture *tex_title = SDL_CreateTextureFromSurface(ren, surf_title);

            int tw, th;
            SDL_QueryTexture(tex_title, NULL, NULL, &tw, &th);

            SDL_Rect dst_title = {400 - tw/2, 70, tw, th}; // centré
            SDL_RenderCopy(ren, tex_title, NULL, &dst_title);

            SDL_FreeSurface(surf_title);
            SDL_DestroyTexture(tex_title);

            /* === MENU GAUCHE === */
            const char *menu[] = {
                "Jouer",
                "Sauvegarde",
                "Settings",
                "Exit"
            };

            for (int i = 0; i < 4; i++) {

                SDL_Color color = {255, 255, 255, 255};

                int x = 80;
                int y = 150 + i * 60;

                SDL_Surface *surf = TTF_RenderUTF8_Blended(font_menu, menu[i], blanc);
                SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);

                int w, h;
                SDL_QueryTexture(tex, NULL, NULL, &w, &h);

                if (mouseX >= x && mouseX <= x + w &&
                    mouseY >= y && mouseY <= y + h)
                {
                    SDL_FreeSurface(surf);
                    SDL_DestroyTexture(tex);

                    SDL_Color hover = {0, 255, 0, 255};  // changer la couleur lors du survol

                    surf = TTF_RenderUTF8_Blended(font_menu, menu[i], hover);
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
        }

        SDL_RenderPresent(ren);
    }

    /* Cleanup */
    TTF_CloseFont(font_title);
    TTF_CloseFont(font_menu);
    TTF_Quit();

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();

    return 0;
}
