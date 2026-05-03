#include <ncurses.h>
#include <locale.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

const char *PIPE_VERT  = "│";
const char *PIPE_HORZ  = "─";
const char *PIPE_CORNER[4] = {"┌", "┐", "└", "┘"};
const char *PIPE_T[4] = {"├", "┤", "┬", "┴"};
const char *PIPE_CROSS = "┼";

typedef struct {
    int x;
    int y;
} Vector2;

typedef struct {
    int x;
    int y;
    Vector2 direction;
    int color;  // pipe's current color index
    int length;
} Pipe;

const Vector2 UP    = {  0, -1 };
const Vector2 DOWN  = {  0,  1 };
const Vector2 LEFT  = { -1,  0 };
const Vector2 RIGHT = {  1,  0 };
const Vector2 DIRS[4] = {UP, DOWN, LEFT, RIGHT};

#define NUM_COLORS 4
const short COLOR_LIST[NUM_COLORS] = {
    COLOR_CYAN,
    COLOR_YELLOW,
    COLOR_MAGENTA,
    COLOR_GREEN
};

// Determine the correct corner character based on previous and new direction
const char *CornerFor(Vector2 from, Vector2 to) {
    if (from.y == -1 && to.x == 1) return "┌";
    if (from.x == -1 && to.y == 1) return "┌";

    if (from.y == -1 && to.x == -1) return "┐";
    if (from.x == 1 && to.y == 1)  return "┐";

    if (from.y == 1 && to.x == 1)  return "└";
    if (from.x == -1 && to.y == -1) return "└";

    if (from.y == 1 && to.x == -1) return "┘";
    if (from.x == 1 && to.y == -1) return "┘";

    return PIPE_CROSS;
}

// Move the pipe, wrap at edges, change color on wrapping
void Move(Pipe *pipe, Vector2 direction, int rows, int cols) {
    bool wrapped = false;

    if (direction.x != 0) {
        pipe->x += direction.x;
        if (pipe->x > cols) { pipe->x = 0; wrapped = true; }
        else if (pipe->x < 0) { pipe->x = cols; wrapped = true; }
    }

    if (direction.y != 0) {
        pipe->y += direction.y;
        if (pipe->y > rows) { pipe->y = 0; wrapped = true; }
        else if (pipe->y < 0) { pipe->y = rows; wrapped = true; }
    }

    // Only change color when wrapping
    if (wrapped) {
        pipe->color = (pipe->color + 1) % NUM_COLORS;
    }

    attron(COLOR_PAIR(pipe->color + 1));
    mvprintw(pipe->y, pipe->x, direction.x != 0 ? PIPE_HORZ : PIPE_VERT);
    attroff(COLOR_PAIR(pipe->color + 1));

    pipe->length++;
}

// Turn the pipe perpendicular to its current direction (no color change here)
void Turn(Pipe *pipe) {
    if (pipe->direction.x != 0) {
        pipe->direction = (rand() % 2) ? UP : DOWN;
    } else {
        pipe->direction = (rand() % 2) ? LEFT : RIGHT;
    }
}

int main(void) {
    srand(time(NULL));
    setlocale(LC_ALL, "");
    initscr();
    start_color();
    use_default_colors();
    noecho();
    curs_set(0);
    nodelay(stdscr, TRUE);

    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    rows--; cols--;

    // Initialize color pairs
    for (int i = 0; i < NUM_COLORS; i++) {
        init_pair(i + 1, COLOR_LIST[i], -1);
    }

    const int maxLength = 2000;

    Pipe pipe = { rand() % cols, rand() % rows, DIRS[rand() % 4], rand() % NUM_COLORS, 0 };

    int justTurned = 0;
    int turnCooldown = 2;

    while (1) {
        int ch = getch();
        if (ch != ERR) break;

        int action = rand() % 5;

        if (action != 0 || justTurned < turnCooldown) {
            Move(&pipe, pipe.direction, rows, cols);
            justTurned++;
        } else {
            Vector2 prev = pipe.direction;
            Turn(&pipe);

            const char *corner = CornerFor(prev, pipe.direction);
            attron(COLOR_PAIR(pipe.color + 1));
            mvprintw(pipe.y, pipe.x, corner);
            attroff(COLOR_PAIR(pipe.color + 1));

            justTurned = 0;
        }

        if(pipe.length > maxLength) {
            clear();
            pipe.length = 0;
        }
        refresh();
        napms(20);
    }

    endwin();
    return 0;
}
