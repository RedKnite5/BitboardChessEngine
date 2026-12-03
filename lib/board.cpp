#include <cstdint>
#include <iostream>
#include <cstdlib>
#include <vector>
#include <array>
#include <cassert>
#include <algorithm>
#include <format>

//#include <random>
//#include <type_traits>
#include <iostream>

using U64 = uint64_t;

#include "board.h"
#include "attack_tables.h"


/*
   not A file

8  . 1 1 1 1 1 1 1
7  . 1 1 1 1 1 1 1
6  . 1 1 1 1 1 1 1
5  . 1 1 1 1 1 1 1
4  . 1 1 1 1 1 1 1
3  . 1 1 1 1 1 1 1
2  . 1 1 1 1 1 1 1
1  . 1 1 1 1 1 1 1

   A B C D E F G H
*/
constexpr U64 NOT_A_FILE = 18374403900871474942ULL;

/*
   not H file
8  1 1 1 1 1 1 1 .
7  1 1 1 1 1 1 1 .
6  1 1 1 1 1 1 1 .
5  1 1 1 1 1 1 1 .
4  1 1 1 1 1 1 1 .
3  1 1 1 1 1 1 1 .
2  1 1 1 1 1 1 1 .
1  1 1 1 1 1 1 1 .

   A B C D E F G H
*/
constexpr U64 NOT_H_FILE = 9187201950435737471ULL;

/*
   not AB files
8  . . 1 1 1 1 1 1
7  . . 1 1 1 1 1 1
6  . . 1 1 1 1 1 1
5  . . 1 1 1 1 1 1
4  . . 1 1 1 1 1 1
3  . . 1 1 1 1 1 1
2  . . 1 1 1 1 1 1
1  . . 1 1 1 1 1 1

   A B C D E F G H
*/
constexpr U64 NOT_AB_FILES = 18229723555195321596ULL;

/*
   not GH files
8  1 1 1 1 1 1 . .
7  1 1 1 1 1 1 . .
6  1 1 1 1 1 1 . .
5  1 1 1 1 1 1 . .
4  1 1 1 1 1 1 . .
3  1 1 1 1 1 1 . .
2  1 1 1 1 1 1 . .
1  1 1 1 1 1 1 . .

   A B C D E F G H
*/
constexpr U64 NOT_GH_FILES = 4557430888798830399ULL;


// Bishop relivant occupancy bit counts
constexpr int bishop_relevant_occupancy_bits[64] = {
    6, 5, 5, 5, 5, 5, 5, 6,
    5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 7, 7, 7, 7, 5, 5,
    5, 5, 7, 9, 9, 7, 5, 5,
    5, 5, 7, 9, 9, 7, 5, 5,
    5, 5, 7, 7, 7, 7, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5,
    6, 5, 5, 5, 5, 5, 5, 6
};
// Rook relivant occupancy bit counts
constexpr int rook_relevant_occupancy_bits[64] = {
    12, 11, 11, 11, 11, 11, 11, 12,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    12, 11, 11, 11, 11, 11, 11, 12
};



constexpr U64 bishopMagicNumbers[64] = {
    563504205534720,
    45618738787025920,
    2308096063191515456,
    1731707328970915840,
    9306283732893904,
    44118105427969,
    1153492202715349504,
    31595600497148160,
    17872449519648,
    2306124760211260544,
    1154060603518814208,
    655348581369648131,
    619026120179968,
    36028870302925056,
    2323858524490437441,
    72420501881921540,
    1153071055385592337,
    144257128157192224,
    2918474399831818400,
    2251804922413125,
    20407571493947392,
    55732055061826888,
    144423069619324040,
    154811237250924680,
    1441723768841011233,
    652124761694421508,
    1224987993589809744,
    1134696006164800,
    1157706648215633920,
    36591781365710912,
    2315413708211228804,
    88235825045512,
    19709918454112256,
    4857676733879041,
    577591120586899586,
    189120295995648,
    5067116516605984,
    586365157475911696,
    149463865745232960,
    72066537241973760,
    38563172399187972,
    13242474696904,
    432521693656384000,
    6919781102471086208,
    144434364279705634,
    2596431863577849984,
    145804330019061921,
    779038918443012,
    72198422257584130,
    4506116746903816,
    72057611237196291,
    866107334211077121,
    9710955752095872,
    1167012931561326608,
    6936118264581881988,
    4909816775243243524,
    14293787607168,
    468376560337190976,
    2823546163255361,
    738665243118707722,
    4688407878279898145,
    40532535163494410,
    17596752134161,
    85291385252758272
};

constexpr U64 rookMagicNumbers[64] = {
    612509890289811457,
    3461019131139072137,
    4629982029486755840,
    1171015068221980674,
    720580411540906241,
    72130161872472832,
    1197957784357306880,
    144115326622402308,
    2341889536000344640,
    433823445298450440,
    599049669208711176,
    17600776388624,
    18058379109072936,
    22561982981079170,
    25121852133214226,
    2305958458471489664,
    18157884781101136,
    1153484510902894785,
    3607383438964824064,
    22520265882206257,
    9009501373990912,
    4613938934951510528,
    1161933170732435472,
    297240599166226688,
    2341873047479287873,
    5260230890756244480,
    8796630418432,
    1164324007659602048,
    18581802478213168,
    720576490673078784,
    2311762818606598672,
    290781243673411648,
    756604823300210816,
    8719954080065192960,
    4623191308236752000,
    4503883330158880,
    4611756404892502272,
    2323302966235145,
    10191407704736256,
    217017207597826112,
    18017147289866240,
    17593404560384,
    63191836646441216,
    4611703920396730372,
    434599641783812098,
    580966551289626629,
    4503883095244929,
    4612002683147157515,
    2883448490564978240,
    4630263439905275973,
    72061992388526096,
    1157566116634567681,
    288379909884432388,
    4611722388210516608,
    253332160555009032,
    9075265963360,
    36031271333298433,
    612509375432573058,
    616997616906952769,
    564067752747010,
    72059827421184769,
    36353211891842,
    81206703450098756,
    576461044378009634
};

constexpr int count_bits(unsigned long long x) {
    return __builtin_popcountll(x);
}

constexpr int get_lsb_index(unsigned long long x) {
    return __builtin_ctzll(x);
}

constexpr int get_lsb_index_safe(U64 bitBoard) {
    // returns -1 if input is 0
    int is_zero = bitBoard == 0;
    int safe_ctz = get_lsb_index(bitBoard | is_zero);
    return safe_ctz - is_zero;
}


