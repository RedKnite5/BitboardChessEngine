//#include "mainwindow.h"

#include <QApplication>

#include <cstddef>
#include <cstdint>
#include <time.h>
#include <math.h>

#include <algorithm>
#include <utility>
#include <vector>
#include <ranges>
#include <algorithm>

#include "board.h"
#include "pesto_eval.h"
#include "search.h"

constexpr bool DEBUG = false;
//constexpr bool USE_TT = true;

long long current_time_us() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000*1000 + ts.tv_nsec / 1000;
}

long driver(Board &board, int depth) {
    if (depth == 0) {
        return 1;
    }
    long nodes = 0;

    std::vector<Move> move_list = generate_moves(board);

    for (Move move : move_list) {
        Board new_board = board;
        bool king_safe = new_board.make_move(move);
        if (!king_safe) {
            continue;
        }

        nodes += driver(new_board, depth-1);
    }
    //if (depth == 6) {
    //    printf("\nFinishing depth 6 on:\n");
    //    printBoard(board);
    //}
    return nodes;
}

void time_driver() {
    //const char *position = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1 ";
    Board bd = Board(start_position);

    std::vector<long long> durations;

    int iterations = 2;

    long nodes = 0;
    for (int i=0; i<iterations; i++) {
        long long start = current_time_us();
        nodes = driver(bd, 7);
        durations.push_back(current_time_us() - start);
    }
    printf("Nodes: %ld\n", nodes);

    long long tot_time = 0;

    for (size_t d=0; d<durations.size(); d++) {
        printf("Time: %lld ms\n", durations[d] / 1000);
        tot_time += durations[d];
    }

    long long mean = tot_time / iterations;

    printf("\nMean: %lld us\n", mean);
    printf("Mean: %lld ms\n", mean / 1000);

    long long ssd = 0;

    for (auto d : durations) {
        ssd += (d - mean) * (d - mean);
    }

    if (iterations > 1) {
        long long var = ssd / (iterations - 1);

        printf("Variance: %lld us\n", var);
        printf("Variance: %lld ms\n", var / 1000000);

        double stdev = sqrt((double) var);
        printf("Std Dev: %f us\n", stdev);
        printf("Std Dev: %f ms\n", stdev / 1000);
    }

}

void perft_correctness() {
    //const char *position = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1 ";

    // depth 6 node count for tricky_position should be 8031647685
    //                                     currently is 8031712933
    const char *tricky_position = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1 ";
    Board bd = Board(tricky_position);

    int depths = 5;

    std::vector<long long> durations;
    std::vector<long long> node_counts;
    for (int i=0; i<=depths; i++) {
        printf("Starting driver depth: %d\n", i);
        long long start = current_time_us();
        node_counts.push_back(driver(bd, i));
        durations.push_back(current_time_us() - start);

        printf("Nodes: %10lld    Time: %lld ms\n", node_counts[i], durations[i] / 1000);
    }
}

void print_pv(const std::array<Move, PV_SIZE> &pv) {
    printf("pv ");
    for (unsigned int i=0; i<MAX_PLY; i++) {
        if (pv[i] == Move(0)) {
            break;
        }
        printf("%s ", pv[i].format_uci().data());
    }
}

std::pair<int32_t, Move> TT::probe(uint64_t key, int depth, int alpha, int beta) const {
    //return INT32_MAX;  // sentinal value to mean value unknown
    TTEntry const *entry = &tt[key % TT::TableSize];
    if (key >> 32 != entry->key) {
        return std::make_pair(INT32_MAX, Move(0));
    }

    if (depth > entry->depth) {
        return std::make_pair(INT32_MAX, Move(entry->best));
    }

    if (entry->flags == AlphaBeta::Exact) {
        return std::make_pair(entry->value, Move(entry->best));
    }
    if (entry->flags == AlphaBeta::Alpha && entry->value <= alpha) {
        return std::make_pair(alpha, Move(entry->best));
    }
    if (entry->flags == AlphaBeta::Beta && entry->value >= beta) {
        return std::make_pair(beta, Move(entry->best));
    }

    return std::make_pair(INT32_MAX, Move(0));
}

