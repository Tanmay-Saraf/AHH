#include "Buffer.h"
#include <stdlib.h>
#include <string.h>

#define BUFFER_CAP 1024
#define BUFFER_INIT_CAP 32
#define LINE_INIT_CAP 64

Prompt prompt = {0};

// helpers to initialize

static void line_grow(Line *line , size_t needed){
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

static void buffer_grow(Buffer *buffer){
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

// add text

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
    if(prompt.prompt_mode){
        line_grow(&prompt.prompt_line , text_size+1);
        if (prompt.prompt_cursor_idx > prompt.prompt_line.size) prompt.prompt_cursor_idx = prompt.prompt_line.size;
        memmove(prompt.prompt_line.text + prompt.prompt_cursor_idx + text_size , prompt.prompt_line.text + prompt.prompt_cursor_idx , prompt.prompt_line.size - prompt.prompt_cursor_idx);
        memcpy(prompt.prompt_line.text + prompt.prompt_cursor_idx , text , text_size);
        prompt.prompt_line.size += text_size;
        prompt.prompt_cursor_idx += text_size;
        *(prompt.prompt_line.text + prompt.prompt_line.size) = '\0';
    }else{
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
}

void insert_tab(Buffer *buffer){
    size_t tabSize = 4;
    const char tab[5] = "    ";
    insertText(tabSize , tab , buffer);
}

// line and text removal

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
    if(!prompt.prompt_mode && buffer->size == 0)return ;
    size_t *common_idx_x = NULL;
    Line *line = NULL;
    if(prompt.prompt_mode){
        common_idx_x = &prompt.prompt_cursor_idx;
        line = &prompt.prompt_line;
    }else{
        common_idx_x = &buffer->cursor_idx_x;
        line = &buffer->lines[buffer->cursor_idx_y];
    }
    if(*common_idx_x == 0){
        if(prompt.prompt_mode){
            return ;
        }
        if(buffer->cursor_idx_y > 0){
            remove_line(buffer);
        }
    }else{
        memmove(line->text + *common_idx_x - 1 , line->text + *common_idx_x , line->size - *common_idx_x);
        (*common_idx_x)--;
        line->size--;
        *(line->text  + line->size) = '\0';
    }
}

void delete_text(Buffer *buffer){
    if(!prompt.prompt_mode && buffer->size == 0)return ;
    size_t *common_idx_x = NULL;
    Line *line = NULL;
    if(prompt.prompt_mode){
        common_idx_x = &prompt.prompt_cursor_idx;
        line = &prompt.prompt_line;
    }else{
        common_idx_x = &buffer->cursor_idx_x;
        line = &buffer->lines[buffer->cursor_idx_y];
    }
    if(*common_idx_x  < line->size){
        memmove(line->text + *common_idx_x  , line->text + *common_idx_x  + 1 , line->size - *common_idx_x  - 1);
        line->size--;
        *(line->text + line->size) = '\0';
    }
}

// cursor movements 

void cursor_up(Buffer *buffer){
    if(prompt.prompt_mode)return;
    if(buffer->cursor_idx_y > 0){
        buffer->cursor_idx_y--;
        if(buffer->cursor_idx_x > buffer->lines[buffer->cursor_idx_y].size) buffer->cursor_idx_x = buffer->lines[buffer->cursor_idx_y].size;
    }else if(buffer->cursor_idx_y == 0 && buffer->cursor_idx_x > 0){
        buffer->cursor_idx_x--;
    }
}

void cursor_down(Buffer *buffer){
    if(prompt.prompt_mode)return ;
    if(buffer->size == 0)return ;
    if(buffer->cursor_idx_y < buffer->size - 1){
        buffer->cursor_idx_y++;
        if(buffer->cursor_idx_x > buffer->lines[buffer->cursor_idx_y].size) buffer->cursor_idx_x = buffer->lines[buffer->cursor_idx_y].size;
    }else if(buffer->cursor_idx_y == buffer->size -1 && buffer->cursor_idx_x < buffer->lines[buffer->cursor_idx_y].size){
        buffer->cursor_idx_x++;
    }
}

void cursor_left(Buffer *buffer){
    if(prompt.prompt_mode){
        if(prompt.prompt_cursor_idx > 0){
            prompt.prompt_cursor_idx--;
        }
        return ;
    }
    if(buffer->cursor_idx_x > 0){
        buffer->cursor_idx_x--;
    }else if(buffer->cursor_idx_x == 0 && buffer->cursor_idx_y > 0){
        buffer->cursor_idx_y--;
        buffer->cursor_idx_x = buffer->lines[buffer->cursor_idx_y].size;
    }
}

void cursor_right(Buffer *buffer){
     if (prompt.prompt_mode) {
        if (prompt.prompt_cursor_idx < prompt.prompt_line.size) {
            prompt.prompt_cursor_idx++;
        }
        return;
    }
    if(buffer->size == 0)return ;
    Line *line = &buffer->lines[buffer->cursor_idx_y];
    if(buffer->cursor_idx_x  < line->size){
        buffer->cursor_idx_x++;
    }else if(buffer->cursor_idx_x == line->size && buffer->cursor_idx_y < buffer->size - 1){
        buffer->cursor_idx_y++;
        buffer->cursor_idx_x = 0;
    }
}