// template<typename T>
// void print(T n) {
//     //printf("%ld", n);
//     std::cout << n << "ULL";
// }

// template<typename T, size_t N>
// void print(const std::array<T, N> &arr) {
//     printf("{");
//     for (size_t i=0; i<N; i++) {
//         print(arr[i]);
//         if (i != N-1) {
//             printf(", ");
//         }
//     }
//     printf("}");
// }

// void generate_attack_table_h_file() {
//     printf("#pragma once\n#include <array>\n#include <cstdint>\n");
//     // attackTables
//     printf("inline constexpr std::array<uint64_t, 64> bishopPsudoAttackMasks = {");
//     print(attackTables.bishopPsudoAttackMasks);
//     printf("};\ninline constexpr std::array<uint64_t, 64> rookPsudoAttackMasks = {");
//     print(attackTables.rookPsudoAttackMasks);
//     printf("};\n");
// }


 //  Castle_wk | Castle_wq | Castle_bk | Castle_bq;
constexpr unsigned char Castle_none = 0;
constexpr unsigned char Castle_wk = 1 << 3;
constexpr unsigned char Castle_wq = 1 << 2;
constexpr unsigned char Castle_bk = 1 << 1;
constexpr unsigned char Castle_bq = 1 << 0;

constexpr U64 castle_bq_mask = 14ULL << 56;
constexpr U64 castle_bk_mask = 3ULL << 61;
constexpr U64 castle_wq_mask = 14;
constexpr U64 castle_wk_mask = 3 << 5;


constexpr std::array<char, 64> castling_rights = {
    11, 15, 15, 15,  3, 15, 15,  7,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    14, 15, 15, 15, 12, 15, 15, 13
};


constexpr Piece piece_select(Piece piece, bool side) {
    return piece + 6*side;
}

void Move::print_move() const {
    printf("%s\n", format().c_str());
}

std::string Move::format() const {
    return std::format("{}{}{}",
        ascii_pieces[get_move_piece()],
        square_coords[get_move_source()],
        square_coords[get_move_target()]
    );
}

std::string Move::format_uci() const {
    std::string ret = std::format("{}{}",
        square_coords[get_move_source()],
        square_coords[get_move_target()]
    );
    ret[0] = tolower(ret[0]);
    ret[2] = tolower(ret[2]);
    int promotion = get_promotion();
    if (promotion) {
        ret += tolower(ascii_pieces[promotion]);
    }

    return ret;
}

void print_move_list(const std::vector<Move> &move_list) {
    printf("Move List:\n{");
    for (unsigned int i=0; i < move_list.size(); i++) {
        printf("%d, ", move_list[i].m);
    }
    printf("}\n");

    for (unsigned int i=0; i < move_list.size(); i++) {
        Move move = move_list[i];
        printf("%c%s%s Promotion: %c Capture: %d Double Push: %d Enpassant: %d Castle: %d\n",
            ascii_pieces[move.get_move_piece()],
            square_coords[move.get_move_source()],
            square_coords[move.get_move_target()],
            ascii_pieces[move.get_promotion()],
            move.get_capture_flag() >> CAPTURE_SHIFT,
            move.get_double_push_flag() >> DOUBLE_SHIFT,
            move.get_enpassant_flag() >> ENPASSANT_SHIFT,
            move.get_castle_flag() >> CASTLE_SHIFT
        );
    }
}


Board::Board() noexcept :
        coloredPieces({{0xFFFFULL << 48, 0xFFFFULL}}),
        move(0),
        halfMoveClock(0), // 50 move rule
        castleFlags(Castle_wk | Castle_wq | Castle_bk | Castle_bq),
        turn(WHITE) {
    U64 whitePawns = 0xFF << 8;
    U64 whiteRooks = 1 | (1 << 7);
    U64 whiteKnights = (1 << 1) | (1 << 6);
    U64 whiteBishops = (1 << 2) | (1 << 5);
    U64 whiteQueens = 1 << 3;
    U64 whiteKing = 1 << 4;
    U64 blackPawns = 0xFFULL << 48;
    U64 blackRooks = (1ULL << 56) | (1ULL << 63);
    U64 blackKnights = (1ULL << 57) | (1ULL << 62);
    U64 blackBishops = (1ULL << 58) | (1ULL << 61);
    U64 blackQueens = 1ULL << 59;
    U64 blackKing = 1ULL << 60;

    this->bitboards = {
        blackPawns, blackKnights, blackBishops, blackRooks, blackQueens, blackKing,
        whitePawns, whiteKnights, whiteBishops, whiteRooks, whiteQueens, whiteKing
    };
    // bitboards[p] = blackPawns;
    // ...
    // bitboards[K] = whiteKing;

    this->coloredPieces[BLACK] = blackRooks | blackKnights | blackBishops | blackQueens | blackKing | blackPawns;
    this->coloredPieces[WHITE] = whiteRooks | whiteKnights | whiteBishops | whiteQueens | whiteKing | whitePawns;
    this->allPieces = this->coloredPieces[BLACK] | this->coloredPieces[WHITE];

    this->hash_key = this->zHash();
}

