#include <iostream>
#include <string>
#include <cctype>
#include "engine.h"

#include <cstdlib>
#include <chrono>


using namespace std;

char board[8][8] = {
    {'r','n','b','q','k','b','n','r'},
    {'p','p','p','p','p','p','p','p'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'P','P','P','P','P','P','P','P'},
    {'R','N','B','Q','K','B','N','R'}
};


bool whiteKingMoved = false;
bool blackKingMoved = false;

bool whiteLeftRookMoved = false;
bool whiteRightRookMoved = false;

bool blackLeftRookMoved = false;
bool blackRightRookMoved = false;

int enPassantRow = -1;
int enPassantCol = -1;

bool isPathClear(int sr, int sc, int dr, int dc);
bool validMove(int sr, int sc, int dr, int dc);
bool findKing(bool white, int &kingRow, int &kingCol);
bool isInCheck(bool white);
bool hasLegalMove(bool white);

void makeMove(int sr,int sc, int dr,int dc){  //destination rc and source rc
    board[dr][dc] = board[sr][sc];
    board[sr][sc] = '.'; //char single quote 

};

void printBoard() {
    for(int i = 0; i < 8; i++) {
        cout << 8-i << "  ";

        for(int j = 0; j < 8; j++) {
            cout << board[i][j] << " ";
        }

        cout << endl;
    }

    cout << "\n   a b c d e f g h\n";
}




void updateCastlingRights(int sr, int sc, char piece){

    if(piece == 'K'){
        whiteKingMoved = true;
    }

    else if(piece == 'k'){
        blackKingMoved = true;
    }

    else if(piece == 'R' && sr == 7){

        if(sc == 0){
            whiteLeftRookMoved = true;
        }
        else if(sc == 7){
            whiteRightRookMoved = true;
        }
    }

    else if(piece == 'r' && sr == 0){

        if(sc == 0){
            blackLeftRookMoved = true;
        }
        else if(sc == 7){
            blackRightRookMoved = true;
        }
    }
}

bool isCastling(int sr, int sc, int dr, int dc){

    char piece = board[sr][sc];

    if(toupper(piece) != 'K'){
        return false;
    }

    int startRow = isupper(piece) ? 7 : 0;

    return sr == startRow &&
           sc == 4 &&
           sr == dr &&
           abs(dc - sc) == 2;
}

bool validCastling(int sr, int sc, int dr, int dc){

    if(!isCastling(sr, sc, dr, dc)){
        return false;
    }

    bool white = isupper(board[sr][sc]);
    bool kingside = dc > sc;

    int rookCol = kingside ? 7 : 0;
    int midCol = kingside ? 5 : 3;

    char king = board[sr][sc];
    char rook = white ? 'R' : 'r';

    if(white){

        if(whiteKingMoved)
            return false;

        if(kingside && whiteRightRookMoved)
            return false;

        if(!kingside && whiteLeftRookMoved)
            return false;
    }
    else{

        if(blackKingMoved)
            return false;

        if(kingside && blackRightRookMoved)
            return false;

        if(!kingside && blackLeftRookMoved)
            return false;
    }
    if(board[sr][rookCol] != rook){
        return false;
    }
    if(!isPathClear(sr, sc, sr, rookCol)){
        return false;
    }
    if(isInCheck(white)){
        return false;
    }

    makeMove(sr, sc, sr, midCol);

    bool midUnsafe = isInCheck(white);

    // Undo
    board[sr][sc] = king;
    board[sr][midCol] = '.';

    if(midUnsafe){
        return false;
    }

    makeMove(sr, sc, dr, dc);
    makeMove(sr, rookCol, sr, midCol);

    bool finalUnsafe = isInCheck(white);

    board[sr][sc] = king;
    board[sr][rookCol] = rook;
    board[dr][dc] = '.';
    board[sr][midCol] = '.';

    return !finalUnsafe;
}

