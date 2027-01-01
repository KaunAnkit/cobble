#pragma once
#include <vector>

struct Move{
    int sr;
    int sc;
    int dr;
    int dc;
    char promotion = '.';
};

bool sameMove(const Move& a, const Move& b);

bool timeExpired();

struct GameState{

    char board[8][8];

    bool whiteKingMoved;
    bool blackKingMoved;

    bool whiteLeftRookMoved;
    bool whiteRightRookMoved;

    bool blackLeftRookMoved;
    bool blackRightRookMoved;

    int enPassantRow;
    int enPassantCol;
};

GameState saveState();
void restoreState(const GameState& state);

extern long long nodes;

int getPieceValue(char piece);
int evaluateBoard();
int moveScore(Move m);

std::vector<Move> generateLegalMoves(bool white);

Move findBestMove(bool white, int depth);

int minimax(int depth, bool white, int alpha, int beta);
int positionalValue(char piece, int i, int j);

int quiescence(int alpha, int beta, bool white,
    int qDepth = 0);

bool isCapture(Move m);

Move iterativeDeepening(bool white, int maxDepth, int timeLimitMs);

Move findBestMove(bool white, int depth, Move previousBest);



