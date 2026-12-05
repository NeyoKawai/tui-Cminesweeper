#include "ui.h"
#include <curses.h>
#include <locale.h>

void init_ui(void) {
  setlocale(LC_ALL, "");
  initscr();
  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);

  if (has_colors()) {
    start_color();
    use_default_colors();

    init_pair(1, COLOR_CYAN, COLOR_BLUE); // Closed cell
    init_pair(2, COLOR_RED, -1);          // Mine
    init_pair(3, COLOR_CYAN, -1);         // 1
    init_pair(4, COLOR_GREEN, -1);        // 2
    init_pair(5, COLOR_YELLOW, -1);       // 3
    init_pair(6, COLOR_MAGENTA, -1);      // 4+
    init_pair(7, COLOR_RED, COLOR_BLUE);  // Flag on closed cell
    init_pair(8, COLOR_WHITE, -1);        // Header / border / empty
    init_pair(9, COLOR_BLACK, -1);        // Revealed empty dot (dim/dark)
  }
}

void shutdown_ui(void) { endwin(); }

void draw_board(Cell board[HEIGHT][WIDTH], Game *game) {
  erase();

  int cell_w = 3;
  int board_w = WIDTH * cell_w;
  int start_y = (LINES - (HEIGHT + 2)) / 2;
  int start_x = (COLS - (board_w + 2)) / 2;

  if (LINES < HEIGHT + 7 || COLS < board_w + 6) {
    mvprintw(0, 0, "Terminal too small! Need at least %dx%d", board_w + 6,
             HEIGHT + 7);
    refresh();
    return;
  }

  attron(COLOR_PAIR(8) | A_BOLD);
  mvprintw(start_y - 2, start_x, "MINESWEEPER");
  attroff(A_BOLD);
  mvprintw(start_y - 1, start_x, "Flags: %d / %d", game->flags_placed, MINES);
  attroff(COLOR_PAIR(8));

  // Рамка поля
  attron(COLOR_PAIR(8));
  mvaddch(start_y, start_x, ACS_ULCORNER);
  mvaddch(start_y, start_x + board_w + 1, ACS_URCORNER);
  mvaddch(start_y + HEIGHT + 1, start_x, ACS_LLCORNER);
  mvaddch(start_y + HEIGHT + 1, start_x + board_w + 1, ACS_LRCORNER);

  for (int x = 0; x < board_w; x++) {
    mvaddch(start_y, start_x + 1 + x, ACS_HLINE);
    mvaddch(start_y + HEIGHT + 1, start_x + 1 + x, ACS_HLINE);
  }
  for (int y = 0; y < HEIGHT; y++) {
    mvaddch(start_y + 1 + y, start_x, ACS_VLINE);
    mvaddch(start_y + 1 + y, start_x + board_w + 1, ACS_VLINE);
  }
  attroff(COLOR_PAIR(8));

  for (int y = 0; y < HEIGHT; y++) {
    for (int x = 0; x < WIDTH; x++) {
      Cell *cell = &board[y][x];
      int screen_y = start_y + 1 + y;
      int screen_x = start_x + 1 + x * cell_w;
      bool selected = (x == game->cursor_x && y == game->cursor_y);

      int pair = 8;
      int extra_attr = 0;
      const char *glyph = " . ";

      if (cell->flagged && !cell->revealed) {
        pair = 7;
        extra_attr = A_BOLD;
        glyph = " ⚑ "; // или " ⚑ " при ncursesw + UTF-8
      } else if (!cell->revealed) {
        pair = 1;
        extra_attr = A_BOLD;
        glyph = " ■ ";
      } else if (cell->has_mine) {
        pair = 2;
        extra_attr = A_BOLD;
        glyph = " ✹ "; // или " ✹ " при ncursesw + UTF-8
      } else if (cell->adjacent_mines == 0) {
        pair = 9;
        extra_attr = A_DIM;
        glyph = " · ";
      } else {
        extra_attr = A_BOLD;
        if (cell->adjacent_mines == 1)
          pair = 3;
        else if (cell->adjacent_mines == 2)
          pair = 4;
        else if (cell->adjacent_mines == 3)
          pair = 5;
        else
          pair = 6;
      }

      if (selected) {
        extra_attr |= A_REVERSE;
      }

      attron(COLOR_PAIR(pair) | extra_attr);
      if (cell->revealed && !cell->has_mine && cell->adjacent_mines > 0) {
        mvprintw(screen_y, screen_x, " %d ", cell->adjacent_mines);
      } else {
        mvaddstr(screen_y, screen_x, glyph);
      }
      attroff(COLOR_PAIR(pair) | extra_attr);
    }
  }

  int footer_y = start_y + HEIGHT + 3;
  if (game->game_over)
    mvprintw(footer_y, start_x, "GAME OVER! Press Q to quit.");
  else if (game->game_won)
    mvprintw(footer_y, start_x, "YOU WON! Press Q to quit.");
  else
    mvprintw(footer_y, start_x,
             "WASD / Arrows: Move | Z: Reveal | X: Flag | Q: Quit");

  refresh();
}

int get_input(void) { return getch(); }
