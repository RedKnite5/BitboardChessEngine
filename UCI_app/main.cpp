#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <stdio.h>
#include <sstream>
#include <cstdlib>
#include <thread>
#include <atomic>
#include <functional>
#include <algorithm>

#include "search.h"
#include "board.h"


using namespace std;

const char *name = "RED";



void run_engine(Game &game, atomic<bool> *stopped) {
    game.S.settings.set_stopped_ptr(stopped);
    // printf("starting search on this board:\n");
    // printBoard(game.board);

    // the operator[] inserts 0 if not present
    uint8_t &rep_count = game.S.real_repititions[game.board.hash_key];
    ++rep_count;

    Move return_move = game.S.negamax(game.board, 20);
    game.S.move_reset();
    printf("bestmove %s\n", return_move.format_uci().data());

    if (return_move.get_capture_flag() || return_move.get_move_piece() == p || return_move.get_move_piece() == P) {
        game.S.real_repititions.clear();
    }

    game.board.make_move(return_move);

    uint8_t &rep_count_after = game.S.real_repititions[game.board.hash_key];
    ++rep_count_after;

    // uint32_t total_cutoffs = 0;
    // printf("cutoffs: [");
    // for (size_t i = 0; i <= game.S.cutoffs.size(); ++i) {
    //     printf("%u, ", game.S.cutoffs[i]);
    //     total_cutoffs += game.S.cutoffs[i];
    // }
    // printf("]\ntotal: %u first moves ratio: %f\n", total_cutoffs, float(game.S.cutoffs[0]) / float(total_cutoffs));
}


Move findUserMoveUnambiguous(int userSource, int userDest, int userProm, const std::vector<Move> &move_list) {
    for (Move move : move_list) {
        int source_sq = move.get_move_source();
        int target_sq = move.get_move_target();
        int promotion = move.get_promotion();
        if (promotion > k) {
            promotion -= P;
        }

        if (source_sq == userSource && userDest == target_sq && userProm == promotion) {
            return move;
        }
    }
    return Move(0);
}

Board parse_position(string_view s) {
    Board board = Board();

    const string pos_str = "position ";
    s.remove_prefix(pos_str.length());

    if (s.starts_with("fen")) {
        board = Board(s.substr(4).data());
    }

    size_t moves_start = s.find(" moves ", 4);
    if (moves_start == string::npos) {
        printf("UCI board no moves\n");
        printBoard(board);
        return board;
    }

    s.remove_prefix(moves_start + 7);

    // parse moves
    unsigned i = 0;
    while (i+3 < s.length()) {
        int source_file = s[i] - 'a';
        int source_rank = s[i+1] - '1';
        int dest_file = s[i+2] - 'a';
        int dest_rank = s[i+3] - '1';

        i += 4;

        int source_sq = source_rank * 8 + source_file;
        int dest_sq = dest_rank * 8 + dest_file;
        Piece promotion = p;
        if (i < s.length()) {
            switch (s[i]) {
                case 'q': promotion = q; break;
                case 'r': promotion = r; break;
                case 'b': promotion = b; break;
                case 'n': promotion = n; break;
                default: i--;
            }
            i++;
        }
        i++;

        //printf("source: %s, dest: %s\n", square_coords[source_sq], square_coords[dest_sq]);

        //generate_moves(board, move_list);
        //Move userMove = findUserMoveUnambiguous(source_sq, dest_sq, promotion, move_list);
        ShortMove sm{.source =  Square(source_sq), .dest =  Square(dest_sq), .promotion =  promotion};
        Move userMove = findUserMoveUnambiguous(sm, board);
        bool legal = board.make_move(userMove);
        if (!legal) {
            printf("Error Illegal Move: ");
            userMove.print_move();
            exit(1);
        }
    }

    printf("UCI board with moves\n");
    printBoard(board);

    return board;
}

