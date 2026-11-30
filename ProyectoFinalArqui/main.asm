; Backend de Tetris para MASM x86 / Win32.
; ABI: Microsoft C (cdecl), argumentos en pila, resultado entero en EAX.
; El frontend C++ solo usa las funciones publicadas al final de este archivo.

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
matrixBackup   BYTE MATRIX_CELLS DUP(0)
matrixRotated  BYTE MATRIX_CELLS DUP(0)
pieceX          SDWORD 3
pieceY          SDWORD 0
pieceColor      DWORD 0
nextPieceIndex  DWORD 0
scoreValue      DWORD 0
gameOverValue   DWORD 0
rngState        DWORD 1
candidateX      SDWORD 0
candidateY      SDWORD 0
rowIndex        DWORD 0
columnIndex     DWORD 0
lineIndex       DWORD 0
sourceRow       DWORD 0
destRow         DWORD 0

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

; Avanza el LCG y escoge la siguiente forma (índice de 0 a 6).
RollNextPiece PROC
    mov  eax, rngState
    imul eax, eax, 1664525
    add  eax, 1013904223
    mov  rngState, eax
    xor  edx, edx
    mov  ecx, 7
    div  ecx
    mov  nextPieceIndex, edx
    ret
RollNextPiece ENDP

; Convierte la forma prevista en pieza activa, comprueba su aparición y
; calcula la forma que aparecerá después para que el frontend la dibuje.
SpawnPiece PROC
    push ebx
    push esi
    push edi
    mov  edx, nextPieceIndex
    mov  pieceColor, edx
    inc  pieceColor                ; color 1..7
    shl  edx, 2                   ; cada entrada de la tabla ocupa un DWORD
    mov  esi, DWORD PTR shapePointers[edx]
    mov  edi, OFFSET activeMatrix
    mov  ecx, MATRIX_CELLS
    rep  movsb
    mov  pieceX, 3
    mov  pieceY, 0
    push 0
    push 3
    call CanPlaceAt
    add  esp, 8
    test eax, eax
    jnz  SP_Done
    mov  gameOverValue, 1
SP_Done:
    call RollNextPiece
    pop  edi
    pop  esi
    pop  ebx
    ret
SpawnPiece ENDP

; Borra una línea y desplaza todas las filas superiores una posición abajo.
ClearFullLines PROC
    push ebx
    push esi
    push edi
    cld                           ; REP MOVSB siempre avanza hacia filas inferiores
    mov  lineIndex, BOARD_H-1
CFL_CheckRow:
    cmp  lineIndex, 0
    jl   CFL_Done
    mov  eax, lineIndex
    imul eax, BOARD_W
    mov  esi, eax
    xor  ebx, ebx
CFL_CheckCell:
    cmp  ebx, BOARD_W
    jae  CFL_Full
    cmp  BYTE PTR boardData[esi+ebx], 0
    je   CFL_NotFull
    inc  ebx
    jmp  CFL_CheckCell
CFL_Full:
    ; Copia cada fila superior una posición hacia abajo, de abajo arriba.
    mov  eax, lineIndex
    mov  sourceRow, eax
CFL_ShiftRows:
    cmp  sourceRow, 0
    jle  CFL_ClearTop
    mov  eax, sourceRow
    dec  eax
    imul eax, BOARD_W
    lea  esi, boardData[eax]       ; REP MOVSB necesita direcciones, no índices
    mov  eax, sourceRow
    imul eax, BOARD_W
    lea  edi, boardData[eax]
    mov  ecx, BOARD_W
    rep  movsb
    dec  sourceRow
    jmp  CFL_ShiftRows
