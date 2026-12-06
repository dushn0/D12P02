#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>

#define HEIGHT 25
#define WIDTH 80

#define DELTA_SPEED 10
#define MIN_SPEED 10
#define MAX_SPEED 1000
#define START_SPEED 100

int initializeMemory(int*** life, int*** next_life);
int game_initialization(int** data);
void init_game_screen(void);
void output(int** matrix);
int game_speed(int speed_current, int key);
void find_neighbours(int** data, int** next_field);
int count_neighbours(int** data, int row, int column);
int is_alive(int alive, int neighbours);

int read_from_screen(int** data);
int read_file(int file_number, int** life);
int which_file(char** file_name, int file_number);

void free_field(int** field, int n);

int main(void) {
    int** life = NULL;
    int** next_life = NULL;
    int error = 0;
    error = initializeMemory(&life, &next_life);
    if ((error != 0) || (game_initialization(life) == 1)) {
        error = 1;
    }
    init_game_screen();
    int speed = START_SPEED;
    int game_running = 1;
    while ((game_running) && (error == 0)) {
        clear();
        output(life);
        refresh();
        int key = getch();
        if (key == ' ') {
            game_running = 0;
        }
        speed = game_speed(speed, key);
        if (game_running) {
            find_neighbours(life, next_life);
            int** temp = life;
            life = next_life;
            next_life = temp;
        }
        napms(speed);
    }
    endwin();
    if (error != 2) {
        free_field(life, HEIGHT);
        free_field(next_life, HEIGHT);
    }
    return 0;
}

int initializeMemory(int*** life, int*** next_life) {
    int error = 0;
    *life = calloc(HEIGHT, sizeof(int*));
    *next_life = calloc(HEIGHT, sizeof(int*));
    if (*life == NULL || *next_life == NULL) {
        free(*life);
        free(*next_life);
        error = 1;
    }
    for (int i = 0; ((i < HEIGHT) && (error == 0)); i++) {
        (*life)[i] = calloc(WIDTH, sizeof(int));
        (*next_life)[i] = calloc(WIDTH, sizeof(int));
        if ((*life)[i] == NULL || (*next_life)[i] == NULL) {
            free_field(*life, i);
            free_field(*next_life, i);
            error = 2;
        }
    }
    return error;
}

void init_game_screen(void) {
    initscr();
    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_GREEN, COLOR_WHITE);
        init_pair(2, COLOR_RED, COLOR_WHITE);
    }
    cbreak();
    noecho();
    nodelay(stdscr, TRUE);
    curs_set(0);
}

int game_initialization(int** data) {
    int file_number;
    int error = 0;
    printf("Выберите начальную конфигурацию:\n");
    printf("1 - пустое поле\n");
    printf("2 - 3 по углам\n");
    printf("3 - периодическая фигура\n");
    printf("4 - космический корабль\n");
    printf("5 - фигура долгожитель\n");
    printf("0 - ввод с клавиатуры\n");
    printf("Ваш выбор: ");

    if (scanf("%d", &file_number) != 1) {
        printf("n/a\n");
        error = 1;
    }
    if (file_number < 0 || file_number > 5) {
        printf("n/a\n");
        error = 1;
    }
    if ((file_number == 0) && (error == 0)) {
        error = read_from_screen(data);
    } else if (error == 0) {
        error = read_file(file_number, data);
    }
    return error;
}

int read_from_screen(int** data) {
    int life_number;
    int row, column, error = 0;
    printf("Количество живых клеток: ");
    if (scanf("%d", &life_number) != 1) {
        printf("n/a\n");
        error = 1;
    }
    if ((error == 1) || (life_number < 0 || life_number > HEIGHT * WIDTH)) {
        printf("n/a\n");
        error = 1;
    }
    if (error == 0) {
        printf(
            "Введите координаты живых клеток "
            "(строка столбец):\n");
        for (int i = 0; ((i < life_number) && (error == 0)); i++) {
            if (scanf("%d %d", &row, &column) != 2) {
                printf("n/a\n");
                error = 1;
            }
            if ((row < 0 || row >= HEIGHT || column < 0 || column >= WIDTH) && (error == 0)) {
                printf("n/a\n");
                error = 1;
            }
            data[row][column] = 1;
        }
    }
    return error;
}

