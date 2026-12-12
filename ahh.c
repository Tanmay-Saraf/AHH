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
#define BUFFER_INIT_CAP 32
#define LINE_INIT_CAP 64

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

typedef struct{
    size_t line_CAP;
    char *text;
    size_t size;
}Line;


typedef struct{
    size_t capacity;
    size_t size;
    Line *lines;
    size_t cursor_idx_x;
    size_t cursor_idx_y;
}Buffer;

// static char buffer[BUFFER_CAP];
// static size_t buffer_size = 0;

static float cursor_x = start_x;
static float cursor_y = start_y;
// static size_t cursor_idx = 0;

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

void renderText(SDL_Renderer *renderer , Buffer *buffer , SDL_Texture *spritesheet , stbtt_bakedchar *cdata ,  float init_x , float init_y){
    for(size_t row = 0 ; row < buffer->size ; row++){
        float x = init_x;
        float y = init_y + (row * FONT_size);
        Line *line = &buffer->lines[row];
        if(row == buffer->cursor_idx_y && buffer->cursor_idx_x  > line->size)buffer->cursor_idx_x = line->size;
        for(size_t col = 0 ; col < line->size ; col++){
            if(row == buffer->cursor_idx_y && col == buffer->cursor_idx_x){
                cursor_x = x;
                cursor_y = y;
            }
            unsigned char c = (unsigned char)line->text[col];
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
        if(row == buffer->cursor_idx_y && buffer->cursor_idx_x == line->size){
            cursor_x = x;
            cursor_y = y;
        }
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


void line_grow(Line *line , size_t needed){
    size_t new_cap = line->line_CAP;
    while(new_cap - line->size < needed){
        if(new_cap == 0){
            new_cap = LINE_INIT_CAP;
        }else{
            new_cap = new_cap*2;
        }
    }
    if(new_cap != line->line_CAP){
        line->text = realloc(line->text , new_cap);
        if(!line->text){
            fprintf(stderr , "line realloc failure");
            exit(1);
        }
        line->line_CAP = new_cap;
    }
}

void buffer_grow(Buffer *buffer){
    if(buffer->size == buffer->capacity){
        if(buffer->capacity == 0){
            buffer->capacity = BUFFER_INIT_CAP;
        }else{
            buffer->capacity = buffer->capacity * 2;
        }
        buffer->lines = realloc(buffer->lines , buffer->capacity * sizeof(Line));
        if(!buffer->lines){
            fprintf(stderr , "Buffer realloc error ");
            exit(1);
        }
    }
}

void insert_new_line(Buffer *buffer){
    buffer_grow(buffer);
    
    if(buffer->size == 0){
        memset(&buffer->lines[0], 0, sizeof(Line)); 
        buffer->size = 1;
    }
    buffer->size++;

    size_t row = buffer->cursor_idx_y;
    size_t col = buffer->cursor_idx_x;

    Line *curr = &buffer->lines[row];
    Line *next = &buffer->lines[row+1];

    memmove(next + 1 , next , (buffer->size - row - 2) * sizeof(Line));
    memset(next , 0 , sizeof(Line));

    size_t text_left = curr->size - col;
    if(text_left > 0){
        line_grow(next , text_left+1);
        memcpy(next ->text, curr->text + col , text_left);
        next->size = text_left;
        *(next->text + next->size) = '\0';
        curr->size = col;
        *(curr->text + curr->size) = '\0';
    }

    buffer->cursor_idx_y++;
    buffer->cursor_idx_x = 0;
}

void insertText(size_t text_size , const char *text , Buffer *buffer){
    if(buffer->size == 0){
        buffer_grow(buffer);
        memset(&buffer->lines[0], 0, sizeof(Line)); 
        buffer->size = 1;
    }
    Line *line = &buffer->lines[buffer->cursor_idx_y];
    line_grow(line , text_size+1);
    memmove(line->text + buffer->cursor_idx_x + text_size , line->text + buffer->cursor_idx_x , line->size - buffer->cursor_idx_x);
    memcpy(line->text + buffer->cursor_idx_x, text , text_size);
    line->size += text_size;
    buffer->cursor_idx_x += text_size;
    *(line->text + line->size) = '\0';
}

void remove_line(Buffer *buffer){
    size_t row = buffer->cursor_idx_y;
    size_t col = buffer->cursor_idx_x;
    if(row > 0 && col == 0){
        Line *curr = &buffer->lines[row];
        Line *prev = &buffer->lines[row-1];
        size_t prev_old_size = prev->size;

        if(curr->size > 0){
            line_grow(prev , curr->size+1);
            memmove(prev->text +  prev->size , curr->text , curr->size);
            prev->size += curr->size;
            *(prev->text + prev->size) = '\0';
        }

        free(curr->text);

        if(row + 1 < buffer->size){
            memmove(curr , &buffer->lines[row+1] , (buffer->size - row - 1)*sizeof(Line));
        }
        buffer->cursor_idx_y = row - 1;
        buffer->cursor_idx_x = prev_old_size;
        buffer->size--;
    }
}

void backspace(Buffer *buffer){
    Line *line = &buffer->lines[buffer->cursor_idx_y];
    if(buffer->cursor_idx_x == 0){
        if(buffer->cursor_idx_y > 0){
            remove_line(buffer);
        }
    }else{
        memmove(line->text + buffer->cursor_idx_x - 1 , line->text + buffer->cursor_idx_x , line->size - buffer->cursor_idx_x);
        buffer->cursor_idx_x--;
        line->size--;
        *(line->text  + line->size) = '\0';
    }
}

void delete(Buffer *buffer){
    Line *line = &buffer->lines[buffer->cursor_idx_y];
    if(buffer->cursor_idx_x  < line->size){
        memmove(line->text + buffer->cursor_idx_x  , line->text + buffer->cursor_idx_x  + 1 , line->size - buffer->cursor_idx_x  - 1);
        line->size--;
        *(line->text + line->size) = '\0';
    }
}

void cursor_up(Buffer *buffer){
    if(buffer->cursor_idx_y > 0){
        buffer->cursor_idx_y--;
        if(buffer->cursor_idx_x > buffer->lines[buffer->cursor_idx_y].size) buffer->cursor_idx_x = buffer->lines[buffer->cursor_idx_y].size;
    }
}

void cursor_down(Buffer *buffer){
    if(buffer->cursor_idx_y < buffer->size - 1){
        buffer->cursor_idx_y++;
        if(buffer->cursor_idx_x > buffer->lines[buffer->cursor_idx_y].size) buffer->cursor_idx_x = buffer->lines[buffer->cursor_idx_y].size;
    }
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

    Buffer buffer = {0};
    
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
                            if(buffer.cursor_idx_x > 0)buffer.cursor_idx_x--;
                        }break;
                        case SDLK_RIGHT:{
                            if(buffer.cursor_idx_x  < buffer.lines[buffer.cursor_idx_y].size)buffer.cursor_idx_x++;
                        }break;
                        case SDLK_BACKSPACE:{
                            backspace(&buffer);
                        }break;
                        case SDLK_DELETE:{
                            delete(&buffer);
                        }break;
                        case SDLK_TAB:{
                            size_t tabSize = 4;
                            const char tab[5] = "    ";
                            insertText(tabSize , tab , &buffer);
                        }break;
                        case SDLK_RETURN:{
                            insert_new_line(&buffer);
                        }break;
                        case SDLK_UP:{
                            cursor_up(&buffer);
                        }break;
                        case SDLK_DOWN:{
                            cursor_down(&buffer);
                        }
                    }
                }break;
                case SDL_EVENT_TEXT_INPUT:{
                    size_t text_size = strlen(event.text.text);
                    insertText(text_size , event.text.text , &buffer);
                }break;
            }
        }

        scc(SDL_SetRenderDrawColor(renderer , 20 , 20 , 20 , 255));
        scc(SDL_RenderClear(renderer));
        renderText(renderer , &buffer , spritesheet , cdata  , start_x , start_y);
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