void TT::set(uint64_t key, Move best, int depth, int value, int ply, AlphaBeta flags) {
    TTEntry *entry = &tt[key % TT::TableSize];

    if (depth < entry->depth && ply == entry->root_ply) {
        return;
    }

    entry->key = key >> 32;
    entry->value = value;
    entry->best = best;
    entry->depth = depth;
    entry->root_ply = ply;
    entry->flags = flags;
}

void TT::reset() {
    memset(tt, 0, TableSize*sizeof(TTEntry));
}

void Settings::checkup() {
    if (time_set == true && current_time_us() > stop_time) {
        *stopped = true;
    }
}

void Settings::set_stopped_ptr(std::atomic<bool> *aStopped) {
    stopped = aStopped;
}

constexpr int pv_index_calc(int ply) {
    return ply * (2 * MAX_PLY + 1 - ply) / 2;
}

void history_gravity(History &history_moves, bool side, int from, int to, int bonus) {
    const int MAX_HISTORY = 30*MOVE_SORTING_SCALE;
    int clampedBonus = std::clamp(bonus, -MAX_HISTORY, MAX_HISTORY);
    history_moves[side][from][to] += (clampedBonus
        - history_moves[side][from][to] * abs(clampedBonus) / MAX_HISTORY);
}

int Searcher::score_move(const Board &board, Move move) const {
    if (follow_pv && pv[ply] == move) {
        return 1024 * MOVE_SORTING_SCALE;
    }

    if (move.get_capture_flag()) {
        return mvv_lva(board, move);
    } else {
        if (killer_moves[0][ply] == move) {
            return 64 * MOVE_SORTING_SCALE;
        } else if (killer_moves[1][ply] == move) {
            return 32 * MOVE_SORTING_SCALE;
        } else {
            //return history_moves[move.get_move_piece()][move.get_move_target()];
            return history_moves[board.turn][move.get_move_source()][move.get_move_target()];
        }
    }

    return 0;
}

Move Searcher::take_best_move(std::vector<Move> &move_list, const Board &board) const {
    if (move_list.empty()) {
        return Move(0);
    }
    auto best_move = std::ranges::max_element(
        move_list.begin(),
        move_list.end(),
        {},
        [this, &board = std::as_const(board)](Move m) -> int {
            return score_move(board, m);
        }
    );
    Move move = *best_move;
    std::swap(*best_move, move_list.back());
    move_list.pop_back();
    return move;
}

Move pop_best(std::vector<std::pair<int, size_t>> &heap, const std::vector<Move> &move_list) {
    // moves max to the back
    std::ranges::pop_heap(heap);
    auto [_, index] = heap.back();
    heap.pop_back();
    return move_list[index];
}

Move safe_pop_best(std::vector<std::pair<int, size_t>> &heap, const std::vector<Move> &move_list) {
    if (heap.empty()) {
        return Move(0);
    } else {
        return pop_best(heap, move_list);
    }
}

bool Searcher::check_following_pv(const std::vector<Move> &move_list) const {
    if (!move_list.empty()) {
        return move_list.front() == pv[ply];
    }
    return true;
}

bool Searcher::check_3_fold_rep(const Board &board) const {
    auto it = real_repititions.find(board.hash_key);
    if (it == real_repititions.end()) {
        return false;
    }

    return (it->second == 2 || search_repititions.contains(board.hash_key));
}

int Searcher::null_move_pruning(Board &board, int depth, int beta) {
    if (depth >= 4 && !is_king_exposed(board, board.turn) && !null_moved) {
        state_stack.push_back(IrreversableState(board, Move(0)));
        make_null_move(board);
        null_moved = true;
        int score = -negamax_rec(board, -beta, -beta + 1, depth-1-2);
        null_moved = false;
        unmake_null_move(board, state_stack.back());
        state_stack.pop_back();
        return score;
    }
    return beta - 1;
}