CFL_ClearTop:
    mov  BYTE PTR boardData, 0
    mov  BYTE PTR boardData+1, 0
    mov  BYTE PTR boardData+2, 0
    mov  BYTE PTR boardData+3, 0
    mov  BYTE PTR boardData+4, 0
    mov  BYTE PTR boardData+5, 0
    mov  BYTE PTR boardData+6, 0
    mov  BYTE PTR boardData+7, 0
    mov  BYTE PTR boardData+8, 0
    mov  BYTE PTR boardData+9, 0
    add  scoreValue, 100
    ; La fila que acaba de caer puede contener otra línea completa.
    jmp  CFL_CheckRow
CFL_NotFull:
    dec  lineIndex
    jmp  CFL_CheckRow
CFL_Done:
    pop  edi
    pop  esi
    pop  ebx
    ret
ClearFullLines ENDP

; Fija los cuatro bloques, limpia líneas y crea la siguiente pieza.
LockPiece PROC
    push ebx
    push esi
    push edi
    xor  ebx, ebx                 ; índice de celda de la matriz activa
LP_Cell:
    cmp  ebx, MATRIX_CELLS
    jae  LP_Clear
    cmp  BYTE PTR activeMatrix[ebx], 0
    je   LP_Next
    mov  eax, ebx
    shr  eax, 2                   ; fila local
    add  eax, pieceY
    test eax, eax
    js   LP_Next                  ; parte sobre el tablero al terminar
    imul eax, BOARD_W
    mov  edx, ebx
    and  edx, 3                   ; columna local
    add  edx, pieceX
    add  eax, edx
    mov  edx, pieceColor
    mov  BYTE PTR boardData[eax], dl
LP_Next:
    inc  ebx
    jmp  LP_Cell
LP_Clear:
    call ClearFullLines
    call SpawnPiece
    pop  edi
    pop  esi
    pop  ebx
    ret
LockPiece ENDP

; Baja una fila si es posible. Si no, fija la pieza y genera otra.
StepDown PROC
    push ebp
    mov  ebp, esp
    push ebx
    mov  eax, pieceY
    inc  eax
    push eax
    push pieceX
    call CanPlaceAt
    add  esp, 8
    test eax, eax
    jz   SD_Lock
    inc  pieceY
    mov  eax, 1
    jmp  SD_Done
SD_Lock:
    call LockPiece
    xor  eax, eax
SD_Done:
    pop  ebx
    pop  ebp
    ret
StepDown ENDP

; void Tetris_Init(uint32_t seed)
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
    call RollNextPiece
    call SpawnPiece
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

; int Tetris_SoftDrop(void): intenta bajar una celda; fija al encontrar obstáculo.
Tetris_SoftDrop PROC
    cmp  gameOverValue, 0
    jne  TSD_No
    call StepDown
    ret
TSD_No:
    xor  eax, eax
    ret
Tetris_SoftDrop ENDP

; int Tetris_RotateCW(void): rota la matriz 4x4 y revierte si colisiona.
Tetris_RotateCW PROC
    push ebx
    push esi
    push edi
    cmp  gameOverValue, 0
    jne  TR_NoMove
    mov  esi, OFFSET activeMatrix
    mov  edi, OFFSET matrixBackup
    mov  ecx, MATRIX_CELLS
    cld
    rep  movsb                    ; respalda la matriz para poder revertir
    xor  ebx, ebx                 ; r = 0
TR_Row:
    cmp  ebx, 4
    jae  TR_Test
    xor  esi, esi                 ; c = 0
TR_Column:
    cmp  esi, 4
    jae  TR_NextRow
    ; rotada[r,c] = original[3-c,r] (giro horario).
    mov  eax, 3
    sub  eax, esi
    shl  eax, 2
    add  eax, ebx
    mov  al, BYTE PTR matrixBackup[eax]
    mov  edx, ebx
    shl  edx, 2
    add  edx, esi
    mov  BYTE PTR matrixRotated[edx], al
    inc  esi
    jmp  TR_Column
TR_NextRow:
    inc  ebx
    jmp  TR_Row
