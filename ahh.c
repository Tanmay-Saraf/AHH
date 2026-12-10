#include <stdio.h>
#include <stdlib.h>
#include<stdbool.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include <SDL3/SDL.h>

#define FONT_filepath "fonts/LigaSFMonoNerdFont-Regular.otf"

#define spritesheet_W 512
#define spritesheet_H 512

#define ASCII_LOW_LIMIT 32
#define ASCII_HIGH_LIMIT 128

#define FONT_size 32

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

unsigned char* read_file(const char *filePath){
    FILE *f = fopen(filePath , "rb");
    if(!f){
        fprintf(stderr , "FONT FILE READ ERROR\n");
        return NULL;
    }

    if(fseek(f , 0 , SEEK_END) != 0){
        fprintf(stderr , "FONT FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    long size = ftell(f);
    if(size < 0){
        fprintf(stderr , "FONT FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    if(fseek(f , 0 , SEEK_SET) != 0){
        fprintf(stderr , "FONT FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    unsigned char *file_data = malloc((size_t)size);
    if(!file_data){
        fprintf(stderr , "FONT FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    size_t bytes_read = fread(file_data , 1 , (size_t)size , f);
    if(bytes_read != (size_t)size){
        fprintf(stderr , "FONT FILE READ ERROR\n");
        free(file_data);
        fclose(f);
        return NULL;
    }
    fclose(f);
    return file_data;
}

void renderText(SDL_Renderer *renderer , SDL_Texture *spritesheet , stbtt_bakedchar *cdata , char *text ,  float x , float y ){
    for(const char *c = text ; *c ; c++){
        assert(*c >= ASCII_LOW_LIMIT && *c <= ASCII_HIGH_LIMIT);
        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(cdata , spritesheet_W , spritesheet_H , *c - ASCII_LOW_LIMIT , &x , &y , &q , 1);
        SDL_FRect src = {
            .x = q.s0 * spritesheet_W,
            .y = q.t0 * spritesheet_H,
            .w = (q.s1 - q.s0) * spritesheet_W,
            .h = (q.t1 - q.t0) * spritesheet_H,
        };

        SDL_FRect dst = {
            .x = q.x0,
            .y = q.y0,
            .w = (q.x1 - q.x0),
            .h = (q.y1 - q.y0),
        };

        SDL_RenderTexture(renderer , spritesheet , &src , &dst);
    }
}

int main()
{
    scc(SDL_Init(SDL_INIT_VIDEO));

    SDL_Window *window = scp(SDL_CreateWindow("AHH - TEXT EDITOR", 600, 400, SDL_WINDOW_RESIZABLE));
    SDL_Renderer *renderer = scp(SDL_CreateRenderer(window, NULL));

    unsigned char *font_data = read_file(FONT_filepath);
    if(!font_data){
        fprintf(stderr , "FONT FILE READ ERROR\n");
        exit(1);
    }

    int offset = stbtt_GetFontOffsetForIndex(font_data, 0);

    if(offset == -1){
        free(font_data);
        fprintf(stderr , "FONT FILE ERROR\n");
        exit(1);
    }

    unsigned char *bitmap = malloc(spritesheet_W * spritesheet_H);
    if(!bitmap){
        free(font_data);
        fprintf(stderr , "Bitmap alloc error \n");
        exit(1);
    }

    stbtt_bakedchar cdata[ASCII_HIGH_LIMIT-ASCII_LOW_LIMIT];
    int baked = stbtt_BakeFontBitmap(font_data, offset, FONT_size, bitmap, spritesheet_W, spritesheet_H, ASCII_LOW_LIMIT, ASCII_HIGH_LIMIT-ASCII_LOW_LIMIT, cdata);
    free(font_data);

    if(baked <= 0){
        free(bitmap);
        fprintf(stderr, "Sprote sheet proportions are small\n");
        exit(1);
    }

    SDL_Surface *surface = scp(SDL_CreateSurface(spritesheet_W, spritesheet_H , SDL_PIXELFORMAT_RGBA32));
    
    Uint32 *pixels = (Uint32 *)surface->pixels;
    const SDL_PixelFormatDetails *pixel_format_info = SDL_GetPixelFormatDetails(surface->format);
    for(size_t i = 0 ; i < spritesheet_H * spritesheet_W ; i++){
        pixels[i] = SDL_MapRGBA(pixel_format_info , NULL , 255 , 255 , 255 , bitmap[i]);
    }
    free(bitmap);

    SDL_Texture *spritesheet = scp(SDL_CreateTextureFromSurface(renderer , surface));
    
    SDL_DestroySurface(surface);
    
    bool running = true;
    SDL_Event event;
    while(running){
        while(SDL_PollEvent(&event)){
            if(event.type == SDL_EVENT_QUIT){
                running = false;
            }
        }

        scc(SDL_SetRenderDrawColor(renderer , 20 , 20 , 20 , 255));
        scc(SDL_RenderClear(renderer));
        renderText(renderer , spritesheet , cdata , "Hello World" , 50.0f , 100.0f);

        scc(SDL_RenderPresent(renderer));
    }

    SDL_DestroyTexture(spritesheet);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}