int Searcher::quiscence(Board &board, int alpha, int beta) {
    if ((nodes & 2047) == 0) {
        settings.checkup();
    }

    nodes++;

    auto [tt_score, tt_move] = tt.probe(board.hash_key, 0, alpha, beta);
    if (tt_score != INT32_MAX) {
        return tt_score;
    }

    //int eval_score = evaluate(board);
    int eval_score = pesto_eval(board);

    if (eval_score >= beta) {
        // fail high
        return beta;
    }

    if (eval_score > alpha) {
        alpha = eval_score;
    }

    // TODO: if in check look for checkmate/stalemate and go over evasions

    std::vector<Move> move_list;
    generate_capture_moves(board, move_list);

    //sort_moves(board, move_list, tt_move);

    Move move;
    if (move_list.empty()) {
        move = Move(0);
    } else {
        auto it = std::find(move_list.begin(), move_list.end(), tt_move);
        if (it != move_list.end()) {
            move = tt_move;
            std::swap(*it, move_list.back());
            move_list.pop_back();
        } else {
            move = take_best_move(move_list, board);
        }
    }


    // std::vector<std::pair<int, size_t>> heap;
    // bool made_heap = false;
    // Move move;

    // if (!move_list.empty()) {
    //     auto it = std::find(move_list.begin(), move_list.end(), tt_move);
    //     if (it == move_list.end()) {
    //         heap.reserve(move_list.size());
    //         for (size_t i=move_list.size()-1; i < move_list.size(); --i) {
    //             heap.emplace_back(mvv_lva(board, move_list[i]), i);
    //         }

    //         std::ranges::make_heap(heap);
    //         made_heap = true;

    //         move = pop_best(heap, move_list);
    //     } else {
    //         move = tt_move;
    //         std::swap(*it, move_list.back());
    //         move_list.pop_back();
    //     }
    // }

    while (move != Move(0)) {
    //while (!heap.empty()) {
        bool king_safe = board.make_move_safe(move, state_stack);
        if (!king_safe) {
            move = take_best_move(move_list, board);
            //move = pop_best(heap, move_list);
            continue;
        }

        int score = -quiscence(board, -beta, -alpha);

        board.unmake_move(move, state_stack.back());
        state_stack.pop_back();

        if (settings.stopped != nullptr) {
            if (*settings.stopped == true) {
                return 0;
            }
        }

        if (score >= beta) {
            // fail high
            return beta;
        }

        if (score > alpha) {
            alpha = score;
        }

        // if (!made_heap) {
        //     heap.reserve(move_list.size());
        //     for (size_t i=0; i < move_list.size(); ++i) {
        //         heap.emplace_back(mvv_lva(board, move_list[i]), i);
        //     }

        //     std::ranges::make_heap(heap);
        //     made_heap = true;
        // }
        // move = pop_best(heap, move_list);

        move = take_best_move(move_list, board);
    }

    return alpha;
}

