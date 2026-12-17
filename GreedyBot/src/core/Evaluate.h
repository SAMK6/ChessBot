#ifndef EVALUATE_H
#define EVALUATE_H

#include <stdint.h>
#include "BitBoard.h"

// the overall evaluation function
float evaluate(const BitBoard*);

int compare_moves(const void *, const void *);


#endif