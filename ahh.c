#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include <SDL3/SDL.h>

#define FONT_filepath "fonts/LigaSFMonoNerdFont-Regular.otf"

#define spritesheet_W 512
#define spritesheet_H 512

#define ASCII_LOW_LIMIT 32
#define ASCII_HIGH_LIMIT 128

#define FONT_size 32

#define start_x 30.0f
#define start_y 50.0f

#define BUFFER_CAP 1024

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

static char buffer[BUFFER_CAP];
static size_t buffer_size = 0;

static float cursor_x = start_x;
static float cursor_y = start_y;
static size_t cursor_idx = 0;

static unsigned char* read_file(const char *filePath){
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
    if(cursor_idx > buffer_size)cursor_idx = buffer_size;
    for(size_t i = 0 ; i < buffer_size ; i++){
        if(i == cursor_idx){
            cursor_x = x;
            cursor_y = y;
        }
        unsigned char c = (unsigned char)text[i];
        assert(c >= ASCII_LOW_LIMIT && c < ASCII_HIGH_LIMIT);
        
        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(cdata , spritesheet_W , spritesheet_H , c - ASCII_LOW_LIMIT , &x , &y , &q , 1);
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
    if(cursor_idx == buffer_size){
        cursor_x = x;
        cursor_y = y;
    }
}

void renderCursor(SDL_Renderer *renderer){
    scc(SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255)); 
    const SDL_FRect coords = {
        .x = cursor_x,
        .y = cursor_y  - (FONT_size * 0.78f),
        .w = 2.0f,
        .h = (float)FONT_size,
    };
    scc(SDL_RenderFillRect(renderer , &coords));
}

static unsigned char * load_font(stbtt_bakedchar *cdata){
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

    int baked = stbtt_BakeFontBitmap(font_data, offset, FONT_size, bitmap, spritesheet_W, spritesheet_H, ASCII_LOW_LIMIT, ASCII_HIGH_LIMIT-ASCII_LOW_LIMIT, cdata);
    free(font_data);

    if(baked <= 0){
        free(bitmap);
        fprintf(stderr, "Sprote sheet proportions are small\n");
        exit(1);
    }

    return bitmap;
}


static SDL_Texture * load_texture(unsigned char *bitmap , SDL_Renderer *renderer){
    SDL_Surface *surface = scp(SDL_CreateSurface(spritesheet_W, spritesheet_H , SDL_PIXELFORMAT_RGBA32));
    
    Uint32 *pixels = (Uint32 *)surface->pixels;
    const SDL_PixelFormatDetails *pixel_format_info = SDL_GetPixelFormatDetails(surface->format);
    for(size_t i = 0 ; i < spritesheet_H * spritesheet_W ; i++){
        pixels[i] = SDL_MapRGBA(pixel_format_info , NULL , 255 , 255 , 255 , bitmap[i]);
    }
    free(bitmap);

    SDL_Texture *spritesheet = scp(SDL_CreateTextureFromSurface(renderer , surface));
    
    SDL_DestroySurface(surface);
    return spritesheet;
}

void insertText(size_t text_size , const char *text){
    const size_t free_space = BUFFER_CAP - 1 - buffer_size;
    if(text_size > free_space){
        text_size = free_space;
    }
    memmove(buffer + cursor_idx + text_size , buffer + cursor_idx , buffer_size - cursor_idx);
    memcpy(buffer + cursor_idx, text , text_size);
    buffer_size += text_size;
    cursor_idx += text_size;
    *(buffer + buffer_size) = '\0';
}

int main()
{
    scc(SDL_Init(SDL_INIT_VIDEO));

    SDL_Window *window = scp(SDL_CreateWindow("AHH - TEXT EDITOR", 600, 400, SDL_WINDOW_RESIZABLE));
    SDL_Renderer *renderer = scp(SDL_CreateRenderer(window, NULL));

    stbtt_bakedchar cdata[ASCII_HIGH_LIMIT-ASCII_LOW_LIMIT];

    unsigned char *bitmap = load_font(cdata);

    SDL_Texture *spritesheet = load_texture(bitmap , renderer);

    scc(SDL_StartTextInput(window));
    
    bool running = true;
    SDL_Event event;
    while(running){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_EVENT_QUIT:{
                    running = false;
                }break;
                case SDL_EVENT_KEY_DOWN:{
                    switch(event.key.key){
                        case SDLK_LEFT:{
                            if(cursor_idx > 0)cursor_idx--;
                        }break;
                        case SDLK_RIGHT:{
                            if(cursor_idx < buffer_size)cursor_idx++;
                        }break;
                        case SDLK_BACKSPACE:{
                            if(cursor_idx > 0){
                                memmove(buffer + cursor_idx - 1 , buffer + cursor_idx , buffer_size - cursor_idx);
                                cursor_idx--;
                                buffer_size--;
                                *(buffer + buffer_size) = '\0';
                            }
                        }break;
                        case SDLK_DELETE:{
                            if(cursor_idx < buffer_size){
                                memmove(buffer + cursor_idx , buffer + cursor_idx + 1 , buffer_size - cursor_idx - 1);
                                buffer_size--;
                                *(buffer + buffer_size) = '\0';
                            }
                        }break;
                        case SDLK_TAB:{
                            size_t tabSize = 4;
                            const char tab[5] = "    ";
                            insertText(tabSize , tab);
                        }
                    }
                }break;
                case SDL_EVENT_TEXT_INPUT:{
                    size_t text_size = strlen(event.text.text);
                    insertText(text_size , event.text.text);
                }break;
            }
        }

        scc(SDL_SetRenderDrawColor(renderer , 20 , 20 , 20 , 255));
        scc(SDL_RenderClear(renderer));
        renderText(renderer , spritesheet , cdata , buffer , start_x , start_y);
        renderCursor(renderer);
        scc(SDL_RenderPresent(renderer));
    }

    SDL_DestroyTexture(spritesheet);
    SDL_DestroyRenderer(renderer);
    SDL_StopTextInput(window);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}