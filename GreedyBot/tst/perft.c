#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "../src/core/BitBoard.h"
#include "../src/core/Translator.h"
#include "../src/core/MoveGenerator.h"



uint64_t perft(BitBoard *board, int depth){

    if (depth == 0) return 1;

    Move moves[256];
    int numMoves = board->whiteToMove ? generateMovesWhite(board, moves) : generateMovesBlack(board, moves);
    uint64_t positions = 0ull;

    for(int i = 0; i < numMoves; i++){

        makeMove(board, moves[i]);

        uint8_t kingPos = __builtin_ctzll((&board->black + !board->whiteToMove)->k);
        if(!isSquareAttacked(board, kingPos)) positions += (depth == 1) ? 1 : perft(board, depth - 1);

        unmakeMove(board, moves[i]);

    }
  
    return positions;

}

int main(int argc, char **argv){
    
    int depth;

    if(argc < 2){
        depth = 6;
    }
    else{
        depth = atoi(argv[1]);
    }

    char *FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    BitBoard board = fenToBitBoard(FEN);

    uint64_t perftRes = perft(&board, depth);

    uint64_t correct[9] = {20ull, 400ull, 8902ull, 197281ull, 4865609ull, 119060324ull, 3195901860ull, 84998978956ull, 2439530234167ull};

    if(perftRes != correct[depth - 1]){
        printf("Wrong result, should have been: %lu", correct[depth - 1]);
    }

    printf("\nSearched %lu nodes in perft %d test from the starting position\n", perftRes, depth);

}