int parse_go(string s, bool color) {
    istringstream iss(s);

    bool infinite = false;
    int depth = -1;
    int movetime = -1;

    int wtime = -1;
    int btime = -1;
    int winc = -1;
    int binc = -1;

    int movestogo = -1;
    int nodes = -1;
    int mate = -1;

    const array<string_view, 9> map = {
        "depth",
        "movetime",
        "wtime",
        "btime",
        "winc",
        "binc",
        "movestogo",
        "nodes",
        "mate"
    };

    array<int, 9> parameters = {-1, -1, -1, -1, -1, -1, -1, -1, -1};

    string token;
    iss >> token;  // clear "go"
    while (iss >> token) {
        if (token == "infinite") {
            infinite = true;
            break;
        }

        for (unsigned i = 0; i<map.size(); i++) {
            if (token == map[i]) {
                string num;
                iss >> num;
                parameters[i] = atoi(num.data());
            }
        }
    }

    depth = parameters[0];
    movetime = parameters[1];
    wtime = parameters[2];
    btime = parameters[3];
    winc = parameters[4];
    binc = parameters[5];
    movestogo = parameters[6];
    nodes = parameters[7];
    mate = parameters[8];

    if (infinite) {
        return -1;
    }

    if (movetime != -1) {
        return movetime;
    }

    int total_time = 0;
    if (color == WHITE) {
        if (wtime != -1) {
            total_time += wtime;
        }

        if (movestogo != -1) {
            total_time /= movestogo;
        } else {
            total_time /= 30;
        }

        if (winc != -1) {
            total_time += winc;
        }

        total_time = min(total_time, static_cast<int>(wtime*.8));
    } else {
        if (btime != -1) {
            total_time += btime;
        }

        if (movestogo != -1) {
            total_time /= movestogo;
        } else {
            total_time /= 30;
        }

        if (binc != -1) {
            total_time += binc;
        }

        total_time = min(total_time, static_cast<int>(btime*.8));
    }


    return total_time;
}

void UCI_loop() {
    string input;

    setbuf(stdin, NULL);
    setbuf(stdout, NULL);

    Game game;
    atomic<bool> stopped = false;

    std::thread t1;

    long long start_time = 0;
    long long stop_time = 0;

    while (true) {
        getline(cin, input);

        if (input == "\n") {
            continue;
        }

        if (input == "isready") {
            printf("readyok\n");
            continue;
        }

        if (input.starts_with("position")) {
            if (t1.joinable()) {
                t1.join();
            }
            game.board = parse_position(input);
        }

        if (input.starts_with("ucinewgame")) {
            if (t1.joinable()) {
                t1.join();
            }
            game.reset();
            game.board = parse_position("position startpos");
        }

        if (input.starts_with("go")) {
            int time = parse_go(input, game.board.turn) * 1000 - 1000;
            printf("parsed duration %d\n", time);

            if (t1.joinable()) {
                t1.join();
            }

            stopped = false;

            if (time != -1) {
                game.S.settings.time_set = true;
                start_time = current_time_us();
                stop_time = start_time + time;
                game.S.settings.start_time = start_time;
                game.S.settings.stop_time = stop_time;
            }

            t1 = thread(run_engine, ref(game), &stopped);
        }

        if (input == "stop" || (stop_time != 0 && stop_time <= current_time_us())) {
            stopped = true;
            if (t1.joinable()) {
                t1.join();
            }
            
            start_time = 0;
            stop_time = 0;
        }

        if (input == "quit") {
            stopped = true;
            break;
        }

        if (input == "uci") {
            printf("id name %s\n", name);
            printf("id author RedKnite\n");
            printf("uciok\n");
            continue;
        }

        //sleep(1);
    }

    if (t1.joinable()) {
        t1.join();
    }
}





template<typename T>
void print(T n) {
    //printf("%ld", n);
    std::cout << n;
}

template<typename T, size_t N>
void print(const std::array<T, N> &arr) {
    printf("{");
    for (size_t i=0; i<N; i++) {
        print(arr[i]);
        if (i != N-1) {
            printf(", ");
        }
    }
    printf("}");
}