void performCastling(int sr, int sc, int dr, int dc){

    bool kingside = dc > sc;

    int rookCol = kingside ? 7 : 0;
    int rookCol_new = kingside ? 5 : 3;

    makeMove(sr, sc, dr, dc);

    makeMove(sr, rookCol, dr, rookCol_new);
}

bool ownCapture(int sr,int sc, int dr,int dc){

    if(board[dr][dc] != '.'){
        if(islower(board[dr][dc]) && islower(board[sr][sc]) || isupper(board[dr][dc]) && isupper(board[sr][sc])
    ){
            return true;

        }
        
    }

    return false;
}

bool validKnight(int sr,int sc, int dr,int dc){
    
    int rowDiff = abs(dr - sr);
    int colDiff = abs(dc - sc);

    if((rowDiff == 2 && colDiff == 1) ||
       (rowDiff == 1 && colDiff == 2)){
        return true;
    }

    return false;
}

bool validKing(int sr,int sc, int dr,int dc){
    
    int rowDiff = abs(dr - sr);
    int colDiff = abs(dc - sc);

    if((rowDiff == 0 && colDiff == 1) ||
       (rowDiff == 1 && colDiff == 0) ||
       (rowDiff == 1 && colDiff == 1)
    ){
        return true;
    }

    return false;
}

bool validRook(int sr, int sc, int dr, int dc){

    int rowDiff = abs(dr - sr);
    int colDiff = abs(dc - sc);

    if((rowDiff >= 1 && colDiff == 0) ||
       (rowDiff == 0 && colDiff >= 1)){

        return isPathClear(sr, sc, dr, dc);
    }

    return false;
}

bool validBishop(int sr, int sc, int dr, int dc){

    int rowDiff = abs(dr - sr);
    int colDiff = abs(dc - sc);

    if(rowDiff == 0){
        return false;
    }

    if(rowDiff != colDiff){
        return false;
    }

    if(!isPathClear(sr, sc, dr, dc)){
        return false;
    }

    return true;
}

bool validQueen(int sr, int sc, int dr, int dc){

    if( validBishop(sr, sc, dr, dc) || 
        validRook(sr, sc, dr, dc)){
        return true;
    }

    return false;
}

bool validPawn(int sr, int sc, int dr, int dc){

    int rowDiff = dr - sr;
    int colDiff = abs(dc - sc);

    int direction = isupper(board[sr][sc]) ? -1 : 1;

    if(rowDiff == direction && colDiff == 0 &&
       board[dr][dc] == '.'){
        return true;
    }

    if(rowDiff == direction && colDiff == 1 &&
       board[dr][dc] != '.' &&
       !ownCapture(sr, sc, dr, dc)){
        return true;
    }

    int startRow = isupper(board[sr][sc]) ? 6 : 1;

    if(sr == startRow &&
       rowDiff == 2 * direction &&
       colDiff == 0 &&
       board[dr][dc] == '.' &&
       isPathClear(sr, sc, dr, dc)){
    
        return true;
    }

    return false;
}


bool findKing(bool white, int &kingRow, int &kingCol){

    char king = white ? 'K' : 'k';

    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){
            if(board[i][j] == king){
                kingRow = i;
                kingCol = j;
                return true;
            }
        }
    }

    return false;
}

bool isInCheck(bool white){

    int kingRow = -1;
    int kingCol = -1;

    if(!findKing(white, kingRow, kingCol)){
        return false;
    }

    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){
            if(!white && isupper(board[i][j])||
                white && islower(board[i][j])){
                if(validMove(i,j,kingRow,kingCol)){
                    return true;
                }
            }
        }
    }
    return false;
}

void updateEnPassant(int sr, int sc, int dr, int dc,
    char movingPiece){


    enPassantRow = -1;
    enPassantCol = -1;


    if(tolower(movingPiece) == 'p' && abs(dr - sr) == 2){

        enPassantRow = (sr + dr) / 2;
        enPassantCol = dc;
    }
}