TR_Test:
    mov  esi, OFFSET matrixRotated
    mov  edi, OFFSET activeMatrix
    mov  ecx, MATRIX_CELLS
    rep  movsb
    push pieceY
    push pieceX
    call CanPlaceAt
    add  esp, 8
    test eax, eax
    jnz  TR_Yes
    mov  esi, OFFSET matrixBackup
    mov  edi, OFFSET activeMatrix
    mov  ecx, MATRIX_CELLS
    rep  movsb                    ; conserva la orientación previa
    xor  eax, eax
    jmp  TR_Done
TR_Yes:
    mov  eax, 1
    jmp  TR_Done
TR_NoMove:
    xor  eax, eax
TR_Done:
    pop  edi
    pop  esi
    pop  ebx
    ret
Tetris_RotateCW ENDP

; void Tetris_Tick(void): un paso de gravedad si el juego sigue activo.
Tetris_Tick PROC
    cmp  gameOverValue, 0
    jne  TT_Done
    call StepDown
TT_Done:
    ret
Tetris_Tick ENDP

; void Tetris_CopyBoard(uint8_t* out200): copia tablero fijo + pieza activa.
Tetris_CopyBoard PROC
    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi
    mov  edi, DWORD PTR [ebp+8]
    test edi, edi
    jz   TCB_Done
    mov  esi, OFFSET boardData
    mov  ecx, BOARD_CELLS
    cld
    rep  movsb
    xor  ebx, ebx
TCB_Cell:
    cmp  ebx, MATRIX_CELLS
    jae  TCB_Done
    cmp  BYTE PTR activeMatrix[ebx], 0
    je   TCB_Next
    mov  eax, ebx
    shr  eax, 2
    add  eax, pieceY
    test eax, eax
    js   TCB_Next
    cmp  eax, BOARD_H
    jae  TCB_Next
    imul eax, BOARD_W
    mov  edx, ebx
    and  edx, 3
    add  edx, pieceX
    cmp  edx, 0
    jl   TCB_Next
    cmp  edx, BOARD_W
    jae  TCB_Next
    add  eax, edx
    mov  ecx, DWORD PTR [ebp+8]
    mov  edx, pieceColor
    mov  BYTE PTR [ecx+eax], dl
TCB_Next:
    inc  ebx
    jmp  TCB_Cell
TCB_Done:
    pop  edi
    pop  esi
    pop  ebx
    pop  ebp
    ret
Tetris_CopyBoard ENDP

; void Tetris_CopyNextPiece(uint8_t* out16): copia la próxima forma como
; matriz 4x4; los bloques llevan el color 1..7 y las celdas vacías valen 0.
Tetris_CopyNextPiece PROC
    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi
    mov  edi, DWORD PTR [ebp+8]
    test edi, edi
    jz   TCNP_Done
    mov  edx, nextPieceIndex
    shl  edx, 2
    mov  esi, DWORD PTR shapePointers[edx]
    mov  edx, nextPieceIndex
    inc  edx                       ; valor de color para celdas ocupadas
    xor  ebx, ebx
TCNP_Cell:
    cmp  ebx, MATRIX_CELLS
    jae  TCNP_Done
    cmp  BYTE PTR [esi+ebx], 0
    je   TCNP_Empty
    mov  BYTE PTR [edi+ebx], dl
    jmp  TCNP_Next
TCNP_Empty:
    mov  BYTE PTR [edi+ebx], 0
TCNP_Next:
    inc  ebx
    jmp  TCNP_Cell
TCNP_Done:
    pop  edi
    pop  esi
    pop  ebx
    pop  ebp
    ret
Tetris_CopyNextPiece ENDP

; int Tetris_GetScore(void)
Tetris_GetScore PROC
    mov  eax, scoreValue
    ret
Tetris_GetScore ENDP

; int Tetris_IsGameOver(void)
Tetris_IsGameOver PROC
    mov  eax, gameOverValue
    ret
Tetris_IsGameOver ENDP

END