// Constructor to initialize from a FEN string
Board::Board(const char *str) {
    this->bitboards = {0};
    int i = 0;
    int square = 56;
    bool piecePlacement = true;
    this->coloredPieces = {0};
    this->allPieces = 0;
    while (piecePlacement) {
        char c = str[i];
        switch (c) {
            case 'r':
                this->bitboards[r] |= 1ULL << square;
                this->coloredPieces[BLACK] |= 1ULL << square;
                break;
            case 'n':
                this->bitboards[n] |= 1ULL << square;
                this->coloredPieces[BLACK] |= 1ULL << square;
                break;
            case 'b':
                this->bitboards[b] |= 1ULL << square;
                this->coloredPieces[BLACK] |= 1ULL << square;
                break;
            case 'q':
                this->bitboards[q] |= 1ULL << square;
                this->coloredPieces[BLACK] |= 1ULL << square;
                break;
            case 'k':
                this->bitboards[k] |= 1ULL << square;
                this->coloredPieces[BLACK] |= 1ULL << square;
                break;
            case 'p':
                this->bitboards[p] |= 1ULL << square;
                this->coloredPieces[BLACK] |= 1ULL << square;
                break;
            case 'R':
                this->bitboards[R] |= 1ULL << square;
                this->coloredPieces[WHITE] |= 1ULL << square;
                break;
            case 'N':
                this->bitboards[N] |= 1ULL << square;
                this->coloredPieces[WHITE] |= 1ULL << square;
                break;
            case 'B':
                this->bitboards[B] |= 1ULL << square;
                this->coloredPieces[WHITE] |= 1ULL << square;
                break;
            case 'Q':
                this->bitboards[Q] |= 1ULL << square;
                this->coloredPieces[WHITE] |= 1ULL << square;
                break;
            case 'K':
                this->bitboards[K] |= 1ULL << square;
                this->coloredPieces[WHITE] |= 1ULL << square;
                break;
            case 'P':
                this->bitboards[P] |= 1ULL << square;
                this->coloredPieces[WHITE] |= 1ULL << square;
                break;
            case '/':
                square -= 17;
                break;
            case ' ':
                //break out of the loop when we reach the end of the piece placement
                piecePlacement = false;
                break;
            default:
                if (c >= '1' && c <= '8') {
                    square += (c - '0') - 1; // Move square back by the number of empty squares
                } else {
                    std::cerr << "Invalid character in FEN string piece placement: " << c << std::endl;
                    exit(EXIT_FAILURE);
                }
        }
        i++;
        square++;
    }

    if (str[i] == 'w') {
        this->turn = 1; // White to move
    } else if (str[i] == 'b') {
        this->turn = 0; // Black to move
    } else {
        std::cerr << "Invalid turn in FEN string turn: " << str[i] << std::endl;
        exit(EXIT_FAILURE);
    }

    i++;
    if (str[i] != ' ') {
        std::cerr << "Invalid character after turn in FEN string: " << str[i] << std::endl;
        exit(EXIT_FAILURE);
    }
    i++;

    this->castleFlags = Castle_none;
    bool castling = true;
    while (castling) {
        char c = str[i];
        switch (c) {
            case 'K':
                this->castleFlags |= Castle_wk;
                break;
            case 'Q':
                this->castleFlags |= Castle_wq;
                break;
            case 'k':
                this->castleFlags |= Castle_bk;
                break;
            case 'q':
                this->castleFlags |= Castle_bq;
                break;
            case '-':
                i++;
                castling = false;
                break;
            case ' ':
                castling = false;
                break;
            default:
                std::cerr << "Invalid character in castling rights: " << c << std::endl;
                exit(EXIT_FAILURE);
        }
        i++;
    }

    if (str[i] == '-') {
        this->enPassantSquare = No_Square; // No en passant square
        i++;
    } else if (str[i] >= 'a' && str[i] <= 'h' && str[i + 1] >= '1' && str[i + 1] <= '8') {
        this->enPassantSquare = static_cast<Square>((str[i + 1] - '1') * 8 + (str[i] - 'a'));
        if (str[i+1] == '\0') {
            std::cerr << "Invalid en passant square in FEN string: " << str[i] << str[i + 1] << std::endl;
            exit(EXIT_FAILURE);
        }
        i += 2; // Move past the en passant square
    } else {
        std::cerr << "Invalid en passant square in FEN string at:" << i << " str[i] ='" << str[i] << "'str[i+1] ='" << str[i + 1] << '\'' << std::endl;
        exit(EXIT_FAILURE);
    }

    if (str[i] != ' ') {
        std::cerr << "Invalid character after en passant square in FEN string: " << str[i] << std::endl;
        exit(EXIT_FAILURE);
    }
    i++;

    // Half-move clock
    this->halfMoveClock = 0;
    while (str[i] >= '0' && str[i] <= '9') {
        this->halfMoveClock = this->halfMoveClock * 10 + (str[i] - '0');
        i++;
    }
    
    if (str[i] != ' ') {
        std::cerr << "Invalid character after half-move clock in FEN string:" << std::endl;
        std::cerr << "str[i] = '" << str[i] << "'" << std::endl;
        exit(EXIT_FAILURE);
    }
    i++;

    // Full-move number
    this->move = 0;
    while (str[i] >= '0' && str[i] <= '9') {
        this->move = this->move * 10 + (str[i] - '0');
        i++;
    }
    // Update allPieces
    this->allPieces = this->coloredPieces[WHITE] | this->coloredPieces[BLACK];

    this->hash_key = this->zHash();
}

bool Board::operator==(const Board rhs) const {
    return this->turn == rhs.turn && this->castleFlags == rhs.castleFlags && this->bitboards == rhs.bitboards;
}