// without it dep: 3,294,491
// without aspiration windows with it dep: 6,488,521
// with aspiration windows: 7,557,049
constexpr int full_depth_moves = 4;
constexpr int reduction_limit  = 3;
int Searcher::negamax_rec(Board &board, int alpha, int beta, int depth) {
    // TODO: if in check extend depth
    if (depth == 0) {
        return quiscence(board, alpha, beta);
    }

    if ((nodes & 2047) == 0) {
        settings.checkup();
    }

    nodes++;
    ply++;

    AlphaBeta hash_flag = AlphaBeta::Alpha;

    Move tt_move = Move(0);
    if (ply > 0) {
        auto [tt_score, tt_move] = tt.probe(board.hash_key, depth, alpha, beta);
        if (tt_score != INT32_MAX) {
            ply--;
            return tt_score;
        }
    }

    int null_move_score = null_move_pruning(board, depth, beta);
    if (null_move_score >= beta) {
        ply--;
        return beta;
    }

    std::vector<Move> move_list = generate_moves(board);

    if (ply == 0) {
        print_move_list(move_list);
        printf("ply %d, depth %d, stack %zu, stopped %d\n",
            ply, depth, state_stack.size(), (int)*settings.stopped);
    }

    std::vector<std::pair<int, size_t>> heap;
    bool made_heap = false;
    Move move;

    if (!move_list.empty()) {
        auto it = std::find(move_list.begin(), move_list.end(), tt_move);
        if (it == move_list.end()) {
            heap.reserve(move_list.size());
            for (size_t i=0; i < move_list.size(); ++i) {
                heap.emplace_back(score_move(board, move_list[i]), i);
            }

            std::ranges::make_heap(heap);
            made_heap = true;

            move = pop_best(heap, move_list);
        } else {
            move = tt_move;
            std::swap(*it, move_list.back());
            move_list.pop_back();
        }
    }

    bool legal_moves = false;
    unsigned int pv_index = pv_index_calc(ply);
    int moves_searched = -1;
    int score;

    while (move != Move(0)) {
        bool king_safe = board.make_move_safe(move, state_stack);
        if (!king_safe) {
            move = safe_pop_best(heap, move_list);
            continue;
        }
        moves_searched++;
        legal_moves = true;

        score = 0;
        bool draw = check_3_fold_rep(board);

        if (!draw) {
            search_repititions.insert(board.hash_key);

            // Principal Variation Search and LMR
            // https://web.archive.org/web/20070928033644/http://www.brucemo.com/compchess/programming/pvs.htm
            // https://web.archive.org/web/20150212051846/http://www.glaurungchess.com/lmr.html
            if (moves_searched == 0) {
                score = -negamax_rec(board, -beta, -alpha, depth-1);
            } else {
                // should also look for check and maybe some other stuff
                bool okay_to_reduce = (moves_searched > full_depth_moves
                    && depth > reduction_limit
                    && !move.get_capture_flag()
                    && !move.get_promotion()
                    && move != killer_moves[0][ply]
                    && move != killer_moves[1][ply]);

                if (okay_to_reduce) {
                    score = -negamax_rec(board, -alpha-1, -alpha, depth-2);
                } else {
                    // Hack to ensure that full-depth search is done
                    score = alpha + 1;
                }
                if (score > alpha) {
                    score = -negamax_rec(board, -alpha-1, -alpha, depth-1);
                    if (score > alpha && score < beta) {
                        score = -negamax_rec(board, -beta, -alpha, depth-1);
                    }
                }
            }
            search_repititions.erase(board.hash_key);
        }

        board.unmake_move(move, state_stack.back());
        state_stack.pop_back();

        if (settings.stopped != nullptr) {
            if (*settings.stopped == true) {
                ply--;
                return 0;
            }
        }

        // if (ply == 0) {
        //     printf("score: %d, alpha: %d, beta: %d\n", score, alpha, beta);
        // }


        if (score >= beta) {
            // fail high
            tt.set(board.hash_key, move, depth, beta, board.ply() - ply, AlphaBeta::Beta);

            if (!move.get_capture_flag()) {
                killer_moves[1][ply] = killer_moves[0][ply];
                killer_moves[0][ply] = move;
            }

            // measure cutoffs for testing purposes
            //cutoffs[std::min(i, cutoffs.size()-1)]++;

            ply--;
            return beta;
        }

        //printf("alpha check! score: %d alpha: %d depth:%d\n", score, alpha, depth);

        // !fail low
        if (score > alpha) {
            hash_flag = AlphaBeta::Exact;

            if (!move.get_capture_flag()) {
                int source = move.get_move_source();
                int target = move.get_move_target();
                history_gravity(history_moves, board.turn, source, target, depth);
            }

            alpha = score;

            pv[pv_index] = move;
            // if (ply > MAX_PLY) {
            //     printf("ply: %d\n");
            // }

            // https://chessprogramming.org/Triangular_PV-Table#implementations
            std::copy_n(
                pv.begin() + pv_index + MAX_PLY - ply,
                MAX_PLY - ply - 1,
                pv.begin() + pv_index + 1
            );
        } else {
            // fail low
            if (!move.get_capture_flag()) {
                int source = move.get_move_source();
                int target = move.get_move_target();
                history_gravity(history_moves, board.turn, source, target, -10*depth);
            }
        }

        if (!made_heap) {
            heap.reserve(move_list.size());
            for (size_t i=0; i < move_list.size(); ++i) {
                heap.emplace_back(score_move(board, move_list[i]), i);
            }

            std::ranges::make_heap(heap);
            made_heap = true;
        }

        move = safe_pop_best(heap, move_list);
    }

    ply--;

    if (!legal_moves) {
        if (is_king_exposed(board, board.turn)) {
            // checkmake
            return MIN_SCORE + 1000 + board.move;  // use board.move instead of ply
        } else {
            // stalemate
            return 0;
        }
    }

    tt.set(board.hash_key, pv[pv_index], depth, alpha, board.ply() - ply, hash_flag);
    return alpha;
}

