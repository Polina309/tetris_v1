#include <ncurses.h>
#include <stdbool.h>

#include "../../brick_game/tetris/tetris.h"

static void draw_game(GameInfo_t *info) {
  int offset_y = 1;
  int offset_x = 2;

  for (int y = 0; y <= FIELD_H + 1; y++) {
    for (int x = 0; x <= FIELD_W + 1; x++) {
      int wy = offset_y + y;
      int wx = offset_x + x * 2;
      if (y == 0 || y == FIELD_H + 1 || x == 0 || x == FIELD_W + 1) {
        mvprintw(wy, wx, "##");
      } else {
        mvprintw(wy, wx, "  ");
      }
    }
  }

  for (int y = 0; y < FIELD_H; y++) {
    for (int x = 0; x < FIELD_W; x++) {
      int cell = info->field[y][x];
      int wy = offset_y + 1 + y;
      int wx = offset_x + 2 + x * 2;
      if (cell) {
        mvprintw(wy, wx, "[]");
      } else {
        mvprintw(wy, wx, "  ");
      }
    }
  }

  int panel_x = offset_x + (FIELD_W + 3) * 2;
  int y = 2;

  mvprintw(y++, panel_x, "TETRIS");
  y++;
  mvprintw(y++, panel_x, "Score: %d", info->score);
  mvprintw(y++, panel_x, "High : %d", info->high_score);
  mvprintw(y++, panel_x, "Level: %d", info->level);
  mvprintw(y++, panel_x, "Speed: %d", info->speed);
  y++;

  mvprintw(y++, panel_x, "Next:");
  for (int i = 0; i < FIG_SIZE; i++) {
    move(y + i, panel_x);
    for (int j = 0; j < FIG_SIZE; j++) {
      if (info->next[i][j]) {
        printw("[]");
      } else {
        printw("  ");
      }
    }
  }
  y += FIG_SIZE + 1;

  mvprintw(y++, panel_x, "Controls:");
  mvprintw(y++, panel_x, "  q - quit");
  mvprintw(y++, panel_x, "  s - start/restart");
  mvprintw(y++, panel_x, "  p - pause");
  mvprintw(y++, panel_x, "  arrows L/R - move");
  mvprintw(y++, panel_x, "  arrow Down - drop");
  mvprintw(y++, panel_x, "  space      - rotate");
  y++;

  if (info->pause == 1) {
    mvprintw(y++, panel_x, "PAUSED");
  } else if (info->pause == 2) {
    mvprintw(y++, panel_x, "GAME OVER");
    mvprintw(y++, panel_x, "Press 's' to restart");
    mvprintw(y++, panel_x, "Press 'q' to quit");
  }
}

int main(void) {
  initscr();
  noecho();
  curs_set(0);
  keypad(stdscr, TRUE);
  nodelay(stdscr, TRUE);

  tetris_init();

  bool running = true;

  while (running) {
    bool hold_left = false;
    bool hold_right = false;

    int ch;
    while ((ch = getch()) != ERR) {
      switch (ch) {
        case 'q':
          userInput(Terminate, false);
          running = false;
          break;
        case 's':
          userInput(Start, false);
          break;
        case 'p':
          userInput(Pause, false);
          break;
        case KEY_LEFT:
          hold_left = true;
          break;
        case KEY_RIGHT:
          hold_right = true;
          break;
        case KEY_DOWN:
          userInput(Down, false);
          break;
        case KEY_UP:
          userInput(Up, false);
          break;
        case ' ':
          userInput(Action, false);
          break;
        default:
          break;
      }
    }

    userInput(Left, hold_left);
    userInput(Right, hold_right);

    GameInfo_t info = updateCurrentState();

    clear();
    draw_game(&info);
    refresh();

    napms(40);  // ~25 FPS
  }

  tetris_free();
  endwin();
  return 0;
}
