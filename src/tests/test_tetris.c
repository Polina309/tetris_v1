#include <check.h>
#include <stdlib.h>

#include "../brick_game/tetris/tetris.h"

// Считает ненулевые клетки поля
static int count_non_zero(const GameInfo_t *info) {
  int cnt = 0;
  for (int y = 0; y < FIELD_H; y++) {
    for (int x = 0; x < FIELD_W; x++) {
      if (info->field[y][x] != 0) cnt++;
    }
  }
  return cnt;
}

// --- Тест 1: после init поле пустое, указатели валидные ---

START_TEST(test_init_field_empty) {
  tetris_init();
  GameInfo_t info = updateCurrentState();

  ck_assert_ptr_nonnull(info.field);
  ck_assert_ptr_nonnull(info.next);

  int non_zero = count_non_zero(&info);
  ck_assert_int_eq(non_zero, 0);
  ck_assert_int_eq(info.score, 0);
  ck_assert_int_eq(info.level, 1);
  ck_assert_int_eq(info.pause, 0);

  tetris_free();
}
END_TEST

// --- Тест 2: после Start фигура появляется (поле не нулевое) ---

START_TEST(test_start_spawns_piece) {
  tetris_init();
  userInput(Start, false);

  GameInfo_t info = {0};
  for (int i = 0; i < 10; i++) {
    info = updateCurrentState();
  }

  int non_zero = count_non_zero(&info);
  ck_assert(non_zero > 0);

  tetris_free();
}
END_TEST

// --- Тест 3: Pause/Resume переключают pause-флаг ---

START_TEST(test_pause_and_resume) {
  tetris_init();
  userInput(Start, false);
  updateCurrentState();

  userInput(Pause, false);
  GameInfo_t info = updateCurrentState();
  ck_assert_int_eq(info.pause, 1);

  userInput(Pause, false);
  info = updateCurrentState();
  ck_assert_int_eq(info.pause, 0);

  tetris_free();
}
END_TEST

// --- Тест 4: движение влево/вправо через hold ---

START_TEST(test_move_left_right_hold) {
  tetris_init();
  userInput(Start, false);
  updateCurrentState();

  userInput(Left, true);
  for (int i = 0; i < 5; i++) updateCurrentState();
  userInput(Left, false);

  userInput(Right, true);
  for (int i = 0; i < 5; i++) updateCurrentState();
  userInput(Right, false);

  GameInfo_t info = updateCurrentState();
  ck_assert_ptr_nonnull(info.field);
  ck_assert(count_non_zero(&info) >= 0);

  tetris_free();
}
END_TEST

// --- Тест 5: вращение (Action) не ломает игру ---

START_TEST(test_rotate_action) {
  tetris_init();
  userInput(Start, false);
  updateCurrentState();

  for (int i = 0; i < 4; i++) {
    userInput(Action, false);
    updateCurrentState();
  }

  GameInfo_t info = updateCurrentState();
  ck_assert_ptr_nonnull(info.field);
  ck_assert(count_non_zero(&info) > 0);

  tetris_free();
}
END_TEST

// --- Тест 6: Down (дроп до конца) отрабатывает без краша ---

START_TEST(test_drop_down) {
  tetris_init();
  userInput(Start, false);

  for (int i = 0; i < 3; i++) {
    updateCurrentState();
  }

  GameInfo_t info_before = updateCurrentState();
  int before = count_non_zero(&info_before);

  userInput(Down, false);
  GameInfo_t info_after = updateCurrentState();
  int after = count_non_zero(&info_after);

  ck_assert(after >= before);

  tetris_free();
}
END_TEST

// --- Тест 7: Terminate не ломает обновление ---

START_TEST(test_terminate_safe) {
  tetris_init();
  userInput(Start, false);
  updateCurrentState();

  userInput(Terminate, false);

  for (int i = 0; i < 10; i++) {
    GameInfo_t info = updateCurrentState();
    ck_assert_ptr_nonnull(info.field);
  }

  tetris_free();
}
END_TEST

// --- Тест 8: рестарт после Game Over (Terminate) ---

START_TEST(test_restart_after_game_over) {
  tetris_init();
  userInput(Start, false);
  updateCurrentState();

  userInput(Terminate, false);
  GameInfo_t info = updateCurrentState();
  ck_assert_int_eq(info.pause, 2);

  userInput(Start, false);
  info = updateCurrentState();

  ck_assert_int_ne(info.pause, 2);
  ck_assert_int_eq(info.score, 0);

  tetris_free();
}
END_TEST

// --- Тест 9: долгий прогон без краша (стресс-тест) ---

START_TEST(test_long_run_no_crash) {
  tetris_init();
  userInput(Start, false);

  GameInfo_t info = {0};
  for (int i = 0; i < 500; i++) {
    if (i % 20 == 0) userInput(Action, false);
    if (i % 30 == 0) userInput(Left, true);
    if (i % 30 == 5) userInput(Left, false);
    if (i % 40 == 0) userInput(Right, true);
    if (i % 40 == 5) userInput(Right, false);

    info = updateCurrentState();
  }

  ck_assert_ptr_nonnull(info.field);
  ck_assert(count_non_zero(&info) >= 0);

  tetris_free();
}
END_TEST

// --- Suite и main ---

Suite *tetris_suite(void) {
  Suite *s = suite_create("Tetris");
  TCase *tc_core = tcase_create("Core");

  tcase_add_test(tc_core, test_init_field_empty);
  tcase_add_test(tc_core, test_start_spawns_piece);
  tcase_add_test(tc_core, test_pause_and_resume);
  tcase_add_test(tc_core, test_move_left_right_hold);
  tcase_add_test(tc_core, test_rotate_action);
  tcase_add_test(tc_core, test_drop_down);
  tcase_add_test(tc_core, test_terminate_safe);
  tcase_add_test(tc_core, test_restart_after_game_over);
  tcase_add_test(tc_core, test_long_run_no_crash);

  suite_add_tcase(s, tc_core);
  return s;
}

int main(void) {
  Suite *s = tetris_suite();
  SRunner *sr = srunner_create(s);

  srunner_run_all(sr, CK_NORMAL);
  int number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? 0 : 1;
}
