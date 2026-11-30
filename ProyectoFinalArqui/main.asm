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

; Comprueba la pieza activa en la posición [x,y] recibida por la pila.
; Retorna EAX=1 si cabe; EAX=0 si toca un borde o una celda fija.
CanPlaceAt PROC
    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi

    mov  esi, OFFSET activeMatrix
    xor  ebx, ebx                 ; índice de fila de la matriz
CPA_Row:
    cmp  ebx, 4
    jae  CPA_Yes
    xor  edi, edi                 ; índice de columna
CPA_Column:
    cmp  edi, 4
    jae  CPA_NextRow
    mov  eax, ebx
    shl  eax, 2
    add  eax, edi
    cmp  BYTE PTR [esi+eax], 0
    je   CPA_NextColumn

    ; X del bloque: posición candidata + columna.
    mov  eax, DWORD PTR [ebp+8]
    add  eax, edi
    test eax, eax
    js   CPA_No
    cmp  eax, BOARD_W
    jae  CPA_No
    mov  edx, eax                 ; conservar x de tablero en EDX

    ; Y del bloque: puede estar sobre el borde superior al rotar,
    ; pero nunca debajo del tablero.
    mov  eax, DWORD PTR [ebp+12]
    add  eax, ebx
    cmp  eax, BOARD_H
    jae  CPA_No
    test eax, eax
    js   CPA_NextColumn

    imul eax, BOARD_W
    add  eax, edx
    cmp  BYTE PTR boardData[eax], 0
    jne  CPA_No

CPA_NextColumn:
    inc  edi
    jmp  CPA_Column
CPA_NextRow:
    inc  ebx
    jmp  CPA_Row
CPA_Yes:
    mov  eax, 1
    jmp  CPA_Done
CPA_No:
    xor  eax, eax
CPA_Done:
    pop  edi
    pop  esi
    pop  ebx
    pop  ebp
    ret
CanPlaceAt ENDP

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

; int Tetris_MoveLeft(void): 1 si se movió, 0 si la colisión lo impidió.
Tetris_MoveLeft PROC
    cmp  gameOverValue, 0
    jne  TML_No
    mov  eax, pieceX
    dec  eax
    push pieceY
    push eax
    call CanPlaceAt
    add  esp, 8
    test eax, eax
    jz   TML_No
    dec  pieceX
    mov  eax, 1
    ret
TML_No:
    xor  eax, eax
    ret
Tetris_MoveLeft ENDP

; int Tetris_MoveRight(void)
Tetris_MoveRight PROC
    cmp  gameOverValue, 0
    jne  TMR_No
    mov  eax, pieceX
    inc  eax
    push pieceY
    push eax
    call CanPlaceAt
    add  esp, 8
    test eax, eax
    jz   TMR_No
    inc  pieceX
    mov  eax, 1
    ret
TMR_No:
    xor  eax, eax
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
