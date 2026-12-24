#include <gtest/gtest.h>

#include "search_tests.cpp"
#include "board_tests.cpp"


int main(int argc, char **argv) {
    // const char *start_position = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBN1 w KQkq - 0 1 ";

    // printf("\n");

    // Board b = Board(start_position);

    // int old_eval = evaluate(b);
    // int pesto = pesto_eval(b);

    //printf("old: %d, pesto: %d\n", old_eval, pesto);

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
    return 0;
}

