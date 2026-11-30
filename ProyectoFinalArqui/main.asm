; Backend de Tetris para MASM x86 / Win32.
; ABI: Microsoft C (cdecl), argumentos en pila, resultado entero en EAX.

.386
.model flat, C
option casemap:none
.stack 4096

BOARD_W       EQU 10
BOARD_H       EQU 20
BOARD_CELLS   EQU BOARD_W * BOARD_H
MATRIX_CELLS  EQU 16

.data
; Tablero fijo: 0 = vacío; 1..7 = color/tipo de tetrominó.
boardData       BYTE BOARD_CELLS DUP(0)
activeMatrix    BYTE MATRIX_CELLS DUP(0)
matrixBackup    BYTE MATRIX_CELLS DUP(0)
matrixRotated   BYTE MATRIX_CELLS DUP(0)
pieceX          SDWORD 3
pieceY          SDWORD 0
pieceColor      DWORD 0
nextPieceIndex  DWORD 0
scoreValue      DWORD 0
gameOverValue   DWORD 0
rngState        DWORD 1

; Siete matrices 4x4. Cada celda se guarda por filas como byte 0/1.
shapeI       BYTE 0,0,0,0, 1,1,1,1, 0,0,0,0, 0,0,0,0
shapeO       BYTE 0,0,0,0, 0,1,1,0, 0,1,1,0, 0,0,0,0
shapeT       BYTE 0,0,0,0, 1,1,1,0, 0,1,0,0, 0,0,0,0
shapeS       BYTE 0,0,0,0, 0,1,1,0, 1,1,0,0, 0,0,0,0
shapeZ       BYTE 0,0,0,0, 1,1,0,0, 0,1,1,0, 0,0,0,0
shapeJ       BYTE 0,0,0,0, 1,0,0,0, 1,1,1,0, 0,0,0,0
shapeL       BYTE 0,0,0,0, 0,0,1,0, 1,1,1,0, 0,0,0,0
shapePointers DWORD OFFSET shapeI, OFFSET shapeO, OFFSET shapeT
              DWORD OFFSET shapeS, OFFSET shapeZ, OFFSET shapeJ, OFFSET shapeL

.code

PUBLIC Tetris_Init
PUBLIC Tetris_MoveLeft
PUBLIC Tetris_MoveRight
PUBLIC Tetris_SoftDrop
PUBLIC Tetris_RotateCW
PUBLIC Tetris_Tick
PUBLIC Tetris_CopyBoard
PUBLIC Tetris_CopyNextPiece
PUBLIC Tetris_GetScore
PUBLIC Tetris_IsGameOver

; Inicializa el tablero a cero y configura el estado inicial.
Tetris_Init PROC
    push ebp
    mov  ebp, esp
    push ecx
    push edi
    cld
    mov  edi, OFFSET boardData
    xor  eax, eax
    mov  ecx, BOARD_CELLS
    rep  stosb
    mov  scoreValue, 0
    mov  gameOverValue, 0
    mov  eax, DWORD PTR [ebp+8]
    test eax, eax
    jnz  TI_SeedReady
    mov  eax, 1
TI_SeedReady:
    mov  rngState, eax
    pop  edi
    pop  ecx
    pop  ebp
    ret
Tetris_Init ENDP

Tetris_MoveLeft PROC
    xor eax, eax
    ret
Tetris_MoveLeft ENDP

Tetris_MoveRight PROC
    xor eax, eax
    ret
Tetris_MoveRight ENDP

Tetris_SoftDrop PROC
    xor eax, eax
    ret
Tetris_SoftDrop ENDP

Tetris_RotateCW PROC
    xor eax, eax
    ret
Tetris_RotateCW ENDP

Tetris_Tick PROC
    ret
Tetris_Tick ENDP

Tetris_CopyBoard PROC
    ret
Tetris_CopyBoard ENDP

Tetris_CopyNextPiece PROC
    ret
Tetris_CopyNextPiece ENDP

Tetris_GetScore PROC
    mov eax, scoreValue
    ret
Tetris_GetScore ENDP

Tetris_IsGameOver PROC
    mov eax, gameOverValue
    ret
Tetris_IsGameOver ENDP

END
