#include "engine.h"
#include <cctype>
#include <cstdlib>
#include <climits>
#include <cstring>
#include <algorithm>
#include <vector>
#include <algorithm>

#include <chrono>
using namespace std::chrono;

using namespace std;

steady_clock::time_point searchDeadline;

bool stopSearch = false;

extern char board[8][8];

const int knightTable[8][8] = {
    {-50,-40,-30,-30,-30,-30,-40,-50},
    {-40,-20,  0,  5,  5,  0,-20,-40},
    {-30,  5, 10, 15, 15, 10,  5,-30},
    {-30,  0, 15, 20, 20, 15,  0,-30},
    {-30,  5, 15, 20, 20, 15,  5,-30},
    {-30,  0, 10, 15, 15, 10,  0,-30},
    {-40,-20,  0,  0,  0,  0,-20,-40},
    {-50,-40,-30,-30,-30,-30,-40,-50}
};

const int pawnTable[8][8] = {
    { 0, 0, 0, 0, 0, 0, 0, 0},
    {50,50,50,50,50,50,50,50},
    {10,10,20,30,30,20,10,10},
    { 5, 5,10,25,25,10, 5, 5},
    { 0, 0, 0,20,20, 0, 0, 0},
    { 5,-5,-10, 0, 0,-10,-5, 5},
    { 5,10,10,-20,-20,10,10, 5},
    { 0, 0, 0, 0, 0, 0, 0, 0}
};

const int bishopTable[8][8] = {
    {-20,-10,-10,-10,-10,-10,-10,-20},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-10,  0,  5, 10, 10,  5,  0,-10},
    {-10,  5,  5, 10, 10,  5,  5,-10},
    {-10,  0, 10, 10, 10, 10,  0,-10},
    {-10, 10, 10, 10, 10, 10, 10,-10},
    {-10,  5,  0,  0,  0,  0,  5,-10},
    {-20,-10,-10,-10,-10,-10,-10,-20}
};

const int rookTable[8][8] = {
    { 0, 0, 0, 5, 5, 0, 0, 0},
    { 5,10,10,10,10,10,10, 5},
    {-5, 0, 0, 0, 0, 0, 0,-5},
    {-5, 0, 0, 0, 0, 0, 0,-5},
    {-5, 0, 0, 0, 0, 0, 0,-5},
    {-5, 0, 0, 0, 0, 0, 0,-5},
    {-5, 0, 0, 0, 0, 0, 0,-5},
    { 0, 0, 0, 5, 5, 0, 0, 0}
};

const int queenTable[8][8] = {
    {-20,-10,-10,-5,-5,-10,-10,-20},
    {-10,  0,  0, 0, 0,  0,  0,-10},
    {-10,  0,  5, 5, 5,  5,  0,-10},
    { -5,  0,  5, 5, 5,  5,  0, -5},
    {  0,  0,  5, 5, 5,  5,  0, -5},
    {-10,  5,  5, 5, 5,  5,  0,-10},
    {-10,  0,  5, 0, 0,  0,  0,-10},
    {-20,-10,-10,-5,-5,-10,-10,-20}
};

const int kingTable[8][8] = {
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-20,-30,-30,-40,-40,-30,-30,-20},
    {-10,-20,-20,-20,-20,-20,-20,-10},
    { 20, 20,  0,  0,  0,  0, 20, 20},
    { 20, 30, 10,  0,  0, 10, 30, 20}
};

long long nodes = 0;

bool tryMove(int sr, int sc, int dr, int dc,
             bool white, bool trial);

bool isInCheck(bool white);
extern int enPassantRow;
extern int enPassantCol;

bool isPromotion(int sr, int sc, int dr, int dc);

bool isEnPassant(int sr, int sc, int dr, int dc);

void updateEnPassant(int sr, int sc, int dr, int dc,char movingPiece);

void updateCastlingRights(int sr, int sc, char piece);

Move findBestMove(bool white, int depth, Move previousBest);

extern bool whiteKingMoved;
extern bool blackKingMoved;

extern bool whiteLeftRookMoved;
extern bool whiteRightRookMoved;

extern bool blackLeftRookMoved;
extern bool blackRightRookMoved;

int getPieceValue(char piece){

    switch(toupper(piece)){
        case 'P':
            return 100;
        case 'N':
            return 320;
        case 'B':
            return 330;
        case 'R':
            return 500;
        case 'Q':
            return 900;
        case 'K':
            return 0;
        default:
            return 0;
    }
}

int evaluateBoard(){

    int score = 0;

    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){

            char piece = board[i][j];

            if(piece == '.'){
                continue;
            }

            int value = getPieceValue(piece)
                      + positionalValue(piece, i, j);

            if(isupper(piece)){
                score += value;
            }
            else{
                score -= value;
            }
        }
    }

    return score;
}

