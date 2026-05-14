#include "engine.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>

void init_engine(Engine *engine) {
    memset(engine->f_buffer, 0, sizeof(engine->f_buffer));
    memset(engine->b_buffer, 0, sizeof(engine->b_buffer));
    memset(engine->quick_buffer, 0, sizeof(engine->quick_buffer));

    engine->read_buffer = engine->f_buffer;
    engine->write_buffer = engine->b_buffer;
}

void render_engine(Engine *engine) {
    for (int y = 0; y < BUFFER_HEIGHT; y++) {
        for (int x = 0; x < BUFFER_WIDTH; x++) {
            int i = x + y * BUFFER_WIDTH;

            printf("%s", engine->read_buffer[i] ? "██" : "  ");
        }

        printf("\n");
    }
}

void update_engine(Engine *engine) {
    for(int x = 0; x < BUFFER_WIDTH; x++) {
        for(int y = 0; y < BUFFER_HEIGHT; y++) {
            int n = 0;

            int i = x + y * BUFFER_WIDTH;

            n += (engine->read_buffer[((x + BUFFER_WIDTH - 1) % BUFFER_WIDTH) +  ((y + BUFFER_HEIGHT - 1) % BUFFER_HEIGHT) * BUFFER_WIDTH] == HEAD)? 1: 0;
            n += (engine->read_buffer[x +  ((y + BUFFER_HEIGHT - 1) % BUFFER_HEIGHT) * BUFFER_WIDTH] == HEAD)? 1: 0;
            n += (engine->read_buffer[((x + BUFFER_WIDTH + 1) % BUFFER_WIDTH) +  ((y + BUFFER_HEIGHT - 1) % BUFFER_HEIGHT) * BUFFER_WIDTH] == HEAD)? 1: 0;

            n += (engine->read_buffer[((x + BUFFER_WIDTH - 1) % BUFFER_WIDTH) +  y * BUFFER_WIDTH] == HEAD)? 1: 0;
            n += (engine->read_buffer[((x + BUFFER_WIDTH + 1) % BUFFER_WIDTH) +  y * BUFFER_WIDTH] == HEAD)? 1: 0;

            n += (engine->read_buffer[((x + BUFFER_WIDTH - 1) % BUFFER_WIDTH) +  ((y + BUFFER_HEIGHT + 1) % BUFFER_HEIGHT) * BUFFER_WIDTH] == HEAD)? 1: 0;
            n += (engine->read_buffer[x + ((y + BUFFER_HEIGHT + 1) % BUFFER_HEIGHT) * BUFFER_WIDTH] == HEAD)? 1: 0;
            n += (engine->read_buffer[((x + BUFFER_WIDTH + 1) % BUFFER_WIDTH) +  ((y + BUFFER_HEIGHT + 1) % BUFFER_HEIGHT) * BUFFER_WIDTH] == HEAD)? 1: 0;

            if(engine->read_buffer[i] == EMPTY) {
                engine->write_buffer[i] = EMPTY;
            }else if(engine->read_buffer[i] == HEAD){
                engine->write_buffer[i] = TAIL;
            }else if(engine->read_buffer[i] == TAIL){
                engine->write_buffer[i] = WIRE;
            }else if(engine->read_buffer[i] == WIRE) {
                if(n == 1 || n == 2) {
                    engine->write_buffer[i] = HEAD;
                }else {
                    engine->write_buffer[i] = WIRE;
                }
            }
        }
    }
}

void swap_engine(Engine *engine) {
    uint8_t *temp = engine->read_buffer;
    
    engine->read_buffer = engine->write_buffer;
    engine->write_buffer = temp;
}

void export_buffer(Engine *engine, const char *file_name) {
    FILE *file = fopen(file_name, "w");

    if(!file) {
        return;
    }

    fprintf(file, "x = %d, y = %d, rule = WireWorld\n", BUFFER_WIDTH, BUFFER_HEIGHT);

    for(int y = 0; y < BUFFER_HEIGHT; y++) {
        int count = 0;
        int current = -1;

        for(int x = 0; x < BUFFER_WIDTH; x++) {
            int cell = engine->read_buffer[x + y * BUFFER_WIDTH];

            if(cell == current) {
                count++;
            }else {
                if(current != -1) {
                    if(count > 1) {
                        fprintf(file, "%d", count);
                    }

                    switch(current) {
                        case 0: fprintf(file, "b"); break;
                        case 1: fprintf(file, "A"); break;
                        case 2: fprintf(file, "B"); break;
                        case 3: fprintf(file, "C"); break;
                        default: fprintf(file, "b"); break;
                    }
                }

                current = cell;
                count = 1;
            }
        }

        if(current != -1) {
            if (count > 1) {
                fprintf(file, "%d", count);
            }

            switch(current) {
                case 0: fprintf(file, "b"); break;
                case 1: fprintf(file, "A"); break;
                case 2: fprintf(file, "B"); break;
                case 3: fprintf(file, "C"); break;
                default: fprintf(file, "b"); break;
            }

            if(y < BUFFER_HEIGHT - 1 ) {
                fprintf(file, "$\n");
            }else {
                fprintf(file, "!\n");
            }
        }
    }

    fclose(file);
}

void import_buffer(Engine *engine, const char *file_name) {
    FILE *file = fopen(file_name, "r");

    if(!file) {
        return;
    }

    char line[512];
    int x = 0;
    int y = 0;
    int count = 0;

    while(fgets(line, sizeof(line), file)) {
        if(line[0] == 'x' || line[0] == '#') {
            continue;
        }

        for(int i = 0; line[i] != '\0'; i++) {
            char c = line[i];

            if(isdigit(c)) {
                count = count * 10 + (c - '0');
            }else if(isalpha(c) || c == '.') {
                if(count == 0) {
                    count = 1;
                }

                int current = 0;

                switch(c) {
                    case 'A': case 'a': current = 1; break;
                    case 'B': current = 2; break;
                    case 'C': case 'c': current = 3; break;
                    case 'b': case '.': current = 0; break;
                    case 'o': current = 1; break;
                    default: current = 0; break;
                }

                for(int j = 0; j < count; j++) {
                    if(x < BUFFER_WIDTH && y < BUFFER_HEIGHT) {
                        engine->read_buffer[x + y * BUFFER_WIDTH] = current;
                    }

                    x++;
                }

                count = 0;
            }else if(c == '$') {
                if(count == 0) {
                    count = 1;
                }

                y += count;
                x = 0;
                count = 0;
            }else if(c == '!') {
                fclose(file);
                return;
            }
        }
    }

    fclose(file);
}