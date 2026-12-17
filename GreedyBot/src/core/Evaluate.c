#include <stdint.h>
#include "Evaluate.h"
#include "BitBoard.h"
#include "MoveGenerator.h"

static inline Score material(const BitBoard *board){

    Score blackMat = 0, whiteMat = 0;;

    blackMat += __builtin_popcountll(board->black.p) * 100;
    blackMat += __builtin_popcountll(board->black.n) * 300;
    blackMat += __builtin_popcountll(board->black.b) * 300;
    blackMat += __builtin_popcountll(board->black.r) * 500;
    blackMat += __builtin_popcountll(board->black.q) * 900;

    whiteMat += __builtin_popcountll(board->white.p) * 100;
    whiteMat += __builtin_popcountll(board->white.n) * 300;
    whiteMat += __builtin_popcountll(board->white.b) * 300;
    whiteMat += __builtin_popcountll(board->white.r) * 500;
    whiteMat += __builtin_popcountll(board->white.q) * 900;

    return board->whiteToMove ? whiteMat - blackMat : blackMat - whiteMat;

}


// the evaluation function must always return a positive value when the player whose turn it is, is doing well
// for now the evaluation function will simply be material
Score evaluate(const BitBoard *board){

    return material(board); 

}


// this will be used later to score a move for ordering
static inline Score scoreMove(const Move* move){

    Piece capturedPiece = (*move & capPieceMask) >> 20;

    Piece promotedPiece = (*move & promoPieceMask) >> 12;

    Score score = 0;

    if (*move & isPromoMask){
        switch (promotedPiece + 1){
        case BLACK_KNIGHT:
            score += 300;
            break;
        case BLACK_BISHOP:
            score += 300;
            break;
        case BLACK_ROOK:
            score += 500;
            break;
        case BLACK_QUEEN:
            score += 900;
            break;
        default:
            break;
        }
    }

    switch(capturedPiece){
    case BLACK_PAWN:
        score += 100;
        break;
    case WHITE_PAWN:
        score += 100;
        break;
    case BLACK_KNIGHT:
        score += 300;
        break;
    case WHITE_KNIGHT:
        score += 300;
        break;
    case BLACK_BISHOP:
        score += 300;
        break;
    case WHITE_BISHOP:
        score += 300;
        break;
    case BLACK_ROOK:
        score += 500;
        break;
    case WHITE_ROOK:
        score += 500;
        break;
    case BLACK_QUEEN:
        score += 900;
        break;
    case WHITE_QUEEN:
        score += 900;
        break;
    default:
        break;
    }

    return score;

}




int compare_moves(const void *a, const void *b) {

    Score score_a = scoreMove((const Move *)a);
    Score score_b = scoreMove((const Move *)b);

    return (score_b > score_a) - (score_b < score_a);

}