bool isEnPassant(int sr, int sc, int dr, int dc){
    

    char piece = board[sr][sc];

    if(tolower(piece) != 'p' ){return false;}
    if(dr != enPassantRow || dc != enPassantCol){return false;}
    if(board[dr][dc] != '.'){return false;}
    
    int direction = isupper(piece) ? -1 : 1;

    if(dr - sr != direction || abs(dc - sc) != 1){
        return false;
    }

    char enemyPawn = isupper(piece) ? 'p' : 'P';

    if(board[sr][dc] != enemyPawn){
        return false;
    }

    return true;
}

void performEnPassant(int sr, int sc, int dr, int dc){

    makeMove(sr,sc,dr,dc);

    board[sr][dc] = '.';

}

bool isPathClear(int sr, int sc, int dr, int dc){

    int rowStep = 0;
    int colStep = 0;

    if(dr > sr) rowStep = 1;
    else if(dr < sr) rowStep = -1;

    if(dc > sc) colStep = 1;
    else if(dc < sc) colStep = -1;

    int r = sr + rowStep;
    int c = sc + colStep;

    while(r != dr || c != dc){

        if(board[r][c] != '.'){
            return false;
        }

        r += rowStep;
        c += colStep;
        
    }

    return true;
}


bool tryMove(int sr, int sc, int dr, int dc, bool white, bool trial){
    char moving = board[sr][sc];
    char target = board[dr][dc];
    if(ownCapture(sr, sc, dr, dc) || tolower(target) == 'k') return false;

    if(isCastling(sr, sc, dr, dc)){
        if(!validCastling(sr, sc, dr, dc)) return false;
        if(!trial) performCastling(sr, sc, dr, dc);
        return true;
    }

    bool ep = isEnPassant(sr, sc, dr, dc);
    char adjacent = board[sr][dc];
    if(ep){
        performEnPassant(sr, sc, dr, dc);
    } else {
        if(!validMove(sr, sc, dr, dc)) return false;
        makeMove(sr, sc, dr, dc);
    }

    bool safe = !isInCheck(white);
    if(trial || !safe){
        board[sr][sc] = moving;
        board[dr][dc] = target;
        if(ep) board[sr][dc] = adjacent;
    }
    return safe;
}

bool hasLegalMove(bool white){

    for(int sr = 0; sr < 8; sr++){
        for(int sc = 0; sc < 8; sc++){

            char piece = board[sr][sc];
            if(piece == '.'){
                continue;
            }
            if((white && islower(piece)) ||
               (!white && isupper(piece))){
                continue;
            }

            for(int dr = 0; dr < 8; dr++){
                for(int dc = 0; dc < 8; dc++){

                    if(tryMove(sr, sc, dr, dc, white, true)) return true;
                }
            }
        }
    }

    return false;
}


bool isCheckmate(bool white){

    if(!hasLegalMove(white) && isInCheck(white)){
        return true;
    }

    return false;

}

bool isStalemate(bool white){

    if(!hasLegalMove(white) && !isInCheck(white)){
        return true;
    }

    return false;

}


bool isPromotion(int sr, int sc, int dr, int dc){

    char piece = board[sr][sc];

    if(piece == 'P' && dr == 0){
        return true;
    }

    if(piece == 'p' && dr == 7){
        return true;
    }

    return false;
}



void promotePawn(int dr, int dc){

    char choice;

    bool white = isupper(board[dr][dc]);

    while(true){

        cout << "Choose Q R B N: ";

        if(!(cin >> choice)){
            return;
        }

        choice = toupper(choice);

        if(choice == 'Q' || choice == 'R' ||
           choice == 'B' || choice == 'N'){
            break;
        }

        cout << "Invalid choice!\n";
    }

    if(white){
        board[dr][dc] = choice;
    }
    else{
        board[dr][dc] = tolower(choice);
    }
}

