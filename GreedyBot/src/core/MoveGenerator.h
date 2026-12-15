#ifndef MOVEGENERATOR_H
#define MOVEGENERATOR_H

#include <stdint.h>
#include "BitBoard.h"


/*
    bits 0-5 are the start square, we can use these to bit shift and create the piece mask later
    bits 6-11 are the end square, 
    bits 12-15 are as follows (misc codes):
        0 for quiet moves
        1 for double pawn push
        2 for kingside castle
        3 for queenside castle
        4 for captures
        5 for en passant captures
        8 for knight promo
        9 for bishop promo
        10 for rook promo
        11 for queen promo
        12 for knight promo-capture
        13 for bishop promo-capture
        14 for rook promo-capture
        15 for queen promo-capture
    bits 16-19 are used for which piece is moving:
        0 for black pawn
        1 for black knight
        2 for black bishop
        3 for black rook
        4 for black queen
        5 for black king
        6 for white pawn
        7 for white knight
        8 for white bishop
        9 for white rook
        10 for white queen
        11 for white king
    bits 20-23 are used for which piece was captured (if any):
        0 for black pawn
        1 for black knight
        2 for black bishop
        3 for black rook
        4 for black queen
        5 for black king
        6 for white pawn
        7 for white knight
        8 for white bishop
        9 for white rook
        10 for white queen
        11 for white king
    bits 24-27 are for previous castling rights:
        bit 24 for black queenside
        bit 25 for black kingside
        bit 26 for white queenside
        bit 27 for white kingside
    bits 28-33 are for previous en passant square (by convention it will be 0 if there was no previous en passant square)
    bits 34-41 are for what the halfmove clock was before the move


    the nullmove is all zeros

    I originally had this idea but didnt realise that bits 14-15 could still be used if the move is not a promotion,
    after reading CPW (https://www.chessprogramming.org/Encoding_Moves) I realised bits 14-15 could be used either way and 
    therefore my move representation is a extended version the encoding used in the article
*/




typedef uint64_t Move;

// gonna define masks to get specific parts of the move object
#define startMask      (Move)0x00000000003F // first 6 bits (0-5)
#define endMask        (Move)0x000000000FC0 // second 6 bits (6-11)
#define promoPieceMask (Move)0x000000003000 // bits 12 and 13
#define isCaptureMask  (Move)0x000000004000 // bit 14
#define isPromoMask    (Move)0x000000008000 // bit 15
#define miscMask       (Move)0x00000000F000 // bits 12-15
#define pieceMask      (Move)0x0000000F0000 // bits 16-19
#define capPieceMask   (Move)0x000000F00000 // bits 20-23
#define castlingMask   (Move)0x00000F000000 // bits 24-27
#define enPassantMask  (Move)0x0003F0000000 // bits 28-33
#define halfMoveMask   (Move)0x03FC00000000 // bits 34-41

// define masks used to move the rooks during castling moves
// NOT USED AS MASKS TO CHECK CASTLING RIGHTS
#define whiteKingsideCastle 5ull
#define whiteQueensideCastle 144ull
#define blackKingsideCastle 360287970189639680ull
#define blackQueensideCastle 10376293541461622784ull

void makeMove(BitBoard*, const Move); // makes a move and puts it into the memory at the pointer
int generateMovesBlack(const BitBoard*, Move*);
int generateMovesWhite(const BitBoard*, Move*);

#endif