Move Searcher::negamax(Board &board, int depth) {
    nodes = 0;

    int alpha = MIN_SCORE;
    int beta = MAX_SCORE;
    follow_pv = true;
    int score = 0;

    const int window = 100;
    bool failed_low = false;
    bool failed_high = false;

    int current_depth = 1;
    while (current_depth <= depth) {
        score = negamax_rec(board, alpha, beta, current_depth);
        if (DEBUG) {
            printf("alpha: %d beta: %d\n", alpha, beta);
        }

        printf("info depth %d score cp %d nodes %lld time %lld ",
            current_depth, score, nodes, (current_time_us() - settings.start_time) / 1000
        );
        print_pv(pv);
        printf("\n");

        if (settings.stopped != nullptr) {
            if (*settings.stopped == true) {
                break;
            }
        }

        if (pv[0] == Move(0)) {
            alpha = MIN_SCORE;
            beta = MAX_SCORE;
            continue;
        }

        if (score <= alpha) {
            if (DEBUG) {
                printf("Failed low depth: %d score: %d alpha: %d\n", current_depth, score, alpha);
            }
            alpha = MIN_SCORE;
            failed_low = true;
            if (failed_high) {
                beta = MAX_SCORE;
            }
            continue;
        }
        if (score >= beta) {
            if (DEBUG) {
                printf("Failed high depth: %d score: %d beta: %d\n", current_depth, score, beta);
            }
            beta = MAX_SCORE;
            failed_high = true;
            if (failed_low) {
                alpha = MIN_SCORE;
            }
            continue;
        }

        alpha = score - window;
        beta = score + window;
        failed_low = false;
        failed_high = false;

        current_depth++;
    }
    //printf("Score: %d\n", score);
    if (DEBUG) {
        print_pv(pv);
    }

    return pv[0];
}

Searcher::Searcher(long long time) {
    settings.stop_time = time;
}

void Searcher::move_reset() {
    search_repititions.clear();
    pv = {};
    killer_moves = {};
    null_moved = false;
    nodes = 0;
    ply = -1;
}

void Searcher::reset() {
    real_repititions.clear();
    state_stack.clear();
    settings = Settings();
    history_moves = {};
    follow_pv = false;
    move_reset();
    tt.reset();
}

void Game::reset() {
    board = Board();
    S.reset();
}

Game::Game(const char *fen, long long time) : S(time) {
    if (fen) {
        board = Board(fen);
    } else {
        board = Board();
    }
}

Game::Game(const char *fen) : Game(fen, 0) {}

