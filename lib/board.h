#pragma once

#include <cstdint>
#include <ostream>
#include <vector>
#include <array>

// FEN dedug positions
inline constexpr const char *empty_board = "8/8/8/8/8/8/8/8 w - - 0 1";
inline constexpr const char *start_position = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 ";
// inline const char *tricky_position = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1 ";
// inline const char *killer_position = "rnbqkb1r/pp1p1pPp/8/2p1pP2/1P1P4/3P3P/P1P1P3/RNBQKBNR w KQkq e6 0 1";
// inline const char *cmk_position = "r2q1rk1/ppp2ppp/2n1bn2/2b1p3/3pP3/3P1NPP/PPP1NPB1/R1BQ1RK1 b - - 0 9 ";


constexpr bool BLACK = false;
constexpr bool WHITE = true;
enum Square : uint8_t {
    A1 = 0, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8, No_Square
};

inline constexpr const char *square_coords[] = {
    "A1", "B1", "C1", "D1", "E1", "F1", "G1", "H1",
    "A2", "B2", "C2", "D2", "E2", "F2", "G2", "H2",
    "A3", "B3", "C3", "D3", "E3", "F3", "G3", "H3",
    "A4", "B4", "C4", "D4", "E4", "F4", "G4", "H4",
    "A5", "B5", "C5", "D5", "E5", "F5", "G5", "H5",
    "A6", "B6", "C6", "D6", "E6", "F6", "G6", "H6",
    "A7", "B7", "C7", "D7", "E7", "F7", "G7", "H7",
    "A8", "B8", "C8", "D8", "E8", "F8", "G8", "H8", "NONE"
};

enum Piece : uint8_t {
    p, n, b, r, q, k,  // Black pieces
    P, N, B, R, Q, K,  // White pieces
    Last
};

constexpr Piece operator+(Piece p, int n) {
    return static_cast<Piece>(uint8_t(p) + n);
}

constexpr Piece& operator++(Piece &p) {
    return p = p + 1;
}

inline constexpr const char ascii_pieces[] = "pnbrqkPNBRQK";
inline constexpr const char *unicode_pieces[12] = {
    "♙", "♘", "♗", "♖", "♕", "♔",
    "♟", "♞", "♝", "♜", "♛", "♚"};


constexpr int TARGET_SHIFT = 6;
constexpr int PIECE_SHIFT = 12;
constexpr int PROMOTION_SHIFT = 16;
constexpr int CAPTURE_SHIFT = 20;
constexpr int DOUBLE_SHIFT = 21;
constexpr int ENPASSANT_SHIFT = 22;
constexpr int CASTLE_SHIFT = 23;

constexpr int CAPTURE_FLAG = 0x100000;
constexpr int DOUBLE_PUSH_FLAG = 0x200000;
constexpr int ENPASSANT_FLAG = 0x400000;
constexpr int CASTLE_FLAG = 0x800000;

struct Move {
    uint32_t m;

    Move() = default;
    constexpr explicit Move(uint32_t x) noexcept : m(x) {}
    /*
    Moves
    0000 0000 0000 0000 0011 1111 Source square
    0000 0000 0000 1111 1100 0000 Target square
    0000 0000 1111 0000 0000 0000 Piece
    0000 1111 0000 0000 0000 0000 Promotion Piece
    0001 0000 0000 0000 0000 0000 Capture flag
    0010 0000 0000 0000 0000 0000 Double push flag
    0100 0000 0000 0000 0000 0000 Enpassant flag
    1000 0000 0000 0000 0000 0000 Castle flag
    */
    constexpr Move(int source,
            int target,
            int piece,
            int promotion,
            int capture,
            int double_push,
            int enpassant,
            int castle) noexcept : m(source
            | (target << TARGET_SHIFT)
            | (piece << PIECE_SHIFT)
            | (promotion << PROMOTION_SHIFT)
            | (capture << CAPTURE_SHIFT)
            | (double_push << DOUBLE_SHIFT)
            | (enpassant << ENPASSANT_SHIFT)
            | (castle << CASTLE_SHIFT))
        {}

