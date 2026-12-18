//
//  chess.hpp
//  chess
//
//  Created by Jack Francis Merrigan on 12/14/26.
//

#ifndef chess_hpp
#define chess_hpp

#include <stdio.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <utility>

#include <vector>
#include <string>
#include <memory>
#include <utility>
#include <cstdlib>   // abs

enum class Color { White, Black };

struct piece;
using Board = std::vector<std::vector<std::unique_ptr<piece>>>;

// Pieces only check the SHAPE of a move (for example, a rook moves in a
// straight line). The chess class checks things that depend on the board
// (blocked paths, own pieces, check).
struct piece {
    char symbol;
    Color color;
    bool hasMoved = false;

    explicit piece(Color c) : color(c) {}
    virtual ~piece() = default;

    // isCapture = true if the target square has an enemy piece.
    // Only pawns need it, the other pieces ignore it.
    virtual bool canMove(int fromX, int fromY, int toX, int toY, bool isCapture) const = 0;

    // Rook, bishop and queen slide, so the path must be clear.
    virtual bool isSliding() const { return false; }
};

struct pawn : piece {
    explicit pawn(Color c) : piece(c) { symbol = 'P'; }

    bool canMove(int fromX, int fromY, int toX, int toY, bool isCapture) const override {
        int dir = (color == Color::White) ? 1 : -1;   // white moves up, black moves down
        int dx = toX - fromX;
        int dy = toY - fromY;

        if (isCapture) return abs(dx) == 1 && dy == dir;   // diagonal capture
        if (dx != 0) return false;                         // otherwise stay in the same column
        if (dy == dir) return true;                        // one step
        return !hasMoved && dy == 2 * dir;                 // two steps on first move
    }
};

struct king : piece {
    explicit king(Color c) : piece(c) { symbol = 'K'; }

    bool canMove(int fromX, int fromY, int toX, int toY, bool isCapture) const override {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        return (dx != 0 || dy != 0) && dx <= 1 && dy <= 1;
    }
};

struct queen : piece {
    explicit queen(Color c) : piece(c) { symbol = 'Q'; }

    bool canMove(int fromX, int fromY, int toX, int toY, bool isCapture) const override {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        if (dx == 0 && dy == 0) return false;
        return dx == dy || dx == 0 || dy == 0;
    }
    bool isSliding() const override { return true; }
};

struct bishop : piece {
    explicit bishop(Color c) : piece(c) { symbol = 'B'; }

    bool canMove(int fromX, int fromY, int toX, int toY, bool isCapture) const override {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        return dx == dy && dx != 0;
    }
    bool isSliding() const override { return true; }
};

struct knight : piece {
    explicit knight(Color c) : piece(c) { symbol = 'N'; }

    bool canMove(int fromX, int fromY, int toX, int toY, bool isCapture) const override {
        int dx = abs(toX - fromX);
        int dy = abs(toY - fromY);
        return (dx == 1 && dy == 2) || (dx == 2 && dy == 1);
    }
};

struct rook : piece {
    explicit rook(Color c) : piece(c) { symbol = 'R'; }

    bool canMove(int fromX, int fromY, int toX, int toY, bool isCapture) const override {
        return (fromX == toX) != (fromY == toY);   // moves along exactly one axis
    }
    bool isSliding() const override { return true; }
};

class chess {

public:
    chess();
    void run();  // main game loop

private:
    // --- Setup and display ---
    void setupBoard();
    void printBoard() const;

    // --- Input ---
    bool parseMove(const std::string& input,
                   int& fx, int& fy, int& tx, int& ty) const;  // "e2 e4"

    // --- Validation ---
    bool inBounds(int x, int y) const;
    bool isPathClear(int fx, int fy, int tx, int ty) const;      // sliding pieces
    bool isPseudoLegal(int fx, int fy, int tx, int ty) const;    // shape + path + not own piece
    bool isLegalMove(Color c, int fx, int fy, int tx, int ty);   // pseudo legal + king not left in check

    // --- Executing moves ---
    // Returns the captured piece (or nullptr) so the move can be undone.
    std::unique_ptr<piece> movePiece(int fx, int fy, int tx, int ty);
    void undoMove(int fx, int fy, int tx, int ty, std::unique_ptr<piece> captured);
    void promotePawn(int x, int y);
    void switchTurn();

    // --- Game state ---
    std::pair<int, int> findKing(Color c) const;
    bool isSquareAttacked(int x, int y, Color by) const;   // use isPseudoLegal inside, not isLegalMove
    bool isInCheck(Color c) const;
    bool hasLegalMoves(Color c);
    bool isCheckmate(Color c);
    bool isStalemate(Color c);

    // --- Data ---
    static constexpr int SIZE = 8;
    Board board;
    Color turn = Color::White;
};

#endif /* chess_hpp */
