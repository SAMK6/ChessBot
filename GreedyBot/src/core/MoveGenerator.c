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

// Castling rights to keep when a move starts or ends on each square.
// Bits: 8 = white kingside, 4 = white queenside,
//       2 = black kingside, 1 = black queenside
static const uint8_t castleKeep[64] = {
//   H   G   F   E   D   C   B   A
     7, 15, 15,  3, 15, 15, 15, 11,  // rank 1
    15, 15, 15, 15, 15, 15, 15, 15,  // rank 2
    15, 15, 15, 15, 15, 15, 15, 15,  // rank 3
    15, 15, 15, 15, 15, 15, 15, 15,  // rank 4
    15, 15, 15, 15, 15, 15, 15, 15,  // rank 5
    15, 15, 15, 15, 15, 15, 15, 15,  // rank 6
    15, 15, 15, 15, 15, 15, 15, 15,  // rank 7
    13, 15, 15, 12, 15, 15, 15, 14   // rank 8
};

void makeMove(BitBoard *board, const Move move){

    
    // break the move down into its parts
    const Square startSquare = 1ull << (move & startMask);
    const Square endSquare = 1ull << ((move & endMask) >> 6);
    const Piece movedPiece = (move & pieceMask) >> 16;
    const Piece capturedPiece = (move & capPieceMask) >> 20;
    const int whitesTurn = board->whiteToMove;


    // pointer tricks that depend on the bitboard structure but reduce control flow
    // please forgive me for these sins
    PieceBoard *movedPieceBoard = ((PieceBoard*)board + movedPiece);
    PieceBoard *capturedPieceBoard = ((PieceBoard*)board + capturedPiece);
    RawBoard *friendlyPieces = ((RawBoard*)board + whitesTurn);
    PieceBoard *friendlyBoard = (&(board->blackPieces) + whitesTurn);
    PieceBoard *enemyPieces = (&(board->blackPieces) + !whitesTurn);


    // the move mask has a 1 on the start and end square and 0s everywhere else, 
    // so XORing it with the bitboard of the moved piece toggels off the start bit where the piece started 
    // and toggles on the end square where the piece ends
    *movedPieceBoard ^= startSquare | endSquare;
    *friendlyBoard ^= startSquare | endSquare;

    // reset the enpassant square as it will get updated later if this was a double pawn push
    board->enPassant = 0ull;

    // update castling rights if a move started or ended on a relevant castling square
    board->castling &= castleKeep[(move & startMask)] & castleKeep[((move & endMask) >> 6)];

    // update the other data starting with move counter
    board->moves += (uint16_t)!whitesTurn; // if it was black that just moved we update the move counter

    // update the halfmove clock according to if the move was a pawn move capture or neither
    board->halfMoves = (movedPiece == BLACK_PAWN || movedPiece == WHITE_PAWN || (move & isCaptureMask)) ? 0 : board->halfMoves + 1;

    // finally we switch the player to move
    board->whiteToMove = !board->whiteToMove;


    // now handle special moves
    switch ((move & miscMask) >> 12){
    case DOUBLE_PAWN_PUSH:
        board->enPassant = whitesTurn ? endSquare >> 8 : endSquare << 8;
        break;
    case KINGSIDE_CASTLE:
        friendlyPieces->r ^= whitesTurn ? whiteKingsideCastle : blackKingsideCastle;
        *friendlyBoard ^= whitesTurn ? whiteKingsideCastle : blackKingsideCastle;
        break;
    case QUEENSIDE_CASTLE:
        friendlyPieces->r ^= whitesTurn ? whiteQueensideCastle : blackQueensideCastle;
        *friendlyBoard ^= whitesTurn ? whiteQueensideCastle : blackQueensideCastle;
        break;
    case EN_PASSANT_CAPTURE:
        *capturedPieceBoard ^= (whitesTurn ? endSquare >> 8 : endSquare << 8);
        *enemyPieces ^= (whitesTurn ? endSquare >> 8 : endSquare << 8);
        break;
    default:
        break;
    }

    // remove the captured piece in the non enpassant case
    if ((move & isCaptureMask) && (((move & miscMask) >> 12) != EN_PASSANT_CAPTURE)) {
        *capturedPieceBoard ^= endSquare;
        *enemyPieces ^= endSquare;
    }

    // swap the pawn for the promo piece if its a promotion
    if (move & isPromoMask) {
        *movedPieceBoard ^= endSquare;
        *((PieceBoard*)friendlyPieces + 1 + ((move & promoPieceMask) >> 12)) ^= endSquare;
    }

    return;

}

