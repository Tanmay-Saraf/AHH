#ifndef Buffer_h
#define Buffer_h

#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>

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

typedef struct{
    bool prompt_mode;
    Line prompt_line;
    size_t prompt_cursor_idx;
} Prompt;

extern Prompt prompt;

void insert_new_line(Buffer *buffer);
void insertText(size_t text_size , const char *text , Buffer *buffer);
void insert_tab(Buffer *buffer);

void remove_line(Buffer *buffer);
void backspace(Buffer *buffer);
void delete_text(Buffer *buffer);

void cursor_up(Buffer *buffer);
void cursor_down(Buffer *buffer);
void cursor_left(Buffer *buffer);
void cursor_right(Buffer *buffer);

#endif