void search_test() {
    long long nodes = 0;
    Game game = Game();
    const int depth = 9;

    long long start_time = current_time_us();
    game.S.settings.start_time = start_time;

    // 3 positions only
    // total nodes: 14027325
    // total nodes: 37988530
    // total nodes: 17802615
    // total nodes: 25438632
    // total nodes: 36853162
    // total nodes: 35103259
    // total nodes: 22163544
    // total nodes: 14027325
    // total nodes: 14719149
    // total nodes: 19666580

    // 6 positions
    // total nodes: 30281892  // gravity and malus
    // total nodes: 24585486  // old normal history
    // total nodes: 24585486  // 2x move_scaling
    // total nodes: 24585486
    // total nodes: 25091344
    // total nodes: 28826838  // new lazy move sorting system
    // total nodes: 22928858  // move heap
    // total nodes: 46661376  // move heap quiscence
    // total nodes: 28484747  // move heap quiscence (fixed) backwards

    // total nodes: 23204049  // fixed quiescence
    // total nodes: 16466506  // fixed tt move never considered

    std::vector<ShortMove> user_move_list = {{
        {E2, E4, p},
        {E7, E5, p}
    }};


    for (ShortMove shortMove : user_move_list) {
        game.S.negamax(game.board, depth);
        nodes += game.S.nodes;
        Move userMove = findUserMoveUnambiguous(shortMove, game.board);
        userMove.print_move();
        game.board.make_move(userMove);

        //printf("history: %d %d %d\n", game.S.history_moves[p][F7], game.S.history_moves[P][F7], game.S.history_moves[R][A6]);
        // print(game.S.history_moves);
        // printf("\n");
        game.S.move_reset();
    }

    game.S.negamax(game.board, depth);
    nodes += game.S.nodes;

    //printf("history: %d %d %d\n", game.S.history_moves[p][F7], game.S.history_moves[P][F7], game.S.history_moves[R][A6]);
    // print(game.S.history_moves);
    // printf("\n");

    Game g2 = Game("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    g2.S.settings.start_time = start_time;

    user_move_list = {{
        {D5, E6, p},
        {B4, C3, p}
    }};

    for (ShortMove shortMove : user_move_list) {
        g2.S.negamax(g2.board, depth);
        nodes += g2.S.nodes;
        Move userMove = findUserMoveUnambiguous(shortMove, g2.board);
        userMove.print_move();
        g2.board.make_move(userMove);

        // print(game.S.history_moves);
        // printf("\n");
        //printf("history: %d %d %d\n", g2.S.history_moves[p][F7], g2.S.history_moves[P][F7], g2.S.history_moves[R][A6]);
        g2.S.move_reset();
    }

    Move m = g2.S.negamax(g2.board, depth);
    nodes += g2.S.nodes;

    //printf("history: %d %d %d\n", g2.S.history_moves[p][F7], g2.S.history_moves[P][F7], g2.S.history_moves[R][A6]);
    // print(game.S.history_moves);
    // printf("\n");

    m.print_move();


    printf("total nodes: %lld\n", nodes);
}


int main(int argc, char **argv) {
    //search_test();
    //perft_correctness();

    UCI_loop();
}


/*
c-chess-cli_linux -log -each movetime=3 option."Move Overhead"=2000 \
    -engine cmd=./UCI_app \
    -engine option.UCI_LimitStrength=true option.UCI_Elo=1500 option.Threads=1 cmd=~/chess_utils/stockfish/stockfish-linux-x86-64-universal

c-chess-cli_linux -log -each tc=20+.5 option."Move Overhead"=500 \
    -engine cmd=./UCI_app \
    -engine option.UCI_LimitStrength=true option.UCI_Elo=1500 option.Threads=1 cmd=~/chess_utils/stockfish/stockfish-linux-x86-64-universal

c-chess-cli_linux -sprt elo1=10 -games 10 -concurrency 10 -log -each tc=20+.5 option."Move Overhead"=500 \
    -engine option.UCI_LimitStrength=true option.UCI_Elo=1700 option.Threads=1 cmd=~/chess_utils/stockfish/stockfish-linux-x86-64-universal \
    -engine cmd=./UCI_app


c-chess-cli_linux -sprt -games 2 -log -each tc=20+.5 option."Move Overhead"=500 \
    -engine option.UCI_LimitStrength=true option.UCI_Elo=1600 option.Threads=1 cmd=~/chess_utils/stockfish/stockfish-linux-x86-64-universal \
    -engine cmd=./UCI_app


c-chess-cli_linux -sprt elo1=10 -games 500 -concurrency 10 -each tc=10+.5 \
    -engine name=pesto_aspiration cmd=./pesto_aspiration \
    -engine name=Pesto cmd=./pesto

c-chess-cli_linux -sprt elo1=10 -games 500 -concurrency 10 -each tc=10+.5 \
    -engine name=pesto_aspiration cmd=./pesto_aspiration \
    -engine name=MoveHeap cmd=./MoveHeap

//Score of pesto_aspiration vs MoveHeap: 3 - 44 - 10  [0.140] 57

c-chess-cli_linux -sprt -games 1000 -concurrency 10 -each tc=10+.5 option."Move Overhead"=5 \
    -openings file=./Chess/test/UHO_Lichess_4560_v1.epd order=random -repeat \
    -engine cmd=./Chess/UCI_app/UCI_app
    -engine option.UCI_LimitStrength=true option.UCI_Elo=2300 option.Threads=1 cmd=~/chess_utils/stockfish/stockfish-linux-x86-64-universal \


    tc=120+1 option."Move Overhead"=10  stockfish: UCI_Elo=2000
    Score of Stockfish 19 vs RED: 29 - 75 - 11  [0.300] 115


    tc=10+.5 option."Move Overhead"=10  stockfish: UCI_Elo=2300
    Score of Stockfish 19 vs RED: 123 - 119 - 38  [0.507] 280

//  position fen 8/8/p1K5/8/4k1Q1/8/3B4/8 b - - 0 115 moves e4d3 g4d1 d3e4 d1b3 e4f5 b3g8 f5f6 d2c1 f6f5 c1g5 f5g4 g8g7 g4f3 g5c1 f3e2 g7g3 e2d1 g3c3 d1e2 c1f4 e2f2 c3b2 f2f3 b2c1 f3e4 c1e3 e4f5 f4b8 f5g4 e3f4 g4h5 b8e5 h5g6 f4g4 g6f7 e5a1 f7e7 g4g8


c-chess-cli_linux -sprt elo1=10 -games 500 -concurrency 10 -each tc=10+.5 \
    -engine name=MoveHeapAllMoves cmd=./MoveHeapAllMoves \
    -engine name=MoveHeap cmd=./MoveHeap


c-chess-cli_linux -sprt elo1=10 -games 500 -concurrency 10 -each tc=10+.5 \
    -openings file=./Chess/test/UHO_Lichess_4560_v1.epd order=random -repeat \
    -engine name=Current cmd=./Chess/UCI_app/UCI_app \
    -engine name=TT_Heap cmd=./TT_Heap


Score of base vs age: 3 - 4 - 13  [0.475] 20
SPRT: LLR = -0.037 [-2.944,2.944]

Score of best vs repetitions: 90 - 24 - 50  [0.701] 164
SPRT: LLR = 3.435 [-2.944,2.944]. H1 accepted.


// After TT age and unmake_move
Score of Stockfish 19 vs RED: 5 - 2 - 3  [0.650] 10
SPRT: LLR = 0.056 [-2.944,2.944]

Score of Stockfish 19 vs RED: 61 - 24 - 15  [0.685] 100
SPRT: LLR = 1.435 [-2.944,2.944]

// base (before TT age and unmake_moves)
Score of Stockfish 19 vs RED: 13 - 4 - 3  [0.725] 20
SPRT: LLR = 0.158 [-2.944,2.944]

*/
