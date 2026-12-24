#pragma once

#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <atomic>
#include <ranges>

#include "search.h"

using std::string, std::getline;
using std::vector;
using std::pair;


using Position = pair<string, string>;  // fen, bestmove

vector<Position> load_WAC_list() {
    std::ifstream WAC_file("WAC.txt");

    vector<Position> test_positions;

    if (!WAC_file.is_open()) {
        return test_positions;
    }

    string line;
    while (getline(WAC_file, line)) {
        string bm_marker = " bm ";
        size_t sep_size = bm_marker.size();
        size_t bm_index = line.find(bm_marker);
        if (bm_index == line.npos) {
            continue;
        }

        string fen = line.substr(0, bm_index);
        size_t semicolon = line.find(';', bm_index + sep_size);

        if (semicolon == line.npos) {
            continue;
        }

        size_t bm_start = bm_index + sep_size;
        string bestmove = line.substr(bm_start, semicolon - bm_start);

        size_t am_index = fen.find("am");
        if (am_index != fen.npos) {
            fen.erase(am_index);
        }

        test_positions.push_back(std::make_pair(fen + " 0 1", bestmove));
    }

    return test_positions;
}





bool match_SAN(Move move, string san) {
    // this function assumes both moves are legal
    auto castling = {"O-O", "O-O-O", "0-0", "0-0-0"};

    int move_target = move.get_move_target();

    if (std::find(castling.begin(), castling.end(), san) != castling.end()) {
        if (!move.get_castle_flag()) {
            return false;
        }

        int file = move_target % 8;
        if (file == 6 && san.length() == 3) {
            return true;
        }

        if (file == 2 && san.length() == 5) {
            return true;
        }

        return false;
    }

    auto san_it = san.begin();

    if (string("KQRBN").find(*san_it) != string::npos) {
        int piece = move.get_move_piece();
        if (piece < P) {
            piece += P;
        }
        
        if (*san_it != ascii_pieces[piece]) {
            return false;
        }
        san_it++;
    } else {
        if (move.get_move_piece() != P && move.get_move_piece() != p) {
            return false;
        }
    }

    char from_file = 100;
    if ('a' <= *san_it && *san_it <= 'h') {
        from_file = *san_it - 'a';
        san_it++;
    }

    char from_rank = 100;
    if ('1' <= *san_it && *san_it <= '8') {
        from_rank = *san_it - '1';
        san_it++;
    }

    if (san_it == san.end() || *san_it == '+' || *san_it == '#') {
        return from_rank * 8 + from_file == move_target;
    }

    if (*san_it == 'x') {
        if (!move.get_capture_flag()) {
            return false;
        }

        san_it++;
    }

    char to_file = 100;
    if ('a' <= *san_it && *san_it <= 'h') {
        to_file = *san_it - 'a';
        san_it++;
    }

    char to_rank = 100;
    if ('1' <= *san_it && *san_it <= '8') {
        to_rank = *san_it - '1';
        san_it++;
    }

    if (san_it != san.end()) {
        if (*san_it == 'Q' && move.get_promotion() != Q && move.get_promotion() != q) {
            return false;
        }
        if (*san_it == 'R' && move.get_promotion() != R && move.get_promotion() != r) {
            return false;
        }
        if (*san_it == 'B' && move.get_promotion() != B && move.get_promotion() != b) {
            return false;
        }
        if (*san_it == 'N' && move.get_promotion() != N && move.get_promotion() != n) {
            return false;
        }
    }

    if (from_file != 100 && from_file != (move.get_move_source() % 8)) {
        return false;
    }
    if (from_rank != 100 && from_rank != (move.get_move_source() / 8)) {
        return false;
    }
    return to_rank * 8 + to_file == move_target;
}


bool match_multi_SAN(Move move, string san) {
    string san_move;
    std::istringstream san_stream(san);
    while (getline(san_stream, san_move, ' ')) {
        if (match_SAN(move, san_move)) {
            return true;
        }
    }
    return false;
}


// Loads once, on first use
const std::vector<Position>& wac_positions() {
    static const std::vector<Position> positions = load_WAC_list();
    return positions;
}

TEST(WACData, Loads300Positions) {
    ASSERT_EQ(wac_positions().size(), 300);
}

class WAC : public ::testing::TestWithParam<Position> {};

TEST_P(WAC, FindsBestMove) {
    const auto& [fen, bestmove] = GetParam();

    std::atomic<bool> stopped = false;
    Game game(fen.c_str());

    game.S.settings.set_stopped_ptr(&stopped);
    game.S.settings.nodes_set = true;
    game.S.settings.max_nodes = 1'000'000;
    //game.S.settings.print_output = false;

    Move return_move = game.S.negamax(game.board, 20);

    ASSERT_PRED2(match_multi_SAN, return_move, bestmove) << "FEN: " << fen << "\nreturn_move: " << return_move.format();
}

INSTANTIATE_TEST_SUITE_P(
    Positions, WAC, ::testing::ValuesIn(wac_positions()),
    [](const auto& info) { return "WAC_" + std::to_string(info.index + 1); });


