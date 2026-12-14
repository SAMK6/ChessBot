#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "../src/core/BitBoard.h"
#include "../src/core/Translator.h"
#include "../src/core/MoveGenerator.h"



uint64_t perft(BitBoard *board, int depth){

    Move moves[100];
    int numMoves = board->whiteToMove ? generateMovesWhite(board, moves) : generateMovesBlack(board, moves);
    BitBoard newBoard;
    uint64_t positions = 0ull;

    for(int i = 0; i < numMoves; i++){

        newBoard = *board;
        makeMove(&newBoard, moves[i]);

        uint8_t kingPos = *(&newBoard.blackKingPos + !newBoard.whiteToMove);
        if(!isSquareAttacked(&newBoard, kingPos)) positions += (depth == 1) ? 1 : perft(&newBoard, depth - 1);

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

    printf("\nSearched %lu nodes in perft %d test from the starting position\n", perftRes, depth);

}