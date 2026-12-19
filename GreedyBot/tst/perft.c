#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "../src/core/BitBoard.h"
#include "../src/core/Translator.h"
#include "../src/core/MoveGenerator.h"



uint64_t perft(BitBoard *board, int depth) {

    if (depth == 0) return 1;

    Move moves[256];
    int numMoves = board->whiteToMove ? generatePseudoLegalMovesWhite(board, moves) : generatePseudoLegalMovesBlack(board, moves);
    uint64_t positions = 0ull;

    BitBoard tempBoard;

    if (depth == 1) {

        for (int i = 0; i < numMoves; i++) {

            tempBoard = *board;
            makeMove(&tempBoard, moves[i]);

            uint8_t kingPos = __builtin_ctzll((&(&tempBoard)->black + !(&tempBoard)->whiteToMove)->k);
            if (!isSquareAttacked(&tempBoard, kingPos)) positions++;

        }

        return positions;

    }

    for (int i = 0; i < numMoves; i++) {

        tempBoard = *board;
        makeMove(&tempBoard, moves[i]);

        uint8_t kingPos = __builtin_ctzll((&(&tempBoard)->black + !(&tempBoard)->whiteToMove)->k);

        if (!isSquareAttacked(&tempBoard, kingPos)) positions += perft(&tempBoard, depth - 1);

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