vector<Move> generateLegalMoves(bool white){

    vector<Move> moves;

    for(int sr = 0; sr < 8; sr++){
        for(int sc = 0; sc < 8; sc++){

            if(board[sr][sc] == '.'){
                continue;
            }
            if(white && islower(board[sr][sc])){continue;}
            if(!white && isupper(board[sr][sc])){continue;}

            for(int dr = 0; dr < 8; dr++){
                for(int dc = 0; dc < 8; dc++){

                    if(tryMove(sr,sc,dr,dc,white,true)){
                        moves.push_back({sr,sc,dr,dc});
                    }
                }
            }
        }
    }

    return moves;
}

Move findBestMove(bool white, int depth, Move previousBest){

    vector<Move> moves = generateLegalMoves(white);

    // Previous best move ordering
    sort(moves.begin(), moves.end(),
        [previousBest](const Move& a, const Move& b){

            int scoreA = sameMove(a, previousBest)
                         ? 1000000 : moveScore(a);

            int scoreB = sameMove(b, previousBest)
                         ? 1000000 : moveScore(b);

            return scoreA > scoreB;
        }
    );

    Move bestMove = {-1, -1, -1, -1};

    int bestScore = white ? INT_MIN : INT_MAX;

    int alpha = INT_MIN;
    int beta = INT_MAX;

    for(Move m : moves){

        GameState backup = saveState();

        char movingPiece = board[m.sr][m.sc];
        char capturedPiece = board[m.dr][m.dc];

        if(!tryMove(m.sr, m.sc, m.dr, m.dc, white, false)){
            restoreState(backup);
            continue;
        }

        updateCastlingRights(m.sr, m.sc, movingPiece);

        if(tolower(capturedPiece) == 'r'){
            updateCastlingRights(m.dr, m.dc, capturedPiece);
        }


        updateEnPassant(
            m.sr, m.sc, m.dr, m.dc, movingPiece
        );

        if(tolower(movingPiece) == 'p' &&
           (m.dr == 0 || m.dr == 7)){

            board[m.dr][m.dc] = white ? 'Q' : 'q';
        }

        int score = minimax(depth - 1, !white, alpha, beta);


        restoreState(backup);

        if(timeExpired()){
            return bestMove;
        }


        if((white && score > bestScore) ||
           (!white && score < bestScore)){

            bestScore = score;
            bestMove = m;
        }

        
        if(white){
            alpha = max(alpha, bestScore);
        }
        else{
            beta = min(beta, bestScore);
        }
    }

    return bestMove;
}

int minimax(int depth, bool white, int alpha, int beta){

    if(timeExpired()){
        return 0;
    }

    nodes++;

    if(depth == 0){
        return quiescence(alpha, beta, white);
    }

    vector<Move> moves = generateLegalMoves(white);

    if(moves.empty()){

        if(isInCheck(white)){
            return white ? -100000 - depth
                         :  100000 + depth;
        }

        return 0;
    }

    sort(moves.begin(), moves.end(),
        [](const Move& a, const Move& b){
            return moveScore(a) > moveScore(b);
        }
    );

    int bestScore = white ? INT_MIN : INT_MAX;

    for(Move m : moves){

        // Save complete game state
        GameState backup = saveState();

        char movingPiece = board[m.sr][m.sc];
        char capturedPiece = board[m.dr][m.dc];

        // Perform move
        if(!tryMove(m.sr, m.sc, m.dr, m.dc, white, false)){
            restoreState(backup);
            continue;
        }

        // Update castling rights
        updateCastlingRights(m.sr, m.sc, movingPiece);

        if(tolower(capturedPiece) == 'r'){
            updateCastlingRights(m.dr, m.dc, capturedPiece);
        }

        // Update en passant history
        updateEnPassant(
            m.sr, m.sc, m.dr, m.dc, movingPiece
        );

        if(tolower(movingPiece) == 'p' &&
           (m.dr == 0 || m.dr == 7)){
            board[m.dr][m.dc] = white ? 'Q' : 'q';
        }

        int score = minimax(depth - 1, !white, alpha, beta);
        restoreState(backup);

 
        if(timeExpired()){
            return 0;
        }

        if(white){

            bestScore = max(bestScore, score);
            alpha = max(alpha, bestScore);
        }
        else{

            bestScore = min(bestScore, score);
            beta = min(beta, bestScore);
        }

        // Alpha-beta pruning
        if(beta <= alpha){
            break;
        }
    }

    return bestScore;
}

int moveScore(Move m){

    char attacker = board[m.sr][m.sc];
    char victim = board[m.dr][m.dc];

    int victimVal = getPieceValue(victim);

    if(victimVal == 0){
        return 0;
    }

    int attackerVal = toupper(attacker) == 'K'
                      ? 1000 : getPieceValue(attacker);

    return victimVal * 10 - attackerVal;
}

// int positionalValue(char piece, int i, int j){

//     int row = isupper(piece) ? i : 7 - i;

//     if(tolower(piece) == 'n'){
//         return knightTable[row][j];
//     }

//     return 0;
// }

