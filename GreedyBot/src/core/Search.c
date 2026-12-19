#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include "BitBoard.h"
#include "Search.h"
#include "Evaluate.h"
#include "MoveGenerator.h"

#define INF        32000
#define MATE_SCORE 30000   // Leaves room for ply adjustments (e.g., MATE_SCORE - ply)


Score quiescenceSearch(BitBoard *board, Score alpha, Score beta, uint64_t *numNodes){

    (*numNodes) ++;

    Score bestScore, eval;

    BitBoard checkBoard = *board;
    checkBoard.whiteToMove = !checkBoard.whiteToMove;
    SquareNum kingPos = __builtin_ctzll((&(checkBoard.black) + !checkBoard.whiteToMove)->k);
    int check = isSquareAttacked(&checkBoard, kingPos);

    if(check){
        bestScore = -INF;
    }
    else {
        bestScore = evaluate(board);
        if(bestScore >= beta) return bestScore;
        if(bestScore > alpha) alpha = bestScore;
    }

    int legalMoves = 0;

    Move moves[256];

    int numMoves = board->whiteToMove ? generatePseudoLegalMovesWhite(board, moves) : generatePseudoLegalMovesBlack(board, moves); // might need to make a generate captures function
    qsort(moves, numMoves, sizeof(Move), compare_moves);

    BitBoard tempBoard;

    for(int i = 0; i < numMoves; i++){

        // having the check condition first will short circuit the and and if the player to move is in check all moves will be considered, even quiet ones
        if(!check && !(moves[i] & isCaptureMask) && !(moves[i] & isPromoMask)) continue; // only consider capture moves and promotions

        tempBoard = *board;
        makeMove(&tempBoard, moves[i]);

        kingPos = __builtin_ctzll((&tempBoard.black + !tempBoard.whiteToMove)->k);
        if(!isSquareAttacked(&tempBoard, kingPos)){

            eval = -quiescenceSearch(&tempBoard, -beta, -alpha, numNodes);

            if(eval >= beta) return eval;
            if(eval > bestScore) bestScore = eval;
            if(eval > alpha) alpha = eval;

            legalMoves ++;

        }
    }

    if (check && legalMoves == 0) return -MATE_SCORE;

    return bestScore;

}

Score search(BitBoard *board, int depth, Score alpha, Score beta, uint64_t *numNodes){


    if(depth <= 0) return quiescenceSearch(board, alpha, beta, numNodes);

    (*numNodes) ++;


    Move moves[256];
    int numMoves = board->whiteToMove ? generatePseudoLegalMovesWhite(board, moves) : generatePseudoLegalMovesBlack(board, moves);
    int legalMoves = 0;

    qsort(moves, numMoves, sizeof(Move), compare_moves);

    Score eval, bestScore = -INF;
    SquareNum kingPos;
    BitBoard tempBoard;

    // printf("%d\n", numMoves);


    for(int i = 0; i < numMoves; i++){

        tempBoard = *board;
        makeMove(&tempBoard, moves[i]);

        kingPos = __builtin_ctzll((&tempBoard.black + !tempBoard.whiteToMove)->k);
        if(!isSquareAttacked(&tempBoard, kingPos)){

            legalMoves ++;

            eval = -search(&tempBoard, depth - 1, -beta, -alpha, numNodes);

            if(eval >= bestScore){
                bestScore = eval;
                if(eval > alpha) alpha = eval;
            }
            
            if(eval >= beta) return bestScore;

        }
    
    }

    if(legalMoves == 0){
        SquareNum kingPos = __builtin_ctzll((&board->black + board->whiteToMove)->k);
        BitBoard temp = *board;
        temp.whiteToMove = !temp.whiteToMove; // check attacks by the opponent
        // more depth remaining means a quicker mate
        return isSquareAttacked(&temp, kingPos) ? -(MATE_SCORE + depth) : 0;
    }

    // printf("%d\n\n", possibleMoves);


    return bestScore;

}



Move bestMove(BitBoard board, int depth, uint64_t *numNodes){

    (*numNodes) ++;

    Move moves[256];
    int numMoves = board.whiteToMove ? generatePseudoLegalMovesWhite(&board, moves) : generatePseudoLegalMovesBlack(&board, moves);

    qsort(moves, numMoves, sizeof(Move), compare_moves);

    // printf("%d\n\n", numMoves);

    SquareNum kingPos;
    BitBoard tempBoard;
    Score eval, alpha = -INF;

    Move bestMove = 0; // should help with debugging

    for(int i = 0; i < numMoves; i++){

        // new board after making the move
        tempBoard = board;
        makeMove(&tempBoard, moves[i]);

        // char myMove[6];

        // moveToUCI(moves[i], myMove);

        // printf("%s\n", myMove);

        // check if this position is legal
        kingPos = __builtin_ctzll((&tempBoard.black + !tempBoard.whiteToMove)->k);
        if(!isSquareAttacked(&tempBoard, kingPos)){

            // printf("%s\n\n", myMove);

            eval = -search(&tempBoard, depth - 1, -INF, -alpha, numNodes);
            
            if(eval > alpha){
                alpha = eval;
                bestMove = moves[i];
            }
        }

    }

    return bestMove;

}