int which_file(char** file_name, int file_number) {
    int error = 0;
    switch (file_number) {
        case 1:
            *file_name = "./GameInitialization_datasets/case1_emptyfields.txt";
            break;
        case 2:
            *file_name = "./GameInitialization_datasets/case2_outoffield.txt";
            break;
        case 3:
            *file_name = "./GameInitialization_datasets/case3_oscillators.txt";
            break;
        case 4:
            *file_name = "./GameInitialization_datasets/case4_spaceships.txt";
            break;
        case 5:
            *file_name = "./GameInitialization_datasets/case5_methuselahs.txt";
            break;
        default:
            error = 1;
    }
    return error;
}

int read_file(int file_number, int** life) {
    char* file_name = NULL;
    int error = 0;
    if (which_file(&file_name, file_number) != 0) {
        printf("Неизвестный номер файла\n");
        error = 1;
    }
    FILE* file = fopen(file_name, "r");
    if (file == NULL) {
        printf("Не удалось открыть файл: %s\n", file_name);
        error = 1;
    }
    int row;
    int column;
    while (error == 0) {
        int result = fscanf(file, "%d %d", &row, &column);
        if (result == EOF) {
            break;
        } else if (result != 2) {
            printf("Ошибка чтения файла\n");
            fclose(file);
            error = 1;
        } else if (row < 0 || row >= HEIGHT || column < 0 || column >= WIDTH) {
            printf(
                "Ошибка: координаты %d %d "
                "выходят за границы поля\n",
                row, column);
            fclose(file);
            error = 1;
        }
        if (error == 0) {
            life[row][column] = 1;
        }
    }
    fclose(file);
    return error;
}

int game_speed(int speed_current, int key) {
    if (key == 'a' || key == 'A') {
        speed_current -= DELTA_SPEED;
    } else if (key == 'z' || key == 'Z') {
        speed_current += DELTA_SPEED;
    }
    if (speed_current < MIN_SPEED) {
        speed_current = MIN_SPEED;
    }
    if (speed_current > MAX_SPEED) {
        speed_current = MAX_SPEED;
    }
    return speed_current;
}

void find_neighbours(int** data, int** next_field) {
    for (int row = 0; row < HEIGHT; row++) {
        for (int column = 0; column < WIDTH; column++) {
            int neighbours = count_neighbours(data, row, column);
            next_field[row][column] = is_alive(data[row][column], neighbours);
        }
    }
}

int count_neighbours(int** data, int row, int column) {
    int neighbours = 0;
    neighbours += data[row][(column - 1 + WIDTH) % WIDTH];
    neighbours += data[row][(column + 1) % WIDTH];
    neighbours += data[(row - 1 + HEIGHT) % HEIGHT][column];
    neighbours += data[(row + 1) % HEIGHT][column];
    neighbours += data[(row - 1 + HEIGHT) % HEIGHT][(column - 1 + WIDTH) % WIDTH];
    neighbours += data[(row - 1 + HEIGHT) % HEIGHT][(column + 1) % WIDTH];
    neighbours += data[(row + 1) % HEIGHT][(column - 1 + WIDTH) % WIDTH];
    neighbours += data[(row + 1) % HEIGHT][(column + 1) % WIDTH];
    return neighbours;
}

int is_alive(int alive, int neighbours) {
    if (alive == 1 && (neighbours == 2 || neighbours == 3)) {
        alive = 1;
    } else if (alive == 0 && neighbours == 3) {
        alive = 1;
    } else {
        alive = 0;
    }
    return alive;
}

void output(int** matrix) {
    for (int row = 0; row < HEIGHT; row++) {
        for (int column = 0; column < WIDTH; column++) {
            if (matrix[row][column] == 1) {
                attron(COLOR_PAIR(1) | A_BOLD);
                addch('0');
                attroff(COLOR_PAIR(1) | A_BOLD);
            } else {
                attron(COLOR_PAIR(2) | A_BOLD);
                addch('.');
                attroff(COLOR_PAIR(2) | A_BOLD);
            }
            if (column == WIDTH - 1) {
                addch('\n');
            }
        }
    }
}

void free_field(int** field, int n) {
    if (field != NULL) {
        for (int i = 0; i < n; i++) {
            free(field[i]);
        }
        free(field);
    }
}