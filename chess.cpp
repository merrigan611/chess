//
//  chess.cpp
//  chess
//
//  Created by Jack Francis Merrigan on 12/14/26.
//

#include "chess.hpp"

chess::chess(){
    setupBoard();
}

static int sign(int v) { return (v > 0) - (v < 0); }

static Color opposite(Color c) {
    return c == Color::White ? Color::Black : Color::White;
}

void chess::setupBoard() {
    board.clear();
    board.resize(SIZE);
    for (auto& row : board) row.resize(SIZE);   // all nullptr = empty
    
    // back rank (row 0 = white's side)
    board[0][0] = std::make_unique<rook>(Color::White);
    board[0][1] = std::make_unique<knight>(Color::White);
    board[0][2] = std::make_unique<bishop>(Color::White);
    board[0][3] = std::make_unique<queen>(Color::White);
    board[0][4] = std::make_unique<king>(Color::White);
    board[0][5] = std::make_unique<bishop>(Color::White);
    board[0][6] = std::make_unique<knight>(Color::White);
    board[0][7] = std::make_unique<rook>(Color::White);
    
    for (int x = 0; x < SIZE; x++)
        board[1][x] = std::make_unique<pawn>(Color::White);
    
    board[7][0] = std::make_unique<rook>(Color::Black);
    board[7][1] = std::make_unique<knight>(Color::Black);
    board[7][2] = std::make_unique<bishop>(Color::Black);
    board[7][3] = std::make_unique<queen>(Color::Black);
    board[7][4] = std::make_unique<king>(Color::Black);
    board[7][5] = std::make_unique<bishop>(Color::Black);
    board[7][6] = std::make_unique<knight>(Color::Black);
    board[7][7] = std::make_unique<rook>(Color::Black);
    
    for (int x = 0; x < SIZE; x++)
        board[6][x] = std::make_unique<pawn>(Color::Black);
    turn = Color::White;
}

void chess::printBoard() const {
    for (size_t i = 0; i < board.size(); i++) {
        for (size_t j = 0; j < board[i].size(); j++) {
            if (board[i][j]) {
                char s = board[i][j]->symbol;
                if (board[i][j]->color == Color::Black) {
                    s = std::tolower(s);
                }
                std::cout << s << ' ';
            }
            else{
                std::cout << ". ";
            }
        }
        std::cout<< '\n';
    }
}

bool chess::parseMove(const std::string& input,
                      int& fx, int& fy, int& tx, int& ty) const {
    // Remove spaces so both "e2 e4" and "e2e4" work.
    std::string s;
    for (char ch : input) {
        if (!std::isspace(static_cast<unsigned char>(ch))) s += ch;
    }
    if (s.size() != 4) return false;

    fx = std::tolower(static_cast<unsigned char>(s[0])) - 'a';
    fy = s[1] - '1';
    tx = std::tolower(static_cast<unsigned char>(s[2])) - 'a';
    ty = s[3] - '1';

    return inBounds(fx, fy) && inBounds(tx, ty);
}

// ---------------------------------------------------------------------------
// Validation
// ---------------------------------------------------------------------------
bool chess::inBounds(int x, int y) const {
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE;
}

// Checks every square strictly between (fx,fy) and (tx,ty).
// Only call this for straight or diagonal moves.
bool chess::isPathClear(int fx, int fy, int tx, int ty) const {
    int sx = sign(tx - fx);
    int sy = sign(ty - fy);
    int x = fx + sx;
    int y = fy + sy;
    while (x != tx || y != ty) {
        if (board[y][x]) return false;
        x += sx;
        y += sy;
    }
    return true;
}

// Shape + path + target is not your own piece. Does NOT check for check.
bool chess::isPseudoLegal(int fx, int fy, int tx, int ty) const {
    if (!inBounds(fx, fy) || !inBounds(tx, ty)) return false;
    if (fx == tx && fy == ty) return false;

    const piece* p = board[fy][fx].get();
    if (!p) return false;

    const piece* target = board[ty][tx].get();
    if (target && target->color == p->color) return false;   // can't capture own piece

    bool isCapture = (target != nullptr);
    if (!p->canMove(fx, fy, tx, ty, isCapture)) return false;

    if (p->isSliding() && !isPathClear(fx, fy, tx, ty)) return false;

    // Pawn double step must not jump over a piece.
    if (p->symbol == 'P' && abs(ty - fy) == 2 && !isPathClear(fx, fy, tx, ty)) return false;

    return true;
}

