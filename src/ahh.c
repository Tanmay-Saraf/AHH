#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include <SDL3/SDL.h>
#include "Buffer.h"

#define FONT_filepath "fonts/LigaSFMonoNerdFont-Regular.otf"

#define spritesheet_W 512
#define spritesheet_H 512

#define ASCII_LOW_LIMIT 32
#define ASCII_HIGH_LIMIT 128

#define FONT_size 32

#define start_x 10.0f
#define start_y 50.0f

#define sno_scale 0.85

#define todo \
do\
{\
    fprintf(stderr, "%s : %d : %s is not implemented yet \n", __FILE__ , __LINE__ , __func__);\
    abort();\
} while (0)

static void scc(bool res){
    if(!res){
        fprintf(stderr , "SDL ERROR : %s\n" , SDL_GetError());
        exit(1);
    }
}

static void *scp(void *res){
    if(!res){
        fprintf(stderr , "SDL ERROR : %s\n" , SDL_GetError());
        exit(1);
    }
    return res;
}

static float cursor_x = start_x;
static float cursor_y = start_y;

static float camera_y = 0.0f;
static float camera_x = 0.0f;

static unsigned char* read_file(const char *filePath , size_t *file_size){
    FILE *f = fopen(filePath , "rb");
    if(!f){
        fprintf(stderr , "FILE READ ERROR\n");
        return NULL;
    }

    if(fseek(f , 0 , SEEK_END) != 0){
        fprintf(stderr , "FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    long size = ftell(f);
    if(size < 0){
        fprintf(stderr , "FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    if(fseek(f , 0 , SEEK_SET) != 0){
        fprintf(stderr , "FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    unsigned char *file_data = malloc((size_t)size);
    if(!file_data){
        fprintf(stderr , "FILE READ ERROR\n");
        fclose(f);
        return NULL;
    }

    size_t bytes_read = fread(file_data , 1 , (size_t)size , f);
    if(bytes_read != (size_t)size){
        fprintf(stderr , "FILE READ ERROR\n");
        free(file_data);
        fclose(f);
        return NULL;
    }
    *file_size = bytes_read;
    fclose(f);
    return file_data;
}

void render_char(SDL_Renderer *renderer , unsigned char c , SDL_Texture *spritesheet , stbtt_bakedchar *cdata , float *x , float *y , float scale){
    float orig_x = *x;
    float orig_y = *y;
    
    stbtt_aligned_quad q;
    stbtt_GetBakedQuad(cdata , spritesheet_W , spritesheet_H , c - ASCII_LOW_LIMIT , x , y , &q , 1);
    SDL_FRect src = {
        .x = q.s0 * spritesheet_W,
        .y = q.t0 * spritesheet_H,
        .w = (q.s1 - q.s0) * spritesheet_W ,
        .h = (q.t1 - q.t0) * spritesheet_H ,
    };
    SDL_FRect dst = {
        .x = orig_x + (q.x0 - orig_x) * scale,
        .y = orig_y + (q.y0 - orig_y ) * scale,
        .w = (q.x1 - q.x0) *scale,
        .h = (q.y1 - q.y0) *scale,
    };
    *x = orig_x + (*x - orig_x)*scale;
    SDL_RenderTexture(renderer , spritesheet , &src , &dst);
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
            render_char(renderer , c , spritesheet , cdata  , &x, &y , 1.0f);
            
        }
        if(row == buffer->cursor_idx_y && buffer->cursor_idx_x == line->size){
            cursor_x = x;
            cursor_y = y;
        }
    }
}

float get_sno_width(Buffer *buffer , stbtt_bakedchar *cdata , float scale){
    size_t max_line = buffer->size + 1;
    size_t digits = 1;
    while(max_line >= 10){
        max_line /= 10;
        digits++;
    }
    if(digits < 3)digits = 3;
    
    float digit_w = cdata['0'-ASCII_LOW_LIMIT].xadvance * scale;
    float padding = digit_w * 1.5f;
    return (digits * digit_w) + padding;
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

void render_prompt_line(SDL_Renderer *renderer , SDL_Texture *spritesheet , stbtt_bakedchar *cdata , float init_x , float init_y){
    if(prompt.prompt_cursor_idx > prompt.prompt_line.size)prompt.prompt_cursor_idx = prompt.prompt_line.size;
    cursor_y = init_y;
    for(size_t col = 0 ; col < prompt.prompt_line.size ; col++){
        if(col == prompt.prompt_cursor_idx){
            cursor_x = init_x;
        }
        unsigned char c = (unsigned char)prompt.prompt_line.text[col];
        assert(c >= ASCII_LOW_LIMIT && c < ASCII_HIGH_LIMIT);

        render_char(renderer , c , spritesheet , cdata , &init_x , &init_y , 1.0f);
    }
    if(prompt.prompt_cursor_idx == prompt.prompt_line.size){
        cursor_x = init_x;
    }
}

void render_sno(SDL_Renderer *renderer , Buffer *buffer , SDL_Texture *spritesheet , stbtt_bakedchar *cdata , float sno_w , float init_y , float scale){
    char str[32];
    float digit_w = cdata['0'-ASCII_LOW_LIMIT].xadvance * scale;
    float right_padding = digit_w * 0.75f;

    float y_toFixCentering = -(FONT_size * (1.0f - scale))*0.25f;

    for(size_t row = 0 ; row <= buffer->size ; row++){
        int len = snprintf(str , sizeof(str) , "%zu" , row+1);

        float text_w = len * digit_w;
        float x = sno_w - right_padding - text_w;
        float y = init_y + (row * FONT_size) + y_toFixCentering;

        for(int col = 0; col < len ; col++){
            unsigned char c = (unsigned char)str[col];
            assert(c >= ASCII_LOW_LIMIT && c < ASCII_HIGH_LIMIT);
            render_char(renderer , c , spritesheet , cdata , &x , &y , scale);
        }
    }
}

void render_prompt_box(SDL_Renderer *renderer , SDL_Window *window , SDL_Texture *spritesheet , stbtt_bakedchar *cdata){
    int win_w , win_h;
    scc(SDL_GetWindowSize(window , &win_w , &win_h));
    const SDL_FRect prompt_box = {
        .x = 0.0f,
        .y = (float)win_h - 45.0f,
        .w = (float)win_w,
        .h = (float)45.0f,
    };
    SDL_SetRenderDrawColor(renderer , 45 , 45 , 45 , 255);
    SDL_RenderFillRect(renderer , &prompt_box);
    render_prompt_line(renderer , spritesheet , cdata , 10.0f , (float)win_h - 12.0f);
}


void render_sno_box(SDL_Renderer *renderer ,SDL_Texture *spritesheet , stbtt_bakedchar *cdata  , SDL_Window *window , Buffer *buffer){
    int win_w , win_h;
    scc(SDL_GetWindowSize(window , &win_w , &win_h));
    float scale = 0.85f;
    float sno_w = get_sno_width(buffer , cdata , scale);
    const SDL_FRect sno_box = {
        .x = 0.0f,
        .y = 0.0f,
        .w = sno_w,
        .h = (float)win_h,
    };
    SDL_SetRenderDrawColor(renderer , 20 , 20 , 20 , 255);
    SDL_RenderFillRect(renderer , &sno_box);
    SDL_SetRenderDrawColor(renderer, 70, 70, 70, 255);
    const SDL_FRect selected_box = {
        .x = 0.0f,
        .y = (start_y - camera_y) + (buffer->cursor_idx_y * FONT_size) - (FONT_size * 0.78f),
        .w = sno_w,
        .h = (float)FONT_size,
    };
    SDL_RenderFillRect(renderer, &selected_box);
    SDL_RenderLine(renderer, sno_w, 0.0f, sno_w, (float)win_h);
    render_sno(renderer , buffer , spritesheet , cdata , sno_w , start_y-camera_y , scale);
}

static unsigned char * load_font(stbtt_bakedchar *cdata){
    size_t font_file_size;
    unsigned char *font_data = read_file(FONT_filepath , &font_file_size);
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

void open_file_and_load(Buffer *buffer , unsigned char *file_data , size_t *file_size){
    size_t st = 0;
    const char *text = (const char *)file_data;
    for(size_t i = 0 ; i < *file_size ; i++){
        if(text[i] == '\t'){
            if(i > st){
                insertText(i - st , text + st , buffer);
            }
            insert_tab(buffer);
            st = i+1;
        }
        else if(text[i] == '\n'){
            size_t len = i - st;
            if(len > 0 && i > 0 && text[i-1] == '\r')len--;
            insertText(len  , text + st , buffer);
            insert_new_line(buffer);
            st = i+1;
        }
    }
    if(st < *file_size){
        size_t len = *file_size - st;
        if(len > 0 && *file_size > 0 && text[*file_size-1] == '\r')len--;
        insertText(len , text + st , buffer);
    }
    buffer->cursor_idx_x = 0;
    buffer->cursor_idx_y = 0;
}

void save_file(const char *File_path , Buffer *buffer){
    if(!File_path)return ;
    FILE *f = fopen(File_path , "wb");
    if(!f){
        fprintf(stderr , "Failed to save the file");
        return ;
    }

    for(size_t i = 0 ; i < buffer->size ; i++){
        Line *line = &buffer->lines[i];
        if(line->size > 0){
            size_t written = fwrite(line->text , 1 , line->size , f);
            if(written < line->size){
                fprintf(stderr, "File write failed ");
                fclose(f);
                return ;
            }
        }

        if(i + 1 < buffer->size){
            fputc('\n' , f);
        }
    }

    if(fclose(f) != 0){
        fprintf(stderr , "Not able close file after writing");
        return ;
    }
}


void update_camera(SDL_Window *window , float doc_cursor_y , float doc_cursor_x , float sno_w){
    int win_w, win_h;
    SDL_GetWindowSize(window, &win_w, &win_h);
    float bottom_margin = (float)win_h - 60.0f;
    float top_margin = 50.0f;
    if(bottom_margin < top_margin) bottom_margin = top_margin;
    if(doc_cursor_y - camera_y < top_margin){
        camera_y = doc_cursor_y - top_margin;
    }
    if(doc_cursor_y - camera_y > bottom_margin){
        camera_y = doc_cursor_y - bottom_margin;
    }
    if(camera_y < 0.0f){
        camera_y = 0.0f;
    }
    float text_view_w = (float)win_w - sno_w;
    float left_margin = start_x;
    float right_margin = text_view_w - 30.0f;
    if(right_margin < left_margin)right_margin = left_margin;
    if(doc_cursor_x - camera_x < left_margin){
        camera_x = doc_cursor_x - left_margin;
    }
    if(doc_cursor_x - camera_x > right_margin){
        camera_x = doc_cursor_x - right_margin;
    }
    if(camera_x < 0.0f)camera_x = 0.0f;
}

int main(int argc , char **argv)
{
    const char *File_path = NULL;
    if(argc > 1){
        File_path = argv[1];
    }
    scc(SDL_Init(SDL_INIT_VIDEO));

    SDL_Window *window = scp(SDL_CreateWindow("AHH - TEXT EDITOR", 600, 400, SDL_WINDOW_RESIZABLE));
    SDL_Renderer *renderer = scp(SDL_CreateRenderer(window, NULL));

    stbtt_bakedchar cdata[ASCII_HIGH_LIMIT-ASCII_LOW_LIMIT];

    unsigned char *bitmap = load_font(cdata);

    SDL_Texture *spritesheet = load_texture(bitmap , renderer);

    scc(SDL_StartTextInput(window));

    Buffer buffer = {0};

    if(File_path){
        size_t file_size;
        unsigned char *file_data = read_file(File_path , &file_size);
        if(!file_data){
            fprintf(stderr , "Unable to open the file ");
            exit(1);
        }
        open_file_and_load(&buffer , file_data , &file_size);
        free(file_data);
    }

    bool running = true;
    SDL_Event event;
    while(running){
        Uint64 start = SDL_GetTicks();
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_EVENT_QUIT:{
                    running = false;
                }break;
                case SDL_EVENT_KEY_DOWN:{
                    switch(event.key.key){
                        case SDLK_S:{
                            if((event.key.mod & SDL_KMOD_CTRL) && !event.key.repeat){
                                if(File_path){
                                    save_file(File_path , &buffer);
                                }else{
                                    prompt.prompt_mode = true;
                                    prompt.prompt_cursor_idx = 0;
                                    prompt.prompt_line.size = 0;
                                    if(prompt.prompt_line.text)prompt.prompt_line.text[0] = '\0';
                                }
                            }
                        }break;
                        case SDLK_LEFT:{
                            cursor_left(&buffer);
                        }break;
                        case SDLK_RIGHT:{
                            cursor_right(&buffer);
                        }break;
                        case SDLK_BACKSPACE:{
                            backspace(&buffer);
                        }break;
                        case SDLK_DELETE:{
                            delete_text(&buffer);
                        }break;
                        case SDLK_TAB:{
                            if(!prompt.prompt_mode){
                                insert_tab(&buffer);
                            }
                        }break;
                        case SDLK_RETURN:{
                            if(prompt.prompt_mode){
                                if(prompt.prompt_line.size > 0){
                                    File_path = malloc(prompt.prompt_line.size + 1);
                                    memcpy((char *)File_path, prompt.prompt_line.text, prompt.prompt_line.size + 1);
                                    save_file(File_path , &buffer);
                                    prompt.prompt_mode = false;
                                }
                            }else{
                                insert_new_line(&buffer);
                            }
                        }break;
                        case SDLK_UP:{
                            cursor_up(&buffer);
                        }break;
                        case SDLK_DOWN:{
                            cursor_down(&buffer);
                        }break;
                        case SDLK_ESCAPE:{
                            if(prompt.prompt_mode){
                                prompt.prompt_mode = false;
                            }
                        }break;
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
        float sno_w = get_sno_width(&buffer, cdata, 0.85f);
        float doc_cursor_y = start_y + sno_w + (buffer.cursor_idx_y * FONT_size);
        float doc_cursor_x = start_x + (buffer.cursor_idx_x * cdata[0].xadvance);
        update_camera(window , doc_cursor_y , doc_cursor_x , sno_w);
        renderText(renderer , &buffer , spritesheet , cdata  , start_x + sno_w - camera_x , start_y-camera_y);
        if(!prompt.prompt_mode){
            renderCursor(renderer);
        }
        render_sno_box(renderer , spritesheet , cdata , window , &buffer);
        if(prompt.prompt_mode){
            render_prompt_box(renderer , window , spritesheet , cdata);
            renderCursor(renderer);
        }
        scc(SDL_RenderPresent(renderer));
        Uint64 delay = 1000/60 - (SDL_GetTicks() - start);
        if(delay > 0){
            SDL_Delay(delay);
        }
    }

    SDL_DestroyTexture(spritesheet);
    SDL_DestroyRenderer(renderer);
    SDL_StopTextInput(window);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}