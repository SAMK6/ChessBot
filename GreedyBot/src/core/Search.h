#ifndef SEARCH_H
#define SEARCH_H


#include <stdint.h>
#include "Evaluate.h"
#include "MoveGenerator.h"
#include "BitBoard.h"




Score quiescenceSearch(BitBoard*, Score, Score, uint64_t*);

Score search(BitBoard*, int, Score, Score, uint64_t*);

Move bestMove(BitBoard, int, uint64_t*);





#endif