void unmakeMove(BitBoard* board, const Move move){

    
    // break the move down into its parts
    const Square startSquare = 1ull << (move & startMask);
    const Square endSquare = 1ull << ((move & endMask) >> 6);
    const uint8_t misc = (move & miscMask) >> 12;
    const Piece movedPiece = (move & pieceMask) >> 16;
    const Piece capturedPiece = (move & capPieceMask) >> 20;
    const uint8_t previousCastling = (move & castlingMask) >> 24;
    const Square previousEnPassant = (1ull << ((move & enPassantMask) >> 28)) & ~1ull;
    const uint16_t previousHalfMoves = (move & halfMoveMask) >> 34;
    const int whitesTurn = !board->whiteToMove; // this is to represent whos turn it was before the move we are undoing was played



    // pointer tricks that depend on the bitboard structure but reduce control flow
    // please forgive me for these sins
    PieceBoard *movedPieceBoard = ((PieceBoard*)board + movedPiece);
    PieceBoard *capturedPieceBoard = ((PieceBoard*)board + capturedPiece);
    RawBoard *friendlyPieces = ((RawBoard*)board + whitesTurn);
    PieceBoard *friendlyBoard = (&(board->blackPieces) + whitesTurn);
    PieceBoard *enemyPieces = (&(board->blackPieces) + !whitesTurn);


    // the move mask has a 1 on the start and end square and 0s everywhere else, 
    // so XORing it with the bitboard of the moved piece toggels off the start bit where the piece started 
    // and toggles on the end square where the piece ends
    *movedPieceBoard ^= startSquare | endSquare;
    *friendlyBoard ^= startSquare | endSquare;

    // reset the enpassant square as it will get updated later if this was a double pawn push
    board->enPassant = previousEnPassant;

    // update castling rights if a move started or ended on a relevant castling square
    board->castling = previousCastling;

    // update the other data starting with move counter
    board->moves -= (uint16_t)!whitesTurn; // if it was black that just moved we update the move counter

    // update the halfmove clock according to if the move was a pawn move capture or neither
    board->halfMoves = previousHalfMoves;

    // finally we switch the player to move
    board->whiteToMove = !board->whiteToMove;


    // now handle special moves
    switch (misc){
    case KINGSIDE_CASTLE:
        friendlyPieces->r ^= whitesTurn ? whiteKingsideCastle : blackKingsideCastle;
        *friendlyBoard ^= whitesTurn ? whiteKingsideCastle : blackKingsideCastle;
        break;
    case QUEENSIDE_CASTLE:
        friendlyPieces->r ^= whitesTurn ? whiteQueensideCastle : blackQueensideCastle;
        *friendlyBoard ^= whitesTurn ? whiteQueensideCastle : blackQueensideCastle;
        break;
    case EN_PASSANT_CAPTURE:
        *capturedPieceBoard ^= (whitesTurn ? endSquare >> 8 : endSquare << 8);
        *enemyPieces ^= (whitesTurn ? endSquare >> 8 : endSquare << 8);
        break;
    default:
        break;
    }

    // remove the captured piece in the non enpassant case
    if ((move & isCaptureMask) && (misc != EN_PASSANT_CAPTURE)) {
        *capturedPieceBoard ^= endSquare;
        *enemyPieces ^= endSquare;
    }

    // swap the pawn for the promo piece if its a promotion
    if (move & isPromoMask) {
        *movedPieceBoard ^= endSquare;
        *((PieceBoard*)friendlyPieces + 1 + ((move & promoPieceMask) >> 12)) ^= endSquare;
    }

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
                moves[pos++] = buildMove(square, __builtin_ctzll(enPassantCaps), EN_PASSANT_CAPTURE, WHITE_PAWN, whatPiece(board, enPassantCaps >> 8), board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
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
                moves[pos++] = buildMove(square, __builtin_ctzll(enPassantCaps), EN_PASSANT_CAPTURE, BLACK_PAWN, whatPiece(board, enPassantCaps << 8), board->castling, (board->enPassant ? __builtin_ctzll(board->enPassant) : 0), board->halfMoves);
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
