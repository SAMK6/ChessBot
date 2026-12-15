#include <stdint.h>
#include <stdio.h>
#include "../generators/BitMasks.h"
#include "BitBoard.h"
#include "MoveGenerator.h"
#include "Magics.h"

/*

    the general movegen strat will be to obtain a mask for the given piece,
    check if that piece is pinned to the king, obtain a movement mask for the peice, 
    depening on if it is pinned to the king and which squares are taken by friendly pieces we determine the possible moves

*/

// builds a move from pieces of the move as specified by the move typedef and comment in MoveGenerator.h
static inline Move buildMove(const SquareNum from, const SquareNum to, const uint8_t code, const Piece piece, const Piece capPiece, const uint8_t castling, const SquareNum enPassant, const uint16_t halfMoves){

    return ((Move)from | ((Move)to << 6) | ((Move)code << 12) | ((Move)piece << 16) | ((Move)capPiece << 20) | ((Move)castling << 24) | ((Move)enPassant << 28) | ((Move)halfMoves << 34));

}


// tells you what piece is on a square, returns the piece code from MovGenerator.h comment
// square should have popcount == 1
static inline int whatPiece(const BitBoard* board, const Square square){

    return (!!(*((PieceBoard*)board + 0) & square) * 0) | (!!(*((PieceBoard*)board + 1) & square) * 1) | (!!(*((PieceBoard*)board + 2) & square) * 2) | (!!(*((PieceBoard*)board + 3) & square) * 3) | (!!(*((PieceBoard*)board + 4) & square) * 4) | (!!(*((PieceBoard*)board + 5) & square) * 5) | (!!(*((PieceBoard*)board + 6) & square) | 6) | (!!(*((PieceBoard*)board + 7) & square) * 7) | (!!(*((PieceBoard*)board + 8) & square) * 8) | (!!(*((PieceBoard*)board + 9) & square) * 9) | (!!(*((PieceBoard*)board + 10) & square) * 10) | (!!(*((PieceBoard*)board + 11) & square) * 11);

}



