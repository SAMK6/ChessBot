import chess
import random
import sys


def square_translator(square):
    file = 7 - chess.square_file(square)
    rank = chess.square_rank(square)
    return file + (8 * rank)


def piece_code(piece):
    # black pieces are 0-5, white are 6-11, in the order p, n, b, r, q, k
    # python-chess piece types are PAWN=1 ... KING=6
    return (6 if piece.color == chess.WHITE else 0) + (piece.piece_type - 1)


def classify_move(board, move):

    if board.is_castling(move):
        return 2 if board.is_kingside_castling(move) else 3

    if board.is_en_passant(move):
        return 5

    if move.promotion:
        promo_offset = {chess.KNIGHT: 0, chess.BISHOP: 1, chess.ROOK: 2, chess.QUEEN: 3}[move.promotion]
        return (12 if board.is_capture(move) else 8) + promo_offset

    if board.is_capture(move):
        return 4

    if board.piece_at(move.from_square).piece_type == chess.PAWN:
        if abs(chess.square_rank(move.to_square) - chess.square_rank(move.from_square)) == 2:
            return 1

    return 0


def get_captured_piece(board, move):
    if board.is_en_passant(move):
        # the captured pawn is always the enemy pawn
        return 0 if board.turn == chess.WHITE else 6
    captured = board.piece_at(move.to_square)
    return 12 if captured is None else piece_code(captured)  # 12 = NONE


def get_castling_bits(board):
    # same layout as the BitBoard castling field:
    # bit 3 white kingside, bit 2 white queenside, bit 1 black kingside, bit 0 black queenside
    return (
        (board.has_kingside_castling_rights(chess.WHITE) << 3)
        | (board.has_queenside_castling_rights(chess.WHITE) << 2)
        | (board.has_kingside_castling_rights(chess.BLACK) << 1)
        | (board.has_queenside_castling_rights(chess.BLACK) << 0)
    )


def get_en_passant_square(board):
    # square number of the previous en passant square, 0 if there was none
    if board.ep_square is None:
        return 0
    return square_translator(board.ep_square)


def encode_move(board, move):
    from_sq = square_translator(move.from_square)
    to_sq = square_translator(move.to_square)
    misc = classify_move(board, move)
    piece = piece_code(board.piece_at(move.from_square))
    captured = get_captured_piece(board, move)
    castling = get_castling_bits(board)
    ep = get_en_passant_square(board)
    halfmove = board.halfmove_clock

    return (
        from_sq
        | (to_sq << 6)
        | (misc << 12)
        | (piece << 16)
        | (captured << 20)
        | (castling << 24)
        | (ep << 28)
        | (halfmove << 34)
    )


if len(sys.argv) < 2:
    print("No parameter was passed!")
    sys.exit(1)

input_file = sys.argv[1]

with open(input_file) as f:
    for line in f:

        FEN = line.strip('\ufeff').strip('\n')

        board = chess.Board()
        board.set_fen(FEN)

        moves = list(board.legal_moves)
        if len(moves) == 0:
            continue

        move = random.choice(moves)

        print(FEN)
        print(encode_move(board, move))

        board.push(move)
        print(board.fen(en_passant='fen'))