    constexpr int get_move_source() const {
        const int source_mask = 0x3F;
        return m & source_mask;
    }

    constexpr int get_move_target() const {
        const int target_mask = 0xFC0;
        return (m & target_mask) >> TARGET_SHIFT;
    }

    constexpr int get_move_piece() const {
        const int piece_mask = 0xF000;
        return (m & piece_mask) >> PIECE_SHIFT;
    }

    constexpr int get_promotion() const {
        const int promotion_mask = 0xF0000;
        return (m & promotion_mask) >> PROMOTION_SHIFT;
    }

    constexpr int get_capture_flag() const {
        return m & CAPTURE_FLAG;
    }

    constexpr int get_double_push_flag() const {
        return m & DOUBLE_PUSH_FLAG;
    }

    constexpr int get_enpassant_flag() const {
        return m & ENPASSANT_FLAG;
    }

    constexpr int get_castle_flag() const {
        return m & CASTLE_FLAG;
    }

    constexpr bool operator==(const Move &rhs) const {
        return m == rhs.m;
    }

    constexpr bool operator<(const Move &rhs) const {
        return m < rhs.m;
    }

    operator bool() const {
        return bool(m);
    }

    void print_move() const;
    void print_move_full() const;
    std::string format() const;
    std::string format_uci() const;
};

struct IrreversableState;

class Board {
  public:
    std::array<uint64_t, 12> bitboards;
    std::array<uint64_t, 2> coloredPieces;
    uint64_t allPieces = 0;
    uint64_t hash_key = 0;
    uint8_t move;
    Square enPassantSquare = No_Square;
    uint8_t halfMoveClock;  //  draw claimable at 100, forced at 150
    uint8_t castleFlags;
    // turn: true for white, false for black
    bool turn;

    Board() noexcept;

    // Constructor to initialize from a FEN string
    Board(const char *str);

    bool operator==(const Board) const;
    
    constexpr int ply() const {
        return move * 2 + !turn;
    }

    uint64_t zHash() const;
    bool make_move(Move move);
    void unmake_move(Move move, IrreversableState state);
    bool make_move_safe(Move move, std::vector<IrreversableState> &state_stack);
};

struct IrreversableState {
    Square ep_square;
    uint8_t half_move_clock;
    uint8_t castling_rights;
    Piece captured;

    IrreversableState() = default;
    IrreversableState(const Board &board, Move move) noexcept;
};

struct ShortMove {
    Square source = A1;
    Square dest = A1;
    Piece promotion = p;
};

Move findUserMoveUnambiguous(ShortMove move, const Board &board);

void print_move_list(const std::vector<Move> &move_list);


void printBitBoard_stream(uint64_t bitBoard, std::ostream& out);
void printBitBoard(uint64_t bitBoard);

void printBoard_stream(const Board &board, std::ostream& out);
void printBoard(const Board &board);


constexpr uint64_t get_bishop_attacks(unsigned char square, uint64_t occupancy);
constexpr uint64_t get_rook_attacks(unsigned char square, uint64_t occupancy);
constexpr uint64_t get_queen_attacks(unsigned char square, uint64_t occupancy);
constexpr uint64_t get_quiet_pawn_moves(unsigned char square, uint64_t occupancy, int side);

constexpr bool is_square_attacked(const Board &board, unsigned char square, bool side);

bool is_king_exposed(const Board &bd, bool side);

void order_capture_first(std::vector<Move> &move_list);


constexpr int MOVE_SORTING_SCALE = 128;

int mvv_lva(const Board &board, Move move);

//int score_move(const Board &board, int move);

//void sort_moves(const Board &board, std::vector<int> &move_list);

void generate_moves(const Board &board, std::vector<Move> &move_list);
std::vector<Move> generate_moves(const Board &board);
std::vector<Move> generate_capture_moves(const Board &board);

void generate_legal_moves(const Board &board, std::vector<Move> &move_list);

void make_null_move(Board &board);
void unmake_null_move(Board &board, IrreversableState state);

int evaluate(const Board &board);

void printAllAttackedSquares(const Board &board, bool side);

void generate_attack_table_h_file();
