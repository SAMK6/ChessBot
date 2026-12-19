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
        12 for NONE
    bits 24-27 are for previous castling rights:
        bit 24 for black queenside
        bit 25 for black kingside
        bit 26 for white queenside
        bit 27 for white kingside
    bits 28-33 are for previous en passant square (by convention it will be 0 if there was no previous en passant square)
    bits 34-49 are for what the halfmove clock was before the move


    the nullmove is all zeros

    I originally had this idea but didnt realise that bits 14-15 could still be used if the move is not a promotion,
    after reading CPW (https://www.chessprogramming.org/Encoding_Moves) I realised bits 14-15 could be used either way and 
    therefore my move representation is a extended version the encoding used in the article
*/


typedef enum {
    QUIET                = 0,
    DOUBLE_PAWN_PUSH     = 1,
    KINGSIDE_CASTLE      = 2,
    QUEENSIDE_CASTLE     = 3,
    CAPTURE              = 4,
    EN_PASSANT_CAPTURE   = 5,
    KNIGHT_PROMO         = 8,
    BISHOP_PROMO         = 9,
    ROOK_PROMO           = 10,
    QUEEN_PROMO          = 11,
    KNIGHT_PROMO_CAPTURE = 12,
    BISHOP_PROMO_CAPTURE = 13,
    ROOK_PROMO_CAPTURE   = 14,
    QUEEN_PROMO_CAPTURE  = 15
} MoveFlag;



typedef uint64_t Move;

// gonna define masks to get specific parts of the move object
#define startMask      ((Move)0x000000000003F) // first 6 bits (0-5)
#define endMask        ((Move)0x0000000000FC0) // second 6 bits (6-11)
#define promoPieceMask ((Move)0x0000000003000) // bits 12 and 13
#define isCaptureMask  ((Move)0x0000000004000) // bit 14
#define isPromoMask    ((Move)0x0000000008000) // bit 15
#define miscMask       ((Move)0x000000000F000) // bits 12-15
#define pieceMask      ((Move)0x00000000F0000) // bits 16-19
#define capPieceMask   ((Move)0x0000000F00000) // bits 20-23
#define castlingMask   ((Move)0x000000F000000) // bits 24-27
#define enPassantMask  ((Move)0x00003F0000000) // bits 28-33
#define halfMoveMask   ((Move)0x3FFFC00000000) // bits 34-49

// define masks used to move the rooks during castling moves
// NOT USED AS MASKS TO CHECK CASTLING RIGHTS
#define whiteKingsideCastle  ((PieceBoard)0x0000000000000005)
#define whiteQueensideCastle ((PieceBoard)0x0000000000000090)
#define blackKingsideCastle  ((PieceBoard)0x0500000000000000)
#define blackQueensideCastle ((PieceBoard)0x9000000000000000)



// builds a move from pieces of the move as specified by the move typedef and comment in MoveGenerator.h
static inline Move buildMove(const SquareNum from, const SquareNum to, const uint8_t code, const Piece piece, const Piece capPiece, const uint8_t castling, const SquareNum enPassant, const uint16_t halfMoves){

    return ((Move)from | ((Move)to << 6) | ((Move)code << 12) | ((Move)piece << 16) | ((Move)capPiece << 20) | ((Move)castling << 24) | ((Move)enPassant << 28) | ((Move)halfMoves << 34));

}


// tells you what piece is on a square, returns the piece code from MovGenerator.h comment
// square should have popcount == 1
// will return 0 (black pawn) if the square is empty so dont call on empty board
static inline int whatPiece(const BitBoard* board, const Square square){

    return (!!(*((PieceBoard*)board + 0) & square) * 0) | (!!(*((PieceBoard*)board + 1) & square) * 1) | (!!(*((PieceBoard*)board + 2) & square) * 2) | (!!(*((PieceBoard*)board + 3) & square) * 3) | (!!(*((PieceBoard*)board + 4) & square) * 4) | (!!(*((PieceBoard*)board + 5) & square) * 5) | (!!(*((PieceBoard*)board + 6) & square) * 6) | (!!(*((PieceBoard*)board + 7) & square) * 7) | (!!(*((PieceBoard*)board + 8) & square) * 8) | (!!(*((PieceBoard*)board + 9) & square) * 9) | (!!(*((PieceBoard*)board + 10) & square) * 10) | (!!(*((PieceBoard*)board + 11) & square) * 11);

}




void makeMove(BitBoard*, const Move);
void unmakeMove(BitBoard*, const Move);
int generatePseudoLegalMovesBlack(const BitBoard*, Move*);
int generatePseudoLegalMovesWhite(const BitBoard*, Move*);

#endif