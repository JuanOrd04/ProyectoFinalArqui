#pragma once

#include <cstdint>

// Interfaz C para enlazar C++ con el backend MASM Win32 (cdecl).
// El tablero es una copia de 200 bytes en orden por filas: y * 10 + x.
// 0 = celda vacía; 1..7 = color del tetrominó.
extern "C" {
    void Tetris_Init(std::uint32_t seed);
    int Tetris_MoveLeft(void);       // 1 si movió; 0 si una colisión lo impidió.
    int Tetris_MoveRight(void);
    int Tetris_SoftDrop(void);       // 0 al fijar una pieza al encontrar obstáculo.
    int Tetris_RotateCW(void);       // 1 si aplicó la rotación; 0 si colisiona.
    void Tetris_Tick(void);          // Un paso de gravedad; fija/genera si hace falta.
    void Tetris_CopyBoard(std::uint8_t* out200);
    void Tetris_CopyNextPiece(std::uint8_t* out16);
    int Tetris_GetScore(void);
    int Tetris_IsGameOver(void);
}
