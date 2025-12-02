#ifndef TETRIS_H_
#define TETRIS_H_

#include <stdbool.h>

#define FIELD_W 10
#define FIELD_H 20
#define FIG_SIZE 4

typedef enum {
  Start,
  Pause,
  Terminate,
  Left,
  Right,
  Up,
  Down,
  Action
} UserAction_t;

typedef struct {
  int **field;  // [20][10]
  int **next;   // [4][4]
  int score;
  int high_score;
  int level;
  int speed;
  int pause;  // 0 или 1
} GameInfo_t;

void userInput(UserAction_t action, bool hold);
GameInfo_t updateCurrentState();

void tetris_init();
void tetris_free();

#endif  // TETRIS_H_