// Pseudo legal AND your own king is not in check afterward.
bool chess::isLegalMove(Color c, int fx, int fy, int tx, int ty) {
    if (!inBounds(fx, fy) || !inBounds(tx, ty)) return false;

    const piece* p = board[fy][fx].get();
    if (!p || p->color != c) return false;
    if (!isPseudoLegal(fx, fy, tx, ty)) return false;

    // Try the move, test for check, then undo it.
    bool hadMoved = p->hasMoved;                       // movePiece changes this
    std::unique_ptr<piece> captured = movePiece(fx, fy, tx, ty);
    bool ok = !isInCheck(c);
    undoMove(fx, fy, tx, ty, std::move(captured));
    board[fy][fx]->hasMoved = hadMoved;                // restore it

    return ok;
}

// ---------------------------------------------------------------------------
// Executing moves
// ---------------------------------------------------------------------------
std::unique_ptr<piece> chess::movePiece(int fx, int fy, int tx, int ty) {
    std::unique_ptr<piece> captured = std::move(board[ty][tx]);   // may be nullptr
    board[ty][tx] = std::move(board[fy][fx]);                     // (fx,fy) becomes nullptr
    board[ty][tx]->hasMoved = true;
    return captured;
}

void chess::undoMove(int fx, int fy, int tx, int ty, std::unique_ptr<piece> captured) {
    board[fy][fx] = std::move(board[ty][tx]);
    board[ty][tx] = std::move(captured);
}

// Automatically promotes to a queen when a pawn reaches the last row.
void chess::promotePawn(int x, int y) {
    const piece* p = board[y][x].get();
    if (!p || p->symbol != 'P') return;

    int lastRow = (p->color == Color::White) ? SIZE - 1 : 0;
    if (y != lastRow) return;

    Color c = p->color;                       // save before the pawn is destroyed
    board[y][x] = std::make_unique<queen>(c);
    board[y][x]->hasMoved = true;
}

void chess::switchTurn() {
    turn = opposite(turn);
}

// ---------------------------------------------------------------------------
// Game state
// ---------------------------------------------------------------------------
std::pair<int, int> chess::findKing(Color c) const {
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            const piece* p = board[y][x].get();
            if (p && p->symbol == 'K' && p->color == c) return {x, y};
        }
    }
    return {-1, -1};
}

bool chess::isSquareAttacked(int x, int y, Color by) const {
    for (int sy = 0; sy < SIZE; sy++) {
        for (int sx = 0; sx < SIZE; sx++) {
            const piece* p = board[sy][sx].get();
            if (!p || p->color != by) continue;

            if (p->symbol == 'P') {
                // Pawns attack diagonally, even onto an empty square.
                int dir = (by == Color::White) ? 1 : -1;
                if (abs(x - sx) == 1 && y - sy == dir) return true;
            } else if (isPseudoLegal(sx, sy, x, y)) {
                return true;
            }
        }
    }
    return false;
}

bool chess::isInCheck(Color c) const {
    std::pair<int, int> k = findKing(c);
    if (k.first == -1) return false;
    return isSquareAttacked(k.first, k.second, opposite(c));
}

bool chess::hasLegalMoves(Color c) {
    for (int fy = 0; fy < SIZE; fy++) {
        for (int fx = 0; fx < SIZE; fx++) {
            if (!board[fy][fx] || board[fy][fx]->color != c) continue;
            for (int ty = 0; ty < SIZE; ty++) {
                for (int tx = 0; tx < SIZE; tx++) {
                    if (isLegalMove(c, fx, fy, tx, ty)) return true;
                }
            }
        }
    }
    return false;
}

bool chess::isCheckmate(Color c) {
    return isInCheck(c) && !hasLegalMoves(c);
}

bool chess::isStalemate(Color c) {
    return !isInCheck(c) && !hasLegalMoves(c);
}

// ---------------------------------------------------------------------------
// Main loop
// ---------------------------------------------------------------------------
void chess::run() {
    while (true) {
        printBoard();

        if (isCheckmate(turn)) {
            std::cout << "\nCheckmate! "
                      << (turn == Color::White ? "Black" : "White") << " wins.\n";
            break;
        }
        if (isStalemate(turn)) {
            std::cout << "\nStalemate. It's a draw.\n";
            break;
        }
        if (isInCheck(turn)) std::cout << "\nCheck!\n";

        std::cout << "\n" << (turn == Color::White ? "White" : "Black")
                  << " to move (example: e2 e4, or q to quit): ";

        std::string line;
        if (!std::getline(std::cin, line)) break;       // input closed
        if (line == "q" || line == "quit") break;

        int fx, fy, tx, ty;
        if (!parseMove(line, fx, fy, tx, ty)) {
            std::cout << "Couldn't read that. Use something like e2 e4.\n";
            continue;
        }
        if (!isLegalMove(turn, fx, fy, tx, ty)) {
            std::cout << "That move isn't legal.\n";
            continue;
        }

        movePiece(fx, fy, tx, ty);
        promotePawn(tx, ty);
        switchTurn();
    }
}