int positionalValue(char piece, int i, int j){

    int row = isupper(piece) ? i : 7 - i;

    switch(tolower(piece)){

        case 'n':
            return knightTable[row][j];
        
        case 'p':
            return pawnTable[row][j];

        case 'b':
            return bishopTable[row][j];

        case 'r':
            return rookTable[row][j];

        case 'q':
            return queenTable[row][j];

        case 'k':
            return kingTable[row][j];
        default:
            return 0;

    }
}

bool isCapture(Move m){

    return board[m.dr][m.dc] != '.' || isEnPassant(m.sr, m.sc, m.dr, m.dc);
}

int quiescence(int alpha, int beta, bool white, int qDepth){


    nodes++;

    bool inCheck = isInCheck(white);

    vector<Move> moves = generateLegalMoves(white);

    if(moves.empty()){

        if(inCheck){
            return white ? -100000 + qDepth
                         :  100000 - qDepth;
        }

        return 0;
    }

    if(qDepth >= 12){
        return evaluateBoard();
    }

    int standPat = evaluateBoard();

    int bestScore = white ? INT_MIN : INT_MAX;

    if(!inCheck){

        bestScore = standPat;

        if(white){

            if(standPat >= beta){
                return standPat;
            }

            alpha = max(alpha, standPat);
        }
        else{

            if(standPat <= alpha){
                return standPat;
            }

            beta = min(beta, standPat);
        }
    }

    sort(moves.begin(), moves.end(),
        [](const Move& a, const Move& b){
            return moveScore(a) > moveScore(b);
        }
    );

    for(Move m : moves){

        bool capture = isCapture(m);

        bool promotion = isPromotion(
            m.sr, m.sc, m.dr, m.dc
        );

        if(!inCheck && !capture && !promotion){
            continue;
        }

        GameState backup = saveState();

        char movingPiece = board[m.sr][m.sc];
        char capturedPiece = board[m.dr][m.dc];

        if(!tryMove(m.sr, m.sc, m.dr, m.dc, white, false)){
            restoreState(backup);
            continue;
        }

        updateCastlingRights(m.sr, m.sc, movingPiece);

        if(tolower(capturedPiece) == 'r'){
            updateCastlingRights(m.dr, m.dc, capturedPiece);
        }
    

        updateEnPassant(
            m.sr, m.sc, m.dr, m.dc, movingPiece
        );

        if(promotion){
            board[m.dr][m.dc] = white ? 'Q' : 'q';
        }

        int score = quiescence(
            alpha, beta, !white, qDepth + 1
        );

        restoreState(backup);

        if(timeExpired()){
            return 0;
        }

        if(white){

            bestScore = max(bestScore, score);

            alpha = max(alpha, bestScore);
        }
        else{

            bestScore = min(bestScore, score);

            beta = min(beta, bestScore);
        }

        if(beta <= alpha){
            break;
        }
    }

    return bestScore;
}

GameState saveState(){

    GameState state;

    memcpy(state.board, board, sizeof(board));

    state.whiteKingMoved = whiteKingMoved;
    state.blackKingMoved = blackKingMoved;
    state.whiteLeftRookMoved = whiteLeftRookMoved;
    state.whiteRightRookMoved = whiteRightRookMoved;
    state.blackLeftRookMoved = blackLeftRookMoved;
    state.blackRightRookMoved = blackRightRookMoved;

    state.enPassantRow = enPassantRow;
    state.enPassantCol = enPassantCol;

    return state;
}

void restoreState(const GameState& state){

    memcpy(board, state.board, sizeof(board));

    whiteKingMoved = state.whiteKingMoved;
    blackKingMoved = state.blackKingMoved;

    whiteLeftRookMoved = state.whiteLeftRookMoved;
    whiteRightRookMoved = state.whiteRightRookMoved;

    blackLeftRookMoved = state.blackLeftRookMoved;
    blackRightRookMoved = state.blackRightRookMoved;

    enPassantRow = state.enPassantRow;
    enPassantCol = state.enPassantCol;
}


Move iterativeDeepening(bool white, int maxDepth,int timeLimitMs){

    nodes = 0;
    stopSearch = false;

    searchDeadline = steady_clock::now()
    + milliseconds(timeLimitMs);

    Move bestMove = {-1, -1, -1, -1};

    for(int depth = 1; depth <= maxDepth; depth++){

        Move currentMove = findBestMove(
        white, depth, bestMove
        );

        if(stopSearch){
        break;
        }

        bestMove = currentMove;

        cout << "Depth completed: " << depth << " | Nodes: " << nodes << endl;
    }

    return bestMove;
}
bool sameMove(const Move& a, const Move& b){

    return a.sr == b.sr && a.sc == b.sc && a.dr == b.dr && a.dc == b.dc && a.promotion == b.promotion;
}

bool timeExpired(){

    if(steady_clock::now() >= searchDeadline){
        stopSearch = true;
    }

    return stopSearch;
}