bool validMove(int sr, int sc, int dr, int dc){

    char piece = tolower(board[sr][sc]);

    switch(piece){

        case 'p':
            return validPawn(sr, sc, dr, dc);

        case 'r':
            return validRook(sr, sc, dr, dc);

        case 'n':
            return validKnight(sr, sc, dr, dc);

        case 'b':
            return validBishop(sr, sc, dr, dc);

        case 'q':
            return validQueen(sr, sc, dr, dc);

        case 'k':
            return validKing(sr, sc, dr, dc);

        default:
            return false;
    }
}



int main() {

    string move;
    bool whiteturn = true;
    
    printBoard();

    vector<Move> moves = generateLegalMoves(true);

    cout << "Total legal moves: " << moves.size() << endl;

    for(Move m : moves){

        cout << char('a' + m.sc)
             << 8 - m.sr
             << char('a' + m.dc)
             << 8 - m.dr
             << endl;
    }

    
    while(true){
        
        cout << (whiteturn ? "White's Turn: " : "Black's Turn: ");

        
        if(!(cin >> move) || move == "exit"){
            break;
        }

        if(move.length() != 4 || 
            move[0] < 'a' || move[0] > 'h'||
            move[2] < 'a' || move[2] > 'h'||
            move[1] <  '1' || move[1] > '8' ||
            move[3] <  '1' || move[3] > '8'){
                cout << "Invalid Move \n";
                continue;
            };

        int sc = move[0] - 'a';
        int sr = 8 - (move[1] - '0');
        int dc = move[2] - 'a';
        int dr = 8 - (move[3] - '0');

        char piece = board[sr][sc];

        if(piece == '.'){
            cout << "No piece at source!\n";
            continue;
        }

        if(whiteturn && islower(piece)){
            cout << "It's White's turn!\n";
            continue;
        }

        if(!whiteturn && isupper(piece)){
            cout << "It's Black's turn!\n";
            continue;
        }

        if(sr == dr && sc == dc){
            cout << "Choose a different destination!\n";
            continue;
        }

        if(ownCapture(sr, sc, dr, dc)){
            cout << "Cannot capture your own piece!\n";
            continue;
        }

        char captured = board[dr][dc];
        bool promotion = isPromotion(sr, sc, dr, dc);

        if(!tryMove(sr, sc, dr, dc, whiteturn, false)){
            cout << "Illegal move!\n";
            continue;
        }

       
        updateCastlingRights(sr, sc, piece);
        if(tolower(captured) == 'r') updateCastlingRights(dr, dc, captured);
        updateEnPassant(sr, sc, dr, dc, piece);

        if(promotion){
            promotePawn(dr, dc);
        }

        whiteturn = !whiteturn;

        printBoard();

        cout << "Evaluation: " << evaluateBoard() << endl;

        if(isCheckmate(whiteturn)){
            cout << "CHECKMATE!\n";
        
            if(whiteturn){
                cout << "Black Wins!\n";
            }
            else{
                cout << "White Wins!\n";
            }
        
            break;
        }
        
        if(isStalemate(whiteturn)){
            cout << "STALEMATE! Game Drawn.\n";
            break;
        }

        auto start = chrono::steady_clock::now();

        Move best = iterativeDeepening(whiteturn, 20, 2000);

        auto end = chrono::steady_clock::now();

        auto duration = chrono::duration_cast<chrono::milliseconds>(
            end - start
        );

        cout << "Nodes explored: " << nodes << endl;
        cout << "Time taken: " << duration.count() << " ms" << endl;

        if(best.sr != -1){

            cout << "Engine suggests: "
                << char('a' + best.sc)
                << 8 - best.sr
                << char('a' + best.dc)
                << 8 - best.dr
                << endl;
        }
    
        if(isInCheck(whiteturn)){
            cout << "CHECK!\n";
        }
             
    }

    return 0;
}