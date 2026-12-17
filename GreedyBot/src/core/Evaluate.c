#include <stdint.h>
#include "BitBoard.h"
#include "MoveGenerator.h"

static inline float material(const BitBoard *board){

    float blackMat = 0, whiteMat = 0;;

    blackMat += (float)__builtin_popcountll(board->black.p);
    blackMat += (float)__builtin_popcountll(board->black.n) * 3.0;
    blackMat += (float)__builtin_popcountll(board->black.b) * 3.0;
    blackMat += (float)__builtin_popcountll(board->black.r) * 5.0;
    blackMat += (float)__builtin_popcountll(board->black.q) * 9.0;

    whiteMat += (float)__builtin_popcountll(board->white.p);
    whiteMat += (float)__builtin_popcountll(board->white.n) * 3.0;
    whiteMat += (float)__builtin_popcountll(board->white.b) * 3.0;
    whiteMat += (float)__builtin_popcountll(board->white.r) * 5.0;
    whiteMat += (float)__builtin_popcountll(board->white.q) * 9.0;

    return board->whiteToMove ? whiteMat - blackMat : blackMat - whiteMat;

}


// the evaluation function must always return a positive value when the player whose turn it is, is doing well
// for now the evaluation function will simply be material
float evaluate(const BitBoard *board){

    return material(board); 

}


// this will be used later to score a move
static inline float scoreMove(const Move* move){

    Piece capturedPiece = (*move & capPieceMask) >> 20;

    Piece promotedPiece = (*move & promoPieceMask) >> 12;

    float score = 0.0;

    switch (promotedPiece + 1){
    case BLACK_KNIGHT:
        score += 3.0;
        break;
    case BLACK_BISHOP:
        score += 3.0;
        break;
    case BLACK_ROOK:
        score += 5.0;
        break;
    case BLACK_QUEEN:
        score += 9.0;
        break;
    default:
        break;
    }


    switch(capturedPiece){
    case BLACK_PAWN:
        score += 1.0;
        break;
    case WHITE_PAWN:
        score += 1.0;
        break;
    case BLACK_KNIGHT:
        score += 3.0;
        break;
    case WHITE_KNIGHT:
        score += 3.0;
        break;
    case BLACK_BISHOP:
        score += 3.0;
        break;
    case WHITE_BISHOP:
        score += 3.0;
        break;
    case BLACK_ROOK:
        score += 5.0;
        break;
    case WHITE_ROOK:
        score += 5.0;
        break;
    case BLACK_QUEEN:
        score += 9.0;
        break;
    case WHITE_QUEEN:
        score += 9.0;
        break;
    default:
        break;
    }

    return score;

}




int compare_moves(const void *a, const void *b) {

    int score_a = scoreMove((const Move *)a);
    int score_b = scoreMove((const Move *)b);

    return (score_b > score_a) - (score_b < score_a);

}