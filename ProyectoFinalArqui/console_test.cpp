#include "tetris_api.h"

#include <array>
#include <cstddef>
#include <iostream>

namespace {
constexpr std::size_t kBoardCells = 10u * 20u;

bool CopyBoard(std::array<std::uint8_t, kBoardCells>& board) {
    Tetris_CopyBoard(board.data());
    return true;
}

int CountBlocks(const std::array<std::uint8_t, kBoardCells>& board) {
    int count = 0;
    for (const std::uint8_t cell : board) {
        if (cell != 0) {
            ++count;
        }
    }
    return count;
}

bool SameBoard(const std::array<std::uint8_t, kBoardCells>& left,
               const std::array<std::uint8_t, kBoardCells>& right) {
    return left == right;
}

std::uint32_t NextRandom(std::uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}
}

int main() {
    std::array<std::uint8_t, kBoardCells> board{};
    std::array<std::uint8_t, kBoardCells> before{};
    std::array<std::uint8_t, 16> nextPiece{};

    Tetris_Init(1u); // Semilla fija para que la prueba sea repetible.
    Tetris_CopyNextPiece(nextPiece.data());
    int previewBlocks = 0;
    for (const std::uint8_t cell : nextPiece) {
        if (cell != 0) {
            if (cell > 7) {
                std::cerr << "FALLO: color invalido en la vista previa.\n";
                return 1;
            }
            ++previewBlocks;
        }
    }
    if (previewBlocks != 4) {
        std::cerr << "FALLO: la siguiente pieza no tiene cuatro bloques.\n";
        return 1;
    }

    CopyBoard(board);
    if (CountBlocks(board) != 4) {
        std::cerr << "FALLO: la pieza inicial no tiene cuatro bloques.\n";
        return 1;
    }

    if (!Tetris_RotateCW()) {
        std::cerr << "FALLO: la rotación inicial válida fue rechazada.\n";
        return 1;
    }
    CopyBoard(board);
    if (CountBlocks(board) != 4) {
        std::cerr << "FALLO: la rotación cambió el número de bloques.\n";
        return 1;
    }

    // Lleva la pieza hasta la pared izquierda. El siguiente movimiento
    // debe ser rechazado y dejar intacto el tablero visible.
    while (Tetris_MoveLeft()) {
    }
    CopyBoard(before);
    if (Tetris_MoveLeft() != 0) {
        std::cerr << "FALLO: se permitió atravesar el borde izquierdo.\n";
        return 1;
    }
    CopyBoard(board);
    if (!SameBoard(before, board)) {
        std::cerr << "FALLO: el rechazo de colisión alteró el tablero.\n";
        return 1;
    }

    while (Tetris_MoveRight()) {
    }
    CopyBoard(before);
    if (Tetris_MoveRight() != 0) {
        std::cerr << "FALLO: se permitió atravesar el borde derecho.\n";
        return 1;
    }
    CopyBoard(board);
    if (!SameBoard(before, board)) {
        std::cerr << "FALLO: el rechazo del borde derecho alteró el tablero.\n";
        return 1;
    }

    // La gravedad hace que las piezas se fijen unas sobre otras. Al llegar
    // a una colisión de aparición el backend debe anunciar fin de juego.
    for (int tick = 0; tick < 5000 && !Tetris_IsGameOver(); ++tick) {
        Tetris_Tick();
    }
    if (!Tetris_IsGameOver()) {
        std::cerr << "FALLO: no se detectó la colisión con piezas fijas.\n";
        return 1;
    }

    // Prueba de regresión para limpieza de filas: juega partidas reproducibles
    // con movimientos variados hasta encontrar y procesar al menos una línea.
    bool clearedLine = false;
    std::uint32_t randomState = 0x4D41534Du;
    for (std::uint32_t game = 1; game <= 512 && !clearedLine; ++game) {
        Tetris_Init(game * 7919u);
        int pieces = 0;
        while (!Tetris_IsGameOver() && pieces < 40 && !clearedLine) {
            const int rotations = static_cast<int>(NextRandom(randomState) % 4u);
            for (int i = 0; i < rotations; ++i) {
                Tetris_RotateCW();
            }

            const int moves = static_cast<int>(NextRandom(randomState) % 9u) - 4;
            if (moves < 0) {
                for (int i = 0; i < -moves; ++i) {
                    if (!Tetris_MoveLeft()) break;
                }
            } else {
                for (int i = 0; i < moves; ++i) {
                    if (!Tetris_MoveRight()) break;
                }
            }

            while (Tetris_SoftDrop()) {
            }
            ++pieces;
            clearedLine = Tetris_GetScore() > 0;
        }
    }
    if (!clearedLine) {
        std::cerr << "FALLO: no se alcanzó a verificar la limpieza de líneas.\n";
        return 1;
    }

    std::cout << "OK: vista previa, rotación, límites, colisiones y limpieza de línea.\n";
    return 0;
}
