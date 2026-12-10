#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>

#define todo \
do\
{\
    fprintf(stderr, "%s : %d : %s is not implemented yet \n", __FILE__ , __LINE__ , __func__);\
    abort();\
} while (0)

void scc(bool res){
    if(!res){
        fprintf(stderr , "SDL ERROR : %s\n" , SDL_GetError());
        exit(1);
    }
}

void *scp(void *res){
    if(!res){
        fprintf(stderr , "SDL ERROR : %s\n" , SDL_GetError());
        exit(1);
    }
    return res;
}

int main()
{
    scc(SDL_Init(SDL_INIT_VIDEO));

    SDL_Window *window = scp(SDL_CreateWindow("AHH - TEXT EDITOR", 600, 400, SDL_WINDOW_RESIZABLE));
    SDL_Renderer *renderer = scp(SDL_CreateRenderer(window, NULL));


    bool running = true;
    SDL_Event event;
    while(running){
        while(SDL_PollEvent(&event)){
            if(event.type == SDL_EVENT_QUIT){
                running = false;
            }
        }

        SDL_SetRenderDrawColor(renderer , 20 , 20 , 20 , 255);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}