// https://rosettacode.org/wiki/Pseudo-random_numbers/Splitmix64
constexpr U64 rand64(U64& state) {
    U64 z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

constexpr U64 rand64_no_state(U64 state) {
    return rand64(state);
}

constexpr std::array<std::array<U64, 64>, 12> piece_keys_gen() {
    std::array<std::array<U64, 64>, 12> arr;
    U64 state = 1234;
    for (Piece i=p; i<=K; ++i) {
        for (int j=0; j<64; j++) {
            arr[i][j] = rand64(state);
        }
    }
    return arr;
}

constexpr std::array<U64, 16> enpassant_keys_gen(U64 seed) {
    std::array<U64, 16> arr;
    U64 state = 12345 + seed;
    for (int i=0; i<16; i++) {
        arr[i] = rand64(state);
    }
    return arr;
}

constexpr std::array<std::array<U64, 64>, 12> piece_keys = piece_keys_gen();
constexpr std::array<U64, 16> enpassant_keys = enpassant_keys_gen(0);
constexpr std::array<U64, 16> castle_keys = enpassant_keys_gen(987);
constexpr U64 side_key = rand64_no_state(123);

constexpr int halfway = 32;
constexpr int two_rows = 8*2;
constexpr int four_rows = 8*4;

constexpr int ep_index_calc(Square sq) {
    if (sq >= halfway) {
        return sq - four_rows;
    } else {
        return sq - two_rows;
    }
}

U64 Board::zHash() const {
    U64 hash = castle_keys[this->castleFlags];

    for (Piece piece=p; piece <= K; ++piece) {
        U64 bb = this->bitboards[piece];
        while (bb) {
            int index = get_lsb_index_safe(bb);
            hash ^= piece_keys[piece][index];
            bb ^= 1ULL << index;
        }
    }

    if (this->enPassantSquare < 64) {
        hash ^= enpassant_keys[ep_index_calc(this->enPassantSquare)];
    }

    if (this->turn) {
        hash ^= side_key;
    }

    return hash;
}

void printBitBoard_stream(const U64 bitBoard, std::ostream& out) {
    for (int row = 7; row >= 0; --row) {
        out << row + 1 << "  ";
        for (int col = 0; col < 8; ++col) {
            int index = row * 8 + col;
            if (bitBoard & (1ULL << index)) {
                out << "1 ";
            } else {
                out << ". ";
            }
        }
        out << std::endl;
    }
    out << "\n   A B C D E F G H" << std::endl;
    out << bitBoard << std::endl;
}

void printBitBoard(U64 bitBoard) {
    printBitBoard_stream(bitBoard, std::cout);
}

void printBoard_stream(const Board &board, std::ostream& out) {
    for (int row = 7; row >= 0; --row) {
        out << row + 1 << "  ";
        for (int col = 0; col < 8; ++col) {
            int index = row * 8 + col;
            for (int piece = 0; piece != Last; ++piece) {
                if (board.bitboards[piece] & (1ULL << index)) {
                    out << unicode_pieces[piece] << " ";
                    break;
                }
                if (piece == Last-1) { // If no piece found, print empty square
                    out << ". ";
                }
            }
        }
        out << "\n";
    }
    out << "\n   A B C D E F G H\n";
    out << "Move: " << static_cast<int>(board.move) << "\n";
    out << "Castle Flags: ";
    const char castling_key[] = "KQkq";
    for (int i = 0; i < 4; ++i) {
        if ((board.castleFlags & 1 << (3-i)) != Castle_none) {
            out << castling_key[i];
        } else {
            out << "-";
        }
    }
    out << "\n";
    out << "En Passant Square: " << square_coords[board.enPassantSquare] << "\n";
    out << "Half Move Clock: " << static_cast<int>(board.halfMoveClock) << "\n";
    out << (board.turn ? "White to move" : "Black to move") << std::endl;
}

void printBoard(const Board &board) {
    printBoard_stream(board, std::cout);
}

constexpr U64 get_bishop_attacks(unsigned char square, U64 occupancy) {
    occupancy &= bishopPsudoAttackMasks[square];
    occupancy *= bishopMagicNumbers[square];
    occupancy >>= 64 - 9;
    return bishopAttackMasks[square][occupancy];
}

constexpr U64 get_rook_attacks(unsigned char square, U64 occupancy) {
    occupancy &= rookPsudoAttackMasks[square];
    occupancy *= rookMagicNumbers[square];
    occupancy >>= 64 - 12;
    return rookAttackMasks[square][occupancy];
}

constexpr U64 get_queen_attacks(unsigned char square, U64 occupancy) {
    return get_bishop_attacks(square, occupancy) | get_rook_attacks(square, occupancy);
}

constexpr U64 get_quiet_pawn_moves(unsigned char square, U64 occupancy, bool side) {
    int shift = side * 16 - 8;

    // 0 if next pawn square, (square + 8), is blocked
    // 1 if it is free
    U64 next_square_blocked = 1ULL - (1ULL & (occupancy >> (square + shift)));
    return next_square_blocked * (pawnPushMasks[side][square] & ~occupancy);
}

// is square attacked by side
constexpr bool is_square_attacked(const Board &board, unsigned char square, bool side) {
    // if a black pawn was on square then the two spaces it attacks are where
    // that square could be attacked from by white pawns
    return (pawnAttackMasks[!side][square] & board.bitboards[piece_select(p, side)])
        || (knightAttackMasks[square] & board.bitboards[piece_select(n, side)])
        || (get_bishop_attacks(square, board.allPieces)
            & (board.bitboards[piece_select(b, side)] | board.bitboards[piece_select(q, side)]))
        || (get_rook_attacks(square, board.allPieces)
            & (board.bitboards[piece_select(r, side)] | board.bitboards[piece_select(q, side)]))
        || (kingAttackMasks[square] & board.bitboards[piece_select(k, side)]);
}

template<bool Color>
void generate_pawn_moves(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(p, Color);

    U64 p_bb = board.bitboards[piece];
    int source_sq, target_sq, cur_move;
    while (p_bb) {
        source_sq = get_lsb_index(p_bb);

        bool not_promoting = source_sq > H2;
        if (Color == WHITE) {
            not_promoting = source_sq < A7;
        }
        
        U64 attacks = pawnAttackMasks[Color][source_sq];
        
        U64 valid_attack_spaces = board.coloredPieces[!Color];
        if (board.enPassantSquare < 64) {
            valid_attack_spaces |= 1ULL << board.enPassantSquare;
        }
        attacks &= valid_attack_spaces;

        int move = source_sq | (piece << PIECE_SHIFT);

        U64 pushes = get_quiet_pawn_moves(source_sq, board.allPieces, Color);

        // extract core while loop and make generate pawn attacks and pushes separate
        move |= CAPTURE_FLAG;
        while (attacks) {
            target_sq = get_lsb_index(attacks);
            cur_move = move | (target_sq << TARGET_SHIFT);

            if (not_promoting) {
                //                               Enpassant FLag
                int enpassant_flag = (board.enPassantSquare == target_sq) << ENPASSANT_SHIFT;
                move_list.emplace_back(cur_move | enpassant_flag);
            } else {
                //                               Promotion
                move_list.emplace_back(cur_move | (piece_select(q, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(b, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(n, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(r, Color) << PROMOTION_SHIFT));
            }

            attacks ^= 1ULL << target_sq;
        }

        move ^= CAPTURE_FLAG;
        while (pushes) {
            target_sq = get_lsb_index(pushes);
            cur_move = move | (target_sq << 6);

            if (not_promoting) {
                //                      Double Pawn FLag
                if (Color == WHITE) {
                    cur_move |= ((target_sq == source_sq + 16) << DOUBLE_SHIFT);
                } else {
                    cur_move |= ((target_sq == source_sq - 16) << DOUBLE_SHIFT);
                }
                
                move_list.emplace_back(cur_move);
            } else {
                //                               Promotion
                move_list.emplace_back(cur_move | (piece_select(q, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(b, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(n, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(r, Color) << PROMOTION_SHIFT));
            }

            pushes ^= (1ULL << target_sq);
        }
        

        p_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_knight_moves(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(n, Color);

    U64 kn_bb = board.bitboards[piece];
    while (kn_bb) {
        int source_sq = get_lsb_index(kn_bb);

        U64 attacks = knightAttackMasks[source_sq] & ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            move_list.emplace_back(source_sq, target_sq, piece, p, capture_flag, 0, 0, 0);

            attacks ^= 1ULL << target_sq;
        }
        kn_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_bishop_moves(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(b, Color);

    U64 b_bb = board.bitboards[piece];
    while (b_bb) {
        int source_sq = get_lsb_index(b_bb);

        U64 attacks = get_bishop_attacks(source_sq, board.allPieces);
        attacks &= ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            move_list.emplace_back(source_sq, target_sq, piece, p, capture_flag, 0, 0, 0);

            attacks ^= 1ULL << target_sq;
        }
        b_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_rook_moves(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(r, Color);

    U64 r_bb = board.bitboards[piece];
    while (r_bb) {
        int source_sq = get_lsb_index(r_bb);

        U64 attacks = get_rook_attacks(source_sq, board.allPieces);
        attacks &= ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            move_list.emplace_back(source_sq, target_sq, piece, p, capture_flag, 0, 0, 0);

            attacks ^= 1ULL << target_sq;
        }
        r_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_queen_moves(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(q, Color);

    U64 q_bb = board.bitboards[piece];
    while (q_bb) {
        int source_sq = get_lsb_index(q_bb);

        U64 attacks = get_bishop_attacks(source_sq, board.allPieces);
        attacks |= get_rook_attacks(source_sq, board.allPieces);
        attacks &= ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            move_list.emplace_back(source_sq, target_sq, piece, p, capture_flag, 0, 0, 0);

            attacks ^= 1ULL << target_sq;
        }
        q_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_king_moves(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(k, Color);

    U64 k_bb = board.bitboards[piece];
    int source_sq = get_lsb_index_safe(k_bb);  // undefined behavior if no king on board
    U64 attacks = kingAttackMasks[source_sq];
    attacks &= ~board.coloredPieces[Color];

    while (attacks) {
        int target_sq = get_lsb_index(attacks);

        bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
        move_list.emplace_back(source_sq, target_sq, piece, p, capture_flag, 0, 0, 0);

        attacks ^= 1ULL << target_sq;
    }

    //  Castle_wk | Castle_wq | Castle_bk | Castle_bq;

    bool queenside_rights;
    bool no_blockers_queenside;
    bool kingside_rights;
    bool no_blockers_kingside;

    if (Color) {
        // queenside
        queenside_rights = board.castleFlags & Castle_wq;
        no_blockers_queenside = !(castle_wq_mask & board.allPieces);

        // kingside
        kingside_rights = board.castleFlags & Castle_wk;
        no_blockers_kingside = !(castle_wk_mask & board.allPieces);
    } else {
        // queenside
        queenside_rights = board.castleFlags & Castle_bq;
        no_blockers_queenside = !(castle_bq_mask & board.allPieces);

        // kingside
        kingside_rights = board.castleFlags & Castle_bk;
        no_blockers_kingside = !(castle_bk_mask & board.allPieces);
    }

    bool queenside = queenside_rights && no_blockers_queenside;
    bool kingside = kingside_rights && no_blockers_kingside;

    int offset = 0;
    if (!Color) {
        offset = 56;
    }

    if (queenside) {
        move_list.emplace_back(source_sq, 2 + offset, piece, p, 0, 0, 0, 1);
    }

    if (kingside) {
        move_list.emplace_back(source_sq, 6 + offset, piece, p, 0, 0, 0, 1);
    }
}


template<bool Color>
void generate_pawn_captures(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(p, Color);

    U64 p_bb = board.bitboards[piece];
    int source_sq, target_sq, cur_move;
    while (p_bb) {
        source_sq = get_lsb_index(p_bb);

        bool not_promoting = source_sq > H2;
        if (Color == WHITE) {
            not_promoting = source_sq < A7;
        }

        U64 attacks = pawnAttackMasks[Color][source_sq];

        U64 valid_attack_spaces = board.coloredPieces[!Color];
        if (board.enPassantSquare < 64) {
            valid_attack_spaces |= 1ULL << board.enPassantSquare;
        }
        attacks &= valid_attack_spaces;

        int move = source_sq | (piece << PIECE_SHIFT) | CAPTURE_FLAG;

        // extract core while loop and make generate pawn attacks and pushes separate
        while (attacks) {
            target_sq = get_lsb_index(attacks);
            cur_move = move | (target_sq << TARGET_SHIFT);

            if (not_promoting) {
                //                               Enpassant FLag
                int enpassant_flag = (board.enPassantSquare == target_sq) << ENPASSANT_SHIFT;
                move_list.emplace_back(cur_move | enpassant_flag);
            } else {
                //                               Promotion
                move_list.emplace_back(cur_move | (piece_select(q, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(b, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(n, Color) << PROMOTION_SHIFT));
                move_list.emplace_back(cur_move | (piece_select(r, Color) << PROMOTION_SHIFT));
            }

            attacks ^= 1ULL << target_sq;
        }

        p_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_knight_captures(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(n, Color);

    U64 kn_bb = board.bitboards[piece];
    while (kn_bb) {
        int source_sq = get_lsb_index(kn_bb);

        U64 attacks = knightAttackMasks[source_sq] & ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            if (capture_flag) {
                move_list.emplace_back(source_sq, target_sq, piece, p, 1, 0, 0, 0);
            }

            attacks ^= 1ULL << target_sq;
        }
        kn_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_bishop_captures(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(b, Color);

    U64 b_bb = board.bitboards[piece];
    while (b_bb) {
        int source_sq = get_lsb_index(b_bb);

        U64 attacks = get_bishop_attacks(source_sq, board.allPieces);
        attacks &= ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            if (capture_flag) {
                move_list.emplace_back(source_sq, target_sq, piece, p, 1, 0, 0, 0);
            }

            attacks ^= 1ULL << target_sq;
        }
        b_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_rook_captures(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(r, Color);

    U64 r_bb = board.bitboards[piece];
    while (r_bb) {
        int source_sq = get_lsb_index(r_bb);

        U64 attacks = get_rook_attacks(source_sq, board.allPieces);
        attacks &= ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            if (capture_flag) {
                move_list.emplace_back(source_sq, target_sq, piece, p, 1, 0, 0, 0);
            }

            attacks ^= 1ULL << target_sq;
        }
        r_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_queen_captures(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(q, Color);

    U64 q_bb = board.bitboards[piece];
    while (q_bb) {
        int source_sq = get_lsb_index(q_bb);

        U64 attacks = get_bishop_attacks(source_sq, board.allPieces);
        attacks |= get_rook_attacks(source_sq, board.allPieces);
        attacks &= ~board.coloredPieces[Color];

        while (attacks) {
            int target_sq = get_lsb_index(attacks);

            bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
            if (capture_flag) {
                move_list.emplace_back(source_sq, target_sq, piece, p, 1, 0, 0, 0);
            }

            attacks ^= 1ULL << target_sq;
        }
        q_bb ^= 1ULL << source_sq;
    }
}

template<bool Color>
void generate_king_captures(const Board &board, std::vector<Move> &move_list) {
    Piece piece = piece_select(k, Color);

    U64 k_bb = board.bitboards[piece];
    int source_sq = get_lsb_index_safe(k_bb);  // undefined behavior if no king on board
    U64 attacks = kingAttackMasks[source_sq];
    attacks &= ~board.coloredPieces[Color];

    while (attacks) {
        int target_sq = get_lsb_index(attacks);

        bool capture_flag = (board.coloredPieces[!Color] >> target_sq) & 1ULL;
        if (capture_flag) {
            move_list.emplace_back(source_sq, target_sq, piece, p, 1, 0, 0, 0);
        }

        attacks ^= 1ULL << target_sq;
    }
}

Move findUserMoveUnambiguous(ShortMove move, const Board &board) {
    int source = move.source;
    int dest = move.dest;
    int move_piece = 0;
    int capture = 0;
    int double_push = 0;
    int enpassant = 0;
    int castle = 0;

    if (board.allPieces & (1ULL << move.dest)) {
        capture = 1;
    }

    auto it = std::find_if(board.bitboards.cbegin(),
        board.bitboards.cend(),
        [move](U64 bitboard) {
            return bitboard & (1ULL << move.source);
    });
    move_piece = *it;

    if (move_piece == P && dest == source + two_rows) {
        double_push = 1;
    }
    if (move_piece == p && dest == source - two_rows) {
        double_push = 1;
    }

    if ((move_piece == P || move_piece == p) && dest == board.enPassantSquare) {
        enpassant = 1;
        capture = 1;
    }

    if (move_piece == K) {
        if (source == E1 && (dest == G1 || dest == C1)) {
            castle = 1;
        }
    }

    if (move_piece == k) {
        if (source == E8 && (dest == G8 || dest == C8)) {
            castle = 1;
        }
    }

    return Move(
        source,
        dest,
        move_piece,
        piece_select(move.promotion, board.turn),
        capture,
        double_push,
        enpassant,
        castle
    );
}

bool is_king_exposed(const Board &bd, bool side) {
    return is_square_attacked(
        bd,
        get_lsb_index(bd.bitboards[piece_select(k, side)]),
        !side
    );
}



void order_capture_first(std::vector<Move> &move_list) {
    std::partition(
        move_list.begin(),
        move_list.end(),
        [](Move move) { return move.get_capture_flag(); }
    );
}

int mvv_lva(const Board &board, Move move) {
    // enpassant?
    const auto bits = board.bitboards;
    int attacker = move.get_move_piece();
    int target_sq = move.get_move_target();

    const unsigned int start = attacker < 6 ? 6 : 0;

    auto it = std::find_if(
        bits.begin()+start,
        bits.begin()+start+6,
        [target_sq](auto b){ return (bool)(b & (1ULL << target_sq)); }
    );
    int victim = std::distance(bits.begin()+start, it);

    const int VIC_SCORE_MULT = 128 * MOVE_SORTING_SCALE;
    return victim * VIC_SCORE_MULT + VIC_SCORE_MULT + 5 - attacker + 6 - start;
}


void generate_moves(const Board &board, std::vector<Move> &move_list) {
    move_list.clear();

    if (board.turn) {
        generate_pawn_moves<WHITE>(board, move_list);
        generate_knight_moves<WHITE>(board, move_list);
        generate_bishop_moves<WHITE>(board, move_list);
        generate_rook_moves<WHITE>(board, move_list);
        generate_queen_moves<WHITE>(board, move_list);
        generate_king_moves<WHITE>(board, move_list);
    } else {
        generate_pawn_moves<BLACK>(board, move_list);
        generate_knight_moves<BLACK>(board, move_list);
        generate_bishop_moves<BLACK>(board, move_list);
        generate_rook_moves<BLACK>(board, move_list);
        generate_queen_moves<BLACK>(board, move_list);
        generate_king_moves<BLACK>(board, move_list);
    }
}

std::vector<Move> generate_moves(const Board &board) {
    std::vector<Move> move_list;
    move_list.reserve(32);
    generate_moves(board, move_list);
    return move_list;
}



// inefficient
void generate_legal_moves(const Board &board, std::vector<Move> &move_list) {
    generate_moves(board, move_list);
    unsigned int i = 0;
    while (i < move_list.size()) {
        Board temp_board = board;
        bool valid = temp_board.make_move(move_list[i]);
        if (valid) {
            i++;
        } else {
            move_list[i] = move_list[move_list.size()-1];
            move_list.pop_back();
        }
    }
}

std::vector<Move> generate_capture_moves(const Board &board) {
    std::vector<Move> move_list;
    move_list.reserve(8);

    if (board.turn) {
        generate_pawn_captures<WHITE>(board, move_list);
        generate_knight_captures<WHITE>(board, move_list);
        generate_bishop_captures<WHITE>(board, move_list);
        generate_rook_captures<WHITE>(board, move_list);
        generate_queen_captures<WHITE>(board, move_list);
        generate_king_captures<WHITE>(board, move_list);
    } else {
        generate_pawn_captures<BLACK>(board, move_list);
        generate_knight_captures<BLACK>(board, move_list);
        generate_bishop_captures<BLACK>(board, move_list);
        generate_rook_captures<BLACK>(board, move_list);
        generate_queen_captures<BLACK>(board, move_list);
        generate_king_captures<BLACK>(board, move_list);
    }

    return move_list;
}

IrreversableState::IrreversableState(const Board &board, Move move) noexcept {
    ep_square = board.enPassantSquare;
    half_move_clock = board.halfMoveClock;
    castling_rights = board.castleFlags;
    captured = Last;
    // TODO: could maybe put this part in make_move?
    if (!move.get_capture_flag()) {
        return;
    }
    int dest = move.get_move_target();
    for (Piece piece = p; piece < K; ++piece) {
        if (board.bitboards[piece] & (1ULL << dest)) {
            captured = piece;
            return;
        }
    }
}

bool Board::make_move(Move move) {
    int source_sq = move.get_move_source();
    int target_sq = move.get_move_target();
    int piece = move.get_move_piece();
    int promotion = move.get_promotion();
    bool capture = move.get_capture_flag();
    bool double_shift = move.get_double_push_flag();
    bool enpassant = move.get_enpassant_flag();
    bool castle = move.get_castle_flag();

    bool side = this->turn;

    // move piece on appropriate bitboard
    this->bitboards[piece] ^= (1ULL << source_sq) | (1ULL << target_sq);
    this->hash_key ^= piece_keys[piece][source_sq] ^ piece_keys[piece][target_sq];

    this->hash_key ^= castle_keys[this->castleFlags];
    this->castleFlags &= castling_rights[source_sq];

    this->halfMoveClock++;
    this->move += !side;

    if (capture) {
        // clear captured piece
        Piece start = piece_select(p, !side);

        U64 target = 1ULL << target_sq;
        U64 mask = ~target;
        for (Piece i=start; i < start+6; ++i) {
            if (this->bitboards[i] & target) {
                this->hash_key ^= piece_keys[i][target_sq];
                this->bitboards[i] &= mask;
                break;
            }
        }
        this->castleFlags &= castling_rights[target_sq];
        this->halfMoveClock = 0;
    }

    this->hash_key ^= castle_keys[this->castleFlags];

    if (piece == p || piece == P) {
        this->halfMoveClock = 0;
    }

    if (promotion) {
        // TODO: why am I using piece_select here? just use the variable piece
        Piece pawn_color = piece_select(p, side);
        this->bitboards[pawn_color] ^= 1ULL << target_sq;
        this->bitboards[promotion] ^= 1ULL << target_sq;
        this->hash_key ^= piece_keys[pawn_color][target_sq] ^ piece_keys[promotion][target_sq];
    }

    if (this->enPassantSquare < 64) {
        this->hash_key ^= enpassant_keys[ep_index_calc(this->enPassantSquare)];
    }

    if (double_shift) {
        this->enPassantSquare = static_cast<Square>((source_sq + target_sq) / 2);
        this->hash_key ^= enpassant_keys[ep_index_calc(this->enPassantSquare)];
    } else {
        this->enPassantSquare = No_Square;
    }

    if (enpassant) {
        Piece opp_piece = piece_select(p, !side);
        int taken_sq = target_sq + 8 - side*two_rows;
        this->bitboards[opp_piece] ^= 1ULL << taken_sq;
        this->hash_key ^= piece_keys[opp_piece][taken_sq];
    }

    bool king_danger_illegal = 0;

    if (castle) {
        switch (target_sq) {
        case C1:
            this->bitboards[R] ^= 1ULL | (1ULL << D1);
            this->hash_key ^= piece_keys[R][A1] ^ piece_keys[R][D1];

            king_danger_illegal = is_square_attacked(*this, D1, BLACK)
                                || is_square_attacked(*this, E1, BLACK);
            break;
        case G1:
            this->bitboards[R] ^= (1ULL << H1) | (1ULL << F1);
            this->hash_key ^= piece_keys[R][H1] ^ piece_keys[R][F1];

            king_danger_illegal = is_square_attacked(*this, F1, BLACK)
                                || is_square_attacked(*this, E1, BLACK);
            break;
        case C8:
            this->bitboards[r] ^= (1ULL << A8) | (1ULL << D8);
            this->hash_key ^= piece_keys[r][A8] ^ piece_keys[r][D8];

            king_danger_illegal = is_square_attacked(*this, D8, WHITE)
                                || is_square_attacked(*this, E8, WHITE);
            break;
        case G8:
            this->bitboards[r] ^= (1ULL << H8) | (1ULL << F8);
            this->hash_key ^= piece_keys[r][H8] ^ piece_keys[r][F8];

            king_danger_illegal = is_square_attacked(*this, F8, WHITE)
                                || is_square_attacked(*this, E8, WHITE);
            break;
        
        default:
            move.print_move();
            printBoard(*this);
            assert(false);             // catch in debug
            __builtin_unreachable();   // optimize in release
        }
    }

    this->coloredPieces[BLACK] = this->bitboards[p]
                               | this->bitboards[r]
                               | this->bitboards[n]
                               | this->bitboards[b]
                               | this->bitboards[q]
                               | this->bitboards[k];

    this->coloredPieces[WHITE] = this->bitboards[P]
                               | this->bitboards[R]
                               | this->bitboards[N]
                               | this->bitboards[B]
                               | this->bitboards[Q]
                               | this->bitboards[K];


    this->allPieces = this->coloredPieces[BLACK] | this->coloredPieces[WHITE];
    this->turn ^= 1;
    this->hash_key ^= side_key;

    if (king_danger_illegal) {
        return false;
    }

    return !is_king_exposed(*this, side);
}

void Board::unmake_move(Move move, IrreversableState state) {
    int source_sq = move.get_move_source();
    int target_sq = move.get_move_target();
    int piece = move.get_move_piece();
    int promotion = move.get_promotion();
    bool capture = move.get_capture_flag();
    bool double_shift = move.get_double_push_flag();
    bool enpassant = move.get_enpassant_flag();
    bool castle = move.get_castle_flag();

    turn ^= 1;
    hash_key ^= side_key;
    bool side = turn;

    // move piece on appropriate bitboard
    bitboards[piece] ^= (1ULL << source_sq) | (1ULL << target_sq);
    hash_key ^= piece_keys[piece][source_sq] ^ piece_keys[piece][target_sq];

    hash_key ^= castle_keys[castleFlags];
    castleFlags = state.castling_rights;
    hash_key ^= castle_keys[castleFlags];

    halfMoveClock = state.half_move_clock;
    this->move -= !side;

    if (capture && !enpassant) {
        bitboards[state.captured] |= (1ULL << target_sq);
        hash_key ^= piece_keys[state.captured][target_sq];
    }

    if (promotion) {
        bitboards[piece] ^= 1ULL << target_sq;
        bitboards[promotion] ^= 1ULL << target_sq;
        hash_key ^= piece_keys[piece][target_sq] ^ piece_keys[promotion][target_sq];
    }

    if (double_shift) {
        hash_key ^= enpassant_keys[ep_index_calc(enPassantSquare)];
    }

    enPassantSquare = state.ep_square;

    if (enPassantSquare < 64) {
        hash_key ^= enpassant_keys[ep_index_calc(enPassantSquare)];
    }

    if (enpassant) {
        Piece opp_piece = piece_select(p, !side);
        int taken_sq = target_sq + 8 - side*two_rows;
        bitboards[opp_piece] ^= 1ULL << taken_sq;
        hash_key ^= piece_keys[opp_piece][taken_sq];
    }

    if (castle) {
        switch (target_sq) {
        case C1:
            bitboards[R] ^= 1ULL | (1ULL << D1);
            hash_key ^= piece_keys[R][A1] ^ piece_keys[R][D1];
            break;
        case G1:
            bitboards[R] ^= (1ULL << H1) | (1ULL << F1);
            hash_key ^= piece_keys[R][H1] ^ piece_keys[R][F1];
            break;
        case C8:
            bitboards[r] ^= (1ULL << A8) | (1ULL << D8);
            hash_key ^= piece_keys[r][A8] ^ piece_keys[r][D8];
            break;
        case G8:
            bitboards[r] ^= (1ULL << H8) | (1ULL << F8);
            hash_key ^= piece_keys[r][H8] ^ piece_keys[r][F8];
            break;
        
        default:
            assert(false);             // catch in debug
            __builtin_unreachable();   // optimize in release
        }
    }

    coloredPieces[BLACK] = bitboards[p]
                               | bitboards[r]
                               | bitboards[n]
                               | bitboards[b]
                               | bitboards[q]
                               | bitboards[k];

    coloredPieces[WHITE] = bitboards[P]
                               | bitboards[R]
                               | bitboards[N]
                               | bitboards[B]
                               | bitboards[Q]
                               | bitboards[K];


    allPieces = coloredPieces[BLACK] | coloredPieces[WHITE];
}

bool Board::make_move_safe(Move move, std::vector<IrreversableState> &state_stack) {
    state_stack.emplace_back(*this, move);
    bool king_safe = make_move(move);
    if (king_safe) {
        return true;
    }
    unmake_move(move, state_stack.back());
    state_stack.pop_back();
    return false;
}

void make_null_move(Board &board) {
    board.move += !board.turn;
    board.turn ^= 1;
    board.hash_key ^= side_key;

    if (board.enPassantSquare < 64) {
        board.hash_key ^= enpassant_keys[ep_index_calc(board.enPassantSquare)];
        board.enPassantSquare = No_Square;
    }
}

void unmake_null_move(Board &board, IrreversableState state) {
    board.turn ^= 1;
    board.move -= !board.turn;
    board.hash_key ^= side_key;

    // restore enpassant
    board.enPassantSquare = state.ep_square;
    if (board.enPassantSquare < 64) {
        board.hash_key ^= enpassant_keys[ep_index_calc(board.enPassantSquare)];
    }
}


constexpr std::array<int, 12> MATERIAL_SCORE = {
    -100,     // black pawn
    -320,     // black knight
    -350,     // black bishop
    -500,     // black rook
    -900,    // black queen
    -10000,   // black king
    100,      // white pawn
    320,      // white knight
    350,      // white bishop
    500,      // white rook
    900,     // white queen
    10000,    // white king
};


constexpr std::array<char, 64> PAWN_SQUARES = {
    0,  0,  0,  0,  0,  0,  0,  0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
    5,  5, 10, 25, 25, 10,  5,  5,
    0,  0,  0, 20, 20,  0,  0,  0,
    5, -5,-10,  0,  0,-10, -5,  5,
    5, 10, 10,-20,-20, 10, 10,  5,
    0,  0,  0,  0,  0,  0,  0,  0
};
constexpr std::array<char, 64> ROOK_SQUARES = {
    0,  0,  0,  0,  0,  0,  0,  0,
    5, 10, 10, 10, 10, 10, 10,  5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    0,  0,  0,  5,  5,  0,  0,  0
};
constexpr std::array<char, 64> KNIGHT_SQUARES = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50
};
constexpr std::array<char, 64> BISHOP_SQUARES = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20,
};
constexpr std::array<char, 64> QUEEN_SQUARES = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
    -5,  0,  5,  5,  5,  5,  0, -5,
    0,  0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};
constexpr std::array<char, 64> KING_SQUARES = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
    20, 20,  0,  0,  0,  0, 20, 20,
    20, 30, 10,  0,  0, 10, 30, 20
};

constexpr std::array<std::array<char, 64>, 6> PIECE_SQUARES = {
    PAWN_SQUARES,
    KNIGHT_SQUARES,
    BISHOP_SQUARES,
    ROOK_SQUARES,
    QUEEN_SQUARES,
    KING_SQUARES
};

constexpr int flip(int square) {
    return square ^ 56;
}


int evaluate(const Board &board) {
    int total = 0;
    bool side = board.turn;
    int sign = side * 2 - 1;

    
    for (Piece piece=p; piece<=k; ++piece) {
        U64 bb = board.bitboards[piece];

        while (bb) {
            int square = get_lsb_index(bb);
            bb ^= 1ULL << square;
            total += MATERIAL_SCORE[piece];

            total -= PIECE_SQUARES[piece][square];
        }
    }

    for (Piece piece=P; piece<=K; ++piece) {
        U64 bb = board.bitboards[piece];

        while (bb) {
            int square = get_lsb_index(bb);
            bb ^= 1ULL << square;
            total += MATERIAL_SCORE[piece];

            square = flip(square);
            total += PIECE_SQUARES[piece-6][square];
        }
    }

    // int stage = 12000-white_total;
    // int cap = stage < 0 ? stage : 0;
    // int min = cap > 5000 ? cap : 5000;

    // if (side) {
    //     total += 40;
    // }


    // for negamax posative means good, negative means bad, for both players
    return total * sign;
}



void printAllAttackedSquares_stream(const Board &board, bool side, std::ostream& out) {
    for (int row = 7; row >= 0; --row) {
        out << row + 1 << "  ";
        for (int col = 0; col < 8; ++col) {
            int index = row * 8 + col;
            if (is_square_attacked(board, index, side)) {
                out << "X ";
            } else {
                out << ". ";
            }
        }
        out << std::endl;
    }
    out << "\n   A B C D E F G H" << std::endl;
}

void printAllAttackedSquares(const Board &board, bool side) {
    printAllAttackedSquares_stream(board, side, std::cout);
}



void print_attack_tables() {
    //U64 blockers = (1ULL << E2) | (1ULL << E6) | (1ULL << E5);
    U64 blockers = (1ULL << G2) | (1ULL << E6) | (1ULL << D5);

    printBitBoard(get_bishop_attacks(E4, blockers));
}

