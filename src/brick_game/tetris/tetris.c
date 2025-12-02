#include "tetris.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ---------- Внутренние структуры и состояние ----------

typedef struct {
  int type;
  int x;
  int y;
  int rot;
} Piece_t;

typedef enum { S_START_SCREEN, S_FALL, S_LOCK, S_GAME_OVER, S_PAUSE } State_t;

static GameInfo_t g_info;

// внутренние поля
static int g_playfield[FIELD_H][FIELD_W];
static int g_view_field[FIELD_H][FIELD_W];
static int g_next_field[FIG_SIZE][FIG_SIZE];

static int **g_field_ptr = NULL;
static int **g_next_ptr = NULL;

static Piece_t g_cur;
static int g_next_type;
static State_t g_state;
static int g_game_over = 0;

// таймер падения
static int g_tick = 0;
static int g_tick_speed = 20;

// зажатые стрелки
static bool g_hold_left = false;
static bool g_hold_right = false;

// файл с рекордом
static const char *HIGHSCORE_FILE = "tetris_highscore.dat";

// фигуры
static const int FIGURES[7][FIG_SIZE][FIG_SIZE] = {
    // I
    {{0, 0, 0, 0}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    // O
    {{0, 0, 0, 0}, {0, 2, 2, 0}, {0, 2, 2, 0}, {0, 0, 0, 0}},
    // T
    {{0, 0, 0, 0}, {3, 3, 3, 0}, {0, 3, 0, 0}, {0, 0, 0, 0}},
    // S
    {{0, 0, 0, 0}, {0, 4, 4, 0}, {4, 4, 0, 0}, {0, 0, 0, 0}},
    // Z
    {{0, 0, 0, 0}, {5, 5, 0, 0}, {0, 5, 5, 0}, {0, 0, 0, 0}},
    // J
    {{0, 0, 0, 0}, {6, 6, 6, 0}, {0, 0, 6, 0}, {0, 0, 0, 0}},
    // L
    {{0, 0, 0, 0}, {7, 7, 7, 0}, {7, 0, 0, 0}, {0, 0, 0, 0}}};

// ---------- Вспомогательные функции ----------

static void alloc_ptrs(void) {
  if (!g_field_ptr) {
    g_field_ptr = (int **)malloc(FIELD_H * sizeof(int *));
    for (int i = 0; i < FIELD_H; i++) {
      g_field_ptr[i] = g_view_field[i];
    }
  }
  if (!g_next_ptr) {
    g_next_ptr = (int **)malloc(FIG_SIZE * sizeof(int *));
    for (int i = 0; i < FIG_SIZE; i++) {
      g_next_ptr[i] = g_next_field[i];
    }
  }
  g_info.field = g_field_ptr;
  g_info.next = g_next_ptr;
}

static void load_high_score(void) {
  g_info.high_score = 0;
  FILE *f = fopen(HIGHSCORE_FILE, "r");
  if (!f) return;

  int hs = 0;
  if (fscanf(f, "%d", &hs) == 1 && hs >= 0) {
    g_info.high_score = hs;
  }
  fclose(f);
}

static void save_high_score(void) {
  FILE *f = fopen(HIGHSCORE_FILE, "w");
  if (!f) return;
  fprintf(f, "%d\n", g_info.high_score);
  fclose(f);
}

static int rot_x(int x, int y, int r) {
  if (r == 0) return x;
  if (r == 1) return y;
  if (r == 2) return FIG_SIZE - 1 - x;
  return FIG_SIZE - 1 - y;
}

static int rot_y(int x, int y, int r) {
  if (r == 0) return y;
  if (r == 1) return FIG_SIZE - 1 - x;
  if (r == 2) return FIG_SIZE - 1 - y;
  return x;
}

static int fig_cell(int type, int i, int j) { return FIGURES[type][i][j]; }

static int check_collision(Piece_t p) {
  for (int i = 0; i < FIG_SIZE; i++) {
    for (int j = 0; j < FIG_SIZE; j++) {
      int cell = fig_cell(p.type, i, j);
      if (!cell) continue;
      int nx = p.x + rot_x(j, i, p.rot);
      int ny = p.y + rot_y(j, i, p.rot);
      if (nx < 0 || nx >= FIELD_W || ny < 0 || ny >= FIELD_H) return 1;
      if (g_playfield[ny][nx] != 0) return 1;
    }
  }
  return 0;
}

static void merge_piece(void) {
  for (int i = 0; i < FIG_SIZE; i++) {
    for (int j = 0; j < FIG_SIZE; j++) {
      int cell = fig_cell(g_cur.type, i, j);
      if (!cell) continue;
      int nx = g_cur.x + rot_x(j, i, g_cur.rot);
      int ny = g_cur.y + rot_y(j, i, g_cur.rot);
      if (nx >= 0 && nx < FIELD_W && ny >= 0 && ny < FIELD_H) {
        g_playfield[ny][nx] = cell;
      }
    }
  }
}

static void update_next_preview(void) {
  for (int i = 0; i < FIG_SIZE; i++) {
    for (int j = 0; j < FIG_SIZE; j++) {
      g_next_field[i][j] = FIGURES[g_next_type][i][j];
    }
  }
}

static void spawn_piece(void) {
  g_cur.type = g_next_type;
  g_cur.x = 3;
  g_cur.y = 0;
  g_cur.rot = 0;

  g_next_type = rand() % 7;
  update_next_preview();

  if (check_collision(g_cur)) {
    g_state = S_GAME_OVER;
    g_game_over = 1;
    g_info.pause = 2;
  }
}

static void clear_lines(void) {
  int lines = 0;
  for (int y = FIELD_H - 1; y >= 0; y--) {
    int full = 1;
    for (int x = 0; x < FIELD_W; x++) {
      if (g_playfield[y][x] == 0) {
        full = 0;
        break;
      }
    }
    if (full) {
      lines++;
      for (int yy = y; yy > 0; yy--) {
        memcpy(g_playfield[yy], g_playfield[yy - 1], sizeof(g_playfield[0]));
      }
      memset(g_playfield[0], 0, sizeof(g_playfield[0]));
      y++;
    }
  }

  if (lines > 0) {
    int add = 0;
    if (lines == 1)
      add = 100;
    else if (lines == 2)
      add = 300;
    else if (lines == 3)
      add = 700;
    else if (lines >= 4)
      add = 1500;

    g_info.score += add;

    if (g_info.score > g_info.high_score) {
      g_info.high_score = g_info.score;
      save_high_score();
    }

    g_info.level = 1 + g_info.score / 600;
    if (g_info.level > 10) g_info.level = 10;

    g_tick_speed = 21 - g_info.level;
    if (g_tick_speed < 1) g_tick_speed = 1;
    g_info.speed = g_tick_speed;
  }
}

static void physics_tick(void) {
  if (g_hold_left) {
    Piece_t t = g_cur;
    t.x--;
    if (!check_collision(t)) g_cur = t;
  }
  if (g_hold_right) {
    Piece_t t = g_cur;
    t.x++;
    if (!check_collision(t)) g_cur = t;
  }

  g_tick++;
  if (g_tick >= g_tick_speed) {
    g_tick = 0;
    Piece_t t = g_cur;
    t.y++;
    if (!check_collision(t)) {
      g_cur = t;
    } else {
      g_state = S_LOCK;
    }
  }
}

static void build_view_field(void) {
  for (int y = 0; y < FIELD_H; y++) {
    for (int x = 0; x < FIELD_W; x++) {
      g_view_field[y][x] = g_playfield[y][x];
    }
  }

  if (g_state == S_FALL || g_state == S_PAUSE) {
    for (int i = 0; i < FIG_SIZE; i++) {
      for (int j = 0; j < FIG_SIZE; j++) {
        int cell = fig_cell(g_cur.type, i, j);
        if (!cell) continue;
        int nx = g_cur.x + rot_x(j, i, g_cur.rot);
        int ny = g_cur.y + rot_y(j, i, g_cur.rot);
        if (nx >= 0 && nx < FIELD_W && ny >= 0 && ny < FIELD_H) {
          g_view_field[ny][nx] = cell;
        }
      }
    }
  }
}

// ---------- Публичное API ----------

void userInput(UserAction_t action, bool hold) {
  switch (action) {
    case Start:
      if (g_state == S_START_SCREEN || g_state == S_GAME_OVER) {
        memset(g_playfield, 0, sizeof(g_playfield));
        memset(g_view_field, 0, sizeof(g_view_field));

        g_info.score = 0;
        g_info.level = 1;
        g_tick_speed = 20;
        g_info.speed = g_tick_speed;
        g_tick = 0;

        g_game_over = 0;
        g_info.pause = 0;

        spawn_piece();
        if (g_state != S_GAME_OVER) {
          g_state = S_FALL;
        }
      }
      break;

    case Pause:
      if (g_state == S_PAUSE) {
        g_state = S_FALL;
        g_info.pause = 0;
      } else if (g_state == S_FALL) {
        g_state = S_PAUSE;
        g_info.pause = 1;
      }
      break;

    case Terminate:
      g_state = S_GAME_OVER;
      g_game_over = 1;
      g_info.pause = 2;
      break;

    case Left:
      g_hold_left = hold;
      break;
    case Right:
      g_hold_right = hold;
      break;

    case Down: {
      if (g_state == S_FALL) {
        Piece_t t = g_cur;
        while (!check_collision(t)) {
          g_cur = t;
          t.y++;
        }
        g_state = S_LOCK;
      }
      break;
    }

    case Up:
      break;

    case Action: {
      if (g_state == S_FALL) {
        Piece_t t = g_cur;
        t.rot = (t.rot + 1) % 4;
        if (!check_collision(t)) g_cur = t;
      }
      break;
    }
  }
}

GameInfo_t updateCurrentState(void) {
  if (g_state == S_FALL) {
    physics_tick();
  }

  if (g_state == S_LOCK) {
    merge_piece();
    clear_lines();
    spawn_piece();
    if (g_state != S_GAME_OVER) {
      g_state = S_FALL;
    }
  }

  build_view_field();

  g_info.field = g_field_ptr;
  g_info.next = g_next_ptr;
  return g_info;
}

void tetris_init(void) {
  alloc_ptrs();
  memset(g_playfield, 0, sizeof(g_playfield));
  memset(g_view_field, 0, sizeof(g_view_field));
  memset(g_next_field, 0, sizeof(g_next_field));

  g_info.score = 0;
  g_info.level = 1;
  g_info.speed = g_tick_speed;
  g_info.pause = 0;

  g_tick = 0;
  g_tick_speed = 20;

  g_hold_left = false;
  g_hold_right = false;

  g_game_over = 0;

  load_high_score();

  srand((unsigned)time(NULL));
  g_next_type = rand() % 7;
  update_next_preview();

  g_state = S_START_SCREEN;
}

void tetris_free(void) {
  if (g_field_ptr) {
    free(g_field_ptr);
    g_field_ptr = NULL;
  }
  if (g_next_ptr) {
    free(g_next_ptr);
    g_next_ptr = NULL;
  }
}
