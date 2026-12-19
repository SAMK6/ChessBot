#ifndef EVALUATE_H
#define EVALUATE_H

#include <stdint.h>
#include "BitBoard.h"

typedef int_fast32_t Score;

// the overall evaluation function
Score evaluate(const BitBoard*);

int compare_moves(const void *, const void *);


#endif