void makeMove(BitBoard *board, const Move move){

    RawBoard *friendlyPieces, *enemyPieces;

    // break the move down into its parts
    Square startSquare = 1ull << (move & startMask);
    Square endSquare = 1ull << ((move & endMask) >> 6);
    uint32_t isCapture = move & isCaptureMask;
    uint32_t misc = (move & miscMask) >> 12;
    Piece movedPiece = (move & pieceMask) >> 16;
    Piece capturedPiece = (move & capPieceMask) >> 20;
    uint8_t castlingRights = (move & castlingMask) >> 24;
    Square enPassantSquare = (move & enPassantMask) >> 28;
    uint16_t halfMoveCount = (move & halfMoveMask) >> 34;

    // pointer tricks that depend on the bitboard structure but reduce control flow
    // please forgive me for these sins
    PieceBoard *movedPieceBoard = ((PieceBoard*)board + movedPiece);
    friendlyPieces = ((RawBoard*)board + board->whiteToMove);
    enemyPieces = ((RawBoard*)board + !board->whiteToMove);

    PieceBoard *friendlyBoard = (&(board->blackPieces) + board->whiteToMove);

    // if the move is a capture we have to remove the enemy piece from the square
    if(isCapture){
        
        Square capSquare = (misc == (uint16_t)5) ? (board->whiteToMove ? endSquare >> 8 : endSquare << 8) : endSquare;

        *((PieceBoard*)board + capturedPiece) ^= capSquare;

        *(&board->blackPieces + !board->whiteToMove) ^= capSquare;

    }

    // the move mask has a 1 on the start and end square and 0s everywhere else, 
    // so XORing it with the bitboard of the moved piece toggels off the start bit where the piece started 
    // and toggles on the end square where the piece ends
    *movedPieceBoard ^= startSquare | endSquare;
    *friendlyBoard ^= startSquare | endSquare;

    // now if the move was a castling move we have to also move the appropriate rook
    // use the predefined masks for this since there are only 4 castling moves
    if(misc == (uint16_t)2){ // kingside castle
        friendlyPieces->r ^= board->whiteToMove ? whiteKingsideCastle : blackKingsideCastle;
        *friendlyBoard ^= board->whiteToMove ? whiteKingsideCastle : blackKingsideCastle;
    }
    else if(misc == (uint16_t)3){ // queenside castle
        friendlyPieces->r ^= board->whiteToMove ? whiteQueensideCastle : blackQueensideCastle;
        *friendlyBoard ^= board->whiteToMove ? whiteQueensideCastle : blackQueensideCastle;
    }



    if(move & isPromoMask){ // if the move is a promo we have to add a new piece and remove the pawn from the end of the board
        
        *movedPieceBoard &= ~endSquare; // first remove the pawn
        *((PieceBoard*)friendlyPieces + 1 + ((move & promoPieceMask) >> 12)) |= endSquare; // now add the promoted piece (another sin)

    }

    // update the other data starting with move counter
    board->moves += (uint16_t)!board->whiteToMove; // if it was black that just moved we update the move counter

    // update the halfmove clock according to if the move was a pawn move capture or neither
    board->halfMoves = (movedPiece == BLACK_PAWN || movedPiece == WHITE_PAWN || isCapture) ? 0 : halfMoveCount + 1;

    // update the en passant square if it was a double pawn push
    board->enPassant = (misc == (uint16_t)1) ? (board->whiteToMove ? endSquare >> 8 : endSquare << 8) : 0ull;

    // update castling rights and kingpos if king moved
    if(*movedPieceBoard == friendlyPieces->k){
        board->castling &= ~(board->whiteToMove ? (uint8_t)12 : (uint8_t)3);
        *(&board->blackKingPos + board->whiteToMove) = __builtin_ctzll(friendlyPieces->k);
    }
    
    if(!(board->white.r & H1)) board->castling &= ~((uint8_t)8);
    if(!(board->white.r & A1)) board->castling &= ~((uint8_t)4);
    if(!(board->black.r & H8)) board->castling &= ~((uint8_t)2);
    if(!(board->black.r & A8)) board->castling &= ~((uint8_t)1);

    
    // finally we switch the player to move
    board->whiteToMove = !board->whiteToMove;


    return;

}

int generateMovesWhite(const BitBoard *board, Move *moves){

    PieceBoard opBoard = board->blackPieces;
    PieceBoard myBoard = board->whitePieces;
    // a board that contains all pieces
    PieceBoard wholeBoard = opBoard | myBoard;


    /*

    // where pieces can moved based on if the king in in check
    uint64_t kingProtectionMask;
    // all enempy pieces that are currently attacking the king
    uint64_t piecesAttackingKing = (getBishopAttacks(board->whiteKingPos, wholeBoard) & (board->black.q | board->black.b)) | (getRookAttacks(board->whiteKingPos, wholeBoard) & (board->black.q | board->black.r)) | (basicKnightMasks[board->whiteKingPos] & board->black.n) | (basicPawnMasksWhite[board->whiteKingPos] & board->black.p);
    if(piecesAttackingKing){
        if(piecesAttackingKing & (piecesAttackingKing - 1)){ // double (or more) check the king must move
            kingProtectionMask = 0ull;
        }
        else{ // single check pieces can block the check or take the piece
            kingProtectionMask = getLineMask(board->whiteKingPos, (uint8_t)__builtin_ctzll(piecesAttackingKing)) & ~(board->white.k);
        }
    }
    else{ // the king is not in check piece can go anywhere (unless pinned)
        kingProtectionMask = 0xFFFFFFFFFFFFFFFF;
    }

    */
    

    int pos = 0; // where in the movelist to put moves


    PieceBoard pieces = myBoard;
    SquareNum square = 63 - __builtin_clzll(pieces);
    Square currentSquare = 1ull << square;
    while(pieces){

        if(currentSquare & board->white.p){ // found a pawn

            if(!((currentSquare << 8) & wholeBoard)){ // there is nothing stopping a single pawn push
                if(square < H7num){ // no promotion
                    
                    moves[pos++] = buildMove(square, (square + 8), QUIET, WHITE_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    if(square < H3num && !((currentSquare << 16) & wholeBoard)){ // generate the double pawn push
                        moves[pos++] = buildMove(square, (square + 16), DOUBLE_PAWN_PUSH, WHITE_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                    }

                }
                else{ // promos

                    moves[pos++] = buildMove(square, (square + 8), KNIGHT_PROMO, WHITE_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, (square + 8), BISHOP_PROMO, WHITE_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, (square + 8), ROOK_PROMO, WHITE_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, (square + 8), QUEEN_PROMO, WHITE_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }

                
            }

            // check if we can capture with the pawn
            PieceBoard pawnCaptures = basicPawnMasksWhite[square] & opBoard;
            SquareNum capturePos = 63 - __builtin_clzll(pawnCaptures);
            Piece captured;
            while(pawnCaptures){

                captured = whatPiece(board, 1ull << capturePos);

                if(capturePos < H8num){
                    moves[pos++] = buildMove(square, capturePos, CAPTURE, WHITE_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }
                else{ // promo captures
                    moves[pos++] = buildMove(square, capturePos, KNIGHT_PROMO_CAPTURE, WHITE_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, capturePos, BISHOP_PROMO_CAPTURE, WHITE_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, capturePos, ROOK_PROMO_CAPTURE, WHITE_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, capturePos, QUEEN_PROMO_CAPTURE, WHITE_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }

                pawnCaptures ^= (1ull << capturePos);
                capturePos = 63 - __builtin_clzll(pawnCaptures);
            }

            // finally check enpassant captures
            PieceBoard enPassantCaps = basicPawnMasksWhite[square] & board->enPassant;
            if(enPassantCaps){
                moves[pos++] = buildMove(square, __builtin_ctzll(enPassantCaps), EN_PASSANT_CAPTURES, WHITE_PAWN, whatPiece(board, enPassantCaps), board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
            }

        }
        else if(currentSquare & board->white.n){ // found a knight

            PieceBoard knightMoves = basicKnightMasks[square] & ~myBoard;
            SquareNum capturePos = 63 - __builtin_clzll(knightMoves);
            while(knightMoves){
                
                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, WHITE_KNIGHT, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                knightMoves ^= (1ull << capturePos);
                capturePos = 63 - __builtin_clzll(knightMoves);
            }

        }
        else if(currentSquare & board->white.b){ // found a bishop

            PieceBoard bishopMoves = getBishopAttacks(square, wholeBoard) & ~myBoard;
            SquareNum capturePos = 63 - __builtin_clzll(bishopMoves);
            while(bishopMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, WHITE_BISHOP, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                bishopMoves ^= (1ull << capturePos);
                capturePos = 63 - __builtin_clzll(bishopMoves);
            }

        }
        else if(currentSquare & board->white.r){ // found a rook

            PieceBoard rookMoves = getRookAttacks(square, wholeBoard) & ~myBoard;
            SquareNum capturePos = 63 - __builtin_clzll(rookMoves);
            while(rookMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, WHITE_ROOK, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                rookMoves ^= (1ull << capturePos);
                capturePos = 63 - __builtin_clzll(rookMoves);
            }

        }
        else if(currentSquare & board->white.q){ // found a queen

            PieceBoard queenMoves = (getBishopAttacks(square, wholeBoard) | getRookAttacks(square, wholeBoard)) & ~myBoard;
            SquareNum capturePos = 63 - __builtin_clzll(queenMoves);
            while(queenMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;
                
                moves[pos++] = buildMove(square, capturePos, code, WHITE_QUEEN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                queenMoves ^= (1ull << capturePos);
                capturePos = 63 - __builtin_clzll(queenMoves);
            }

        }
        else if(currentSquare & board->white.k){ // found a king

            PieceBoard kingMoves = basicKingMasks[square] & ~myBoard;
            SquareNum capturePos = 63 - __builtin_clzll(kingMoves);
            while(kingMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;
                
                moves[pos++] = buildMove(square, capturePos, code, WHITE_KING, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                kingMoves ^= (1ull << capturePos);
                capturePos = 63 - __builtin_clzll(kingMoves);
            }

            // also have to check for castling moves
            if(!(6ull & wholeBoard) && (board->castling & (uint16_t)8)){ // white has the right to castle kingside

                BitBoard temp = *board;
                temp.whiteToMove = 0;

                if(!isSquareAttacked(&temp, E1num) && !isSquareAttacked(&temp, F1num) && !isSquareAttacked(&temp, G1num)){
                    moves[pos++] = buildMove(square, G1num, KINGSIDE_CASTLE, WHITE_KING, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }

            }

            if(!(112ull & wholeBoard) && (board->castling & (uint16_t)4)){ // white has the right to castle queenside
                BitBoard temp = *board;
                temp.whiteToMove = 0;

                if(!isSquareAttacked(&temp, E1num) && !isSquareAttacked(&temp, D1num) && !isSquareAttacked(&temp, C1num)){
                    moves[pos++] = buildMove(square, C1num, QUEENSIDE_CASTLE, WHITE_KING, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }
            }

        }

        pieces ^= currentSquare;
        square = 63 - __builtin_clzll(pieces);
        currentSquare = 1ull << square;

    }

    return pos;

}

int generateMovesBlack(const BitBoard *board, Move *moves){

    PieceBoard opBoard = board->whitePieces;
    PieceBoard myBoard = board->blackPieces;
    // a board that contains all pieces
    PieceBoard wholeBoard = opBoard | myBoard;

    int pos = 0; // where in the movelist to put moves


    PieceBoard pieces = myBoard;
    SquareNum square = __builtin_ctzll(pieces);
    Square currentSquare = 1ull << square;
    while(pieces){

        if(currentSquare & board->black.p){ // found a pawn

            if(!((currentSquare >> 8) & wholeBoard)){ // there is nothing stopping a single pawn push
                if(square > A2num){ // no promotion
                    
                    moves[pos++] = buildMove(square, (square - 8), QUIET, BLACK_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    if(square > A6num && !((currentSquare >> 16) & wholeBoard)){ // generate the double pawn push
                        moves[pos++] = buildMove(square, (square - 16), DOUBLE_PAWN_PUSH, BLACK_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                    }

                }
                else{ // promos

                    moves[pos++] = buildMove(square, (square - 8), KNIGHT_PROMO, BLACK_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, (square - 8), BISHOP_PROMO, BLACK_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, (square - 8), ROOK_PROMO, BLACK_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, (square - 8), QUEEN_PROMO, BLACK_PAWN, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }

                
            }

            // check if we can capture with the pawn
            PieceBoard pawnCaptures = basicPawnMasksBlack[square] & opBoard;
            SquareNum capturePos = __builtin_ctzll(pawnCaptures);
            Piece captured;
            while(pawnCaptures){

                captured = whatPiece(board, 1ull << capturePos);

                if(capturePos > A1num){
                    moves[pos++] = buildMove(square, capturePos, CAPTURE, BLACK_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }
                else{ // promo captures
                    moves[pos++] = buildMove(square, capturePos, KNIGHT_PROMO_CAPTURE, BLACK_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, capturePos, BISHOP_PROMO_CAPTURE, BLACK_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, capturePos, ROOK_PROMO_CAPTURE, BLACK_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                    moves[pos++] = buildMove(square, capturePos, QUEEN_PROMO_CAPTURE, BLACK_PAWN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }

                pawnCaptures ^= (1ull << capturePos);
                capturePos = __builtin_ctzll(pawnCaptures);
            }

            // finally check enpassant captures
            PieceBoard enPassantCaps = basicPawnMasksBlack[square] & board->enPassant;
            if(enPassantCaps){
                moves[pos++] = buildMove(square, __builtin_ctzll(enPassantCaps), EN_PASSANT_CAPTURES, BLACK_PAWN, whatPiece(board, enPassantCaps), board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
            }

        }
        else if(currentSquare & board->black.n){ // found a knight

            PieceBoard knightMoves = basicKnightMasks[square] & ~myBoard;
            SquareNum capturePos = __builtin_ctzll(knightMoves);
            while(knightMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, BLACK_KNIGHT, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                knightMoves ^= (1ull << capturePos);
                capturePos = __builtin_ctzll(knightMoves);
            }

        }
        else if(currentSquare & board->black.b){ // found a bishop

            PieceBoard bishopMoves = getBishopAttacks(square, wholeBoard) & ~myBoard;
            SquareNum capturePos = __builtin_ctzll(bishopMoves);
            while(bishopMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, BLACK_BISHOP, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                bishopMoves ^= (1ull << capturePos);
                capturePos = __builtin_ctzll(bishopMoves);
            }

        }
        else if(currentSquare & board->black.r){ // found a rook

            PieceBoard rookMoves = getRookAttacks(square, wholeBoard) & ~myBoard;
            SquareNum capturePos = __builtin_ctzll(rookMoves);
            while(rookMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, BLACK_ROOK, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                rookMoves ^= (1ull << capturePos);
                capturePos = __builtin_ctzll(rookMoves);
            }

        }
        else if(currentSquare & board->black.q){ // found a queen

            PieceBoard queenMoves = (getBishopAttacks(square, wholeBoard) | getRookAttacks(square, wholeBoard)) & ~myBoard;
            SquareNum capturePos = __builtin_ctzll(queenMoves);
            while(queenMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, BLACK_QUEEN, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                queenMoves ^= (1ull << capturePos);
                capturePos = __builtin_ctzll(queenMoves);
            }

        }
        else if(currentSquare & board->black.k){ // found a king

            PieceBoard kingMoves = basicKingMasks[square] & ~myBoard;
            SquareNum capturePos = __builtin_ctzll(kingMoves);
            while(kingMoves){

                MoveFlag code = ((1ull << capturePos) & opBoard) ? CAPTURE : QUIET;
                Piece captured = code ? whatPiece(board, 1ull << capturePos) : NONE;

                moves[pos++] = buildMove(square, capturePos, code, BLACK_KING, captured, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);

                kingMoves ^= (1ull << capturePos);
                capturePos = __builtin_ctzll(kingMoves);
            }

            // also have to check for castling moves
            if(!(432345564227567616ull & wholeBoard) && (board->castling & (uint16_t)2)){ // black has the right to castle kingside

                BitBoard temp = *board;
                temp.whiteToMove = 1;

                if(!isSquareAttacked(&temp, E8num) && !isSquareAttacked(&temp, F8num) && !isSquareAttacked(&temp, G8num)){
                    moves[pos++] = buildMove(square, G8num, KINGSIDE_CASTLE, BLACK_KING, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }

            }

            if(!(8070450532247928832ull & wholeBoard) && (board->castling & (uint16_t)1)){ // black has the right to castle queenside
                BitBoard temp = *board;
                temp.whiteToMove = 1;

                if(!isSquareAttacked(&temp, E8num) && !isSquareAttacked(&temp, D8num) && !isSquareAttacked(&temp, C8num)){
                    moves[pos++] = buildMove(square, C8num, QUEENSIDE_CASTLE, BLACK_KING, NONE, board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
                }
            }

        }

        pieces ^= currentSquare;
        square = __builtin_ctzll(pieces);
        currentSquare = 1ull << square;

    }

    return pos;

}
