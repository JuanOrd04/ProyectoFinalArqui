#include "tetris_api.h"

#include <raylib.h>

#include <array>
#include <cstdint>

namespace
{
    constexpr int kBoardWidth = 10;
    constexpr int kBoardHeight = 20;
    constexpr int kCellSize = 26;
    constexpr int kBoardLeft = 48;
    constexpr int kBoardTop = 68;
    constexpr float kFallPeriod = 0.55f;
    constexpr float kSoftDropPeriod = 0.06f;
    constexpr int kWindowWidth = 640;
    constexpr int kWindowHeight = 620;
    constexpr float kUiScale = 1.5f;
    constexpr int kHistoryCapacity = 10;
    constexpr int kMenuBlockSize = 56;
    constexpr int kMenuBlocksCount = 6;
    constexpr int kMenuButtonW = kMenuBlocksCount * kMenuBlockSize; // 336
    constexpr int kMenuButtonH = kMenuBlockSize;                    // 56
    constexpr int kMenuButtonX = (kWindowWidth - kMenuButtonW) / 2; // 152
    constexpr int kMenuButtonY = 195;
    constexpr int kMenuButtonGap = 16;

    enum class Screen { Menu, Playing, History, Credits };

    constexpr std::array<Color, 8> kFallbackColors
    {
        {
            Color{ 24, 30, 43, 255 },
            Color{ 40, 205, 220, 255 }, // I
            Color{ 244, 207, 64, 255 }, // O
            Color{ 173, 95, 222, 255 }, // T
            Color{ 91, 205, 110, 255 }, // S
            Color{ 232, 78, 85, 255 },  // Z
            Color{ 75, 121, 229, 255 }, // J
            Color{ 240, 151, 63, 255 }  // L
        }
    };
    constexpr std::array<int, 8> kSpriteRows{ { 0, 4, 9, 2, 1, 6, 0, 8 } };
    constexpr std::array<int, 4> kMenuSpriteRows{ { 0, 2, 1, 9 } };
    constexpr std::array<Color, 4> kMenuAccents
    {
        {
            Color{ 99, 173, 255, 255 },
            Color{ 239, 107, 255, 255 },
            Color{ 140, 214, 0, 255 },
            Color{ 231, 156, 33, 255 }
        }
    };

    Texture2D gBlockTiles{};
    Texture2D gTetrisLogo{};
    Font gTetrisFont{};

    Vector2 GetVirtualMouse()
    {
        const Vector2 m = GetMousePosition();
        return Vector2{ m.x / kUiScale, m.y / kUiScale };
    }

    void DrawLabel(const char* text, float x, float y, float size, Color color)
    {
        if (gTetrisFont.texture.id != 0)
        {
            DrawTextEx(gTetrisFont, text, Vector2{ x, y }, size, 1.0f, color);
        }
        else
        {
            DrawText(text, static_cast<int>(x), static_cast<int>(y),
                static_cast<int>(size), color);
        }
    }

    Vector2 MeasureLabel(const char* text, float size)
    {
        if (gTetrisFont.texture.id != 0)
        {
            return MeasureTextEx(gTetrisFont, text, size, 1.0f);
        }
        return Vector2{ static_cast<float>(MeasureText(text, static_cast<int>(size))), size };
    }

    void DrawCenteredLabel(const char* text, float centerX, float y, float size, Color color)
    {
        const Vector2 dimensions = MeasureLabel(text, size);
        DrawLabel(text, centerX - dimensions.x / 2.0f, y, size, color);
    }

    Color TintColor(Color base, Color tint)
    {
        return Color
        {
            static_cast<unsigned char>((static_cast<unsigned int>(base.r) * tint.r) / 255u),
            static_cast<unsigned char>((static_cast<unsigned int>(base.g) * tint.g) / 255u),
            static_cast<unsigned char>((static_cast<unsigned int>(base.b) * tint.b) / 255u),
            base.a
        };
    }

    void DrawBlock(std::uint8_t type, int x, int y, int size,
        int spriteRow = -1, Color tint = WHITE)
    {
        if (type == 0)
        {
            DrawRectangle(x, y, size, size, Color{ 25, 31, 44, 255 });
            DrawRectangleLines(x, y, size, size, Color{ 12, 16, 25, 255 });
            return;
        }

        if (gBlockTiles.id != 0)
        {
            const int row = spriteRow >= 0 ? spriteRow : kSpriteRows[type <= 7 ? type : 1];
            const Rectangle source{ 8.0f, static_cast<float>(row * 8), 8.0f, 8.0f };
            const Rectangle destination
            {
                static_cast<float>(x),
                static_cast<float>(y),
                static_cast<float>(size),
                static_cast<float>(size)
            };

            DrawTexturePro(gBlockTiles, source, destination, Vector2{ 0.0f, 0.0f }, 0.0f, tint);
        }
        else
        {
            const Color fill = TintColor(type <= 7 ? kFallbackColors[type] : MAGENTA, tint);
            DrawRectangle(x, y, size, size, fill);
            DrawRectangle(x + 3, y + 3, size - 6, 3, Fade(WHITE, 0.3f));
        }
    }

    void DrawBoard(const std::array<std::uint8_t, kBoardWidth* kBoardHeight>& board)
    {
        DrawRectangle
        (
            kBoardLeft - 2,
            kBoardTop - 2,
            kBoardWidth * kCellSize + 4,
            kBoardHeight * kCellSize + 4,
            Color{ 12, 16, 25, 255 }
        );

        for (int row = 0; row < kBoardHeight; ++row)
        {
            for (int column = 0; column < kBoardWidth; ++column)
            {
                const int x = kBoardLeft + column * kCellSize;
                const int y = kBoardTop + row * kCellSize;
                const std::uint8_t type = board[row * kBoardWidth + column];
                DrawBlock(type, x + 1, y + 1, kCellSize - 2);
            }
        }
    }

    void DrawPanel(int score, const std::array<std::uint8_t, 16>& nextPiece, bool gameOver)
    {
        const int panelX = 352;
        if (gTetrisLogo.id != 0)
        {
            const float logoW = 180.0f;
            const float logoH = logoW * (static_cast<float>(gTetrisLogo.height) / static_cast<float>(gTetrisLogo.width));
            const Rectangle source{ 0.0f, 0.0f, static_cast<float>(gTetrisLogo.width), static_cast<float>(gTetrisLogo.height) };
            const Rectangle dest{ static_cast<float>(panelX + (224 - logoW) / 2.0f), 76.0f, logoW, logoH };
            DrawTexturePro(gTetrisLogo, source, dest, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        }
        else
        {
            DrawLabel("TETRIS", static_cast<float>(panelX), 78.0f, 34.0f, RAYWHITE);
        }

        DrawRectangle(panelX, 150, 224, 2, Color{ 49, 61, 82, 255 });

        DrawLabel("PUNTAJE ACTUAL", static_cast<float>(panelX), 176.0f, 18.0f, Color{ 139, 157, 183, 255 });
        DrawLabel(TextFormat("%06i", score), static_cast<float>(panelX), 204.0f, 34.0f, RAYWHITE);

        DrawLabel("SIGUIENTE", static_cast<float>(panelX), 262.0f, 18.0f, Color{ 139, 157, 183, 255 });
        DrawRectangle(panelX - 2, 290, 96, 96, Color{ 12, 16, 25, 255 });
        constexpr int previewCell = 22;
        for (int row = 0; row < 4; ++row)
        {
            for (int column = 0; column < 4; ++column)
            {
                const std::uint8_t type = nextPiece[row * 4 + column];
                const int x = panelX + column * previewCell;
                const int y = 292 + row * previewCell;
                DrawBlock(type, x + 1, y + 1, previewCell - 2);
            }
        }

        DrawLabel("CONTROLES", static_cast<float>(panelX), 414.0f, 18.0f, Color{ 139, 157, 183, 255 });
        DrawLabel("<-  ->   Mover", static_cast<float>(panelX), 444.0f, 19.0f, RAYWHITE);
        DrawLabel("Flecha arriba  Rotar", static_cast<float>(panelX), 469.0f, 16.0f, RAYWHITE);
        DrawLabel("Flecha abajo   Bajar", static_cast<float>(panelX), 494.0f, 16.0f, RAYWHITE);
        DrawLabel("ESC            Menu", static_cast<float>(panelX), 519.0f, 16.0f, RAYWHITE);

        const Rectangle menuButton{ static_cast<float>(panelX), 550.0f, 224.0f, 40.0f };
        const bool menuHovered = CheckCollisionPointRec(GetVirtualMouse(), menuButton);
        DrawRectangleRec
        (
            menuButton,
            menuHovered ? Color{ 49, 80, 117, 255 } : Color{ 30, 38, 54, 255 }
        );
        DrawRectangleLinesEx(menuButton, 2, Color{ 61, 75, 98, 255 });
        DrawCenteredLabel("MENU PRINCIPAL", panelX + 112.0f, 560.0f, 17.0f, RAYWHITE);

        if (gameOver)
        {
            DrawRectangle(25, 265, 600, 86, Fade(BLACK, 0.86f));
            DrawCenteredLabel("FIN DEL JUEGO", 325.0f, 276.0f, 31.0f,
                Color{ 255, 111, 117, 255 });
            DrawCenteredLabel("R: reiniciar   ESC: menu", 325.0f, 318.0f, 19.0f, RAYWHITE);
        }
    }

    void DrawMenu(int selected)
    {
        if (gTetrisLogo.id != 0)
        {
            const float logoW = 340.0f;
            const float logoH = logoW * (static_cast<float>(gTetrisLogo.height) / static_cast<float>(gTetrisLogo.width));
            const float logoX = (kWindowWidth - logoW) / 2.0f;
            const float logoY = 40.0f;
            const Rectangle source{ 0.0f, 0.0f, static_cast<float>(gTetrisLogo.width), static_cast<float>(gTetrisLogo.height) };
            const Rectangle dest{ logoX, logoY, logoW, logoH };
            DrawTexturePro(gTetrisLogo, source, dest, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        }
        else
        {
            DrawCenteredLabel("TETRIS", kWindowWidth / 2.0f, 77.0f, 64.0f, RAYWHITE);
        }

        constexpr const char* labels[] = { "JUGAR", "HISTORIAL", "CREDITOS", "SALIR" };
        const Vector2 mouse = GetVirtualMouse();

        for (int i = 0; i < 4; ++i)
        {
            const int buttonY = kMenuButtonY + i * (kMenuButtonH + kMenuButtonGap);
            const Rectangle button
            {
                static_cast<float>(kMenuButtonX),
                static_cast<float>(buttonY),
                static_cast<float>(kMenuButtonW),
                static_cast<float>(kMenuButtonH)
            };
            const bool hovered = CheckCollisionPointRec(mouse, button);
            const bool active = hovered || selected == i;

            // Cada botón es una pieza horizontal completa compuesta de bloques de Tetris
            for (int b = 0; b < kMenuBlocksCount; ++b)
            {
                const int blockX = kMenuButtonX + b * kMenuBlockSize;
                const Color blockTint = active ? WHITE : Fade(WHITE, 0.75f);
                DrawBlock(1, blockX, buttonY, kMenuBlockSize, kMenuSpriteRows[i], blockTint);
            }

            // Borde exterior y efecto brillante cuando está activo
            if (active)
            {
                DrawRectangleLinesEx
                (
                    Rectangle
                    {
                        static_cast<float>(kMenuButtonX - 3),
                        static_cast<float>(buttonY - 3),
                        static_cast<float>(kMenuButtonW + 6),
                        static_cast<float>(kMenuButtonH + 6)
                    },
                    3.0f, WHITE
                );
                DrawRectangleLinesEx(button, 2.0f, kMenuAccents[i]);

                // Flechas indicadoras en los extremos
                const float arrowCenterY = buttonY + kMenuButtonH / 2.0f;
                DrawTriangle
                (
                    Vector2{ static_cast<float>(kMenuButtonX - 20), arrowCenterY - 8.0f },
                    Vector2{ static_cast<float>(kMenuButtonX - 20), arrowCenterY + 8.0f },
                    Vector2{ static_cast<float>(kMenuButtonX - 9), arrowCenterY },
                    kMenuAccents[i]
                );
                DrawTriangle
                (
                    Vector2{ static_cast<float>(kMenuButtonX + kMenuButtonW + 20), arrowCenterY - 8.0f },
                    Vector2{ static_cast<float>(kMenuButtonX + kMenuButtonW + 9), arrowCenterY },
                    Vector2{ static_cast<float>(kMenuButtonX + kMenuButtonW + 20), arrowCenterY + 8.0f },
                    kMenuAccents[i]
                );
            }
            else
            {
                DrawRectangle(kMenuButtonX, buttonY, kMenuButtonW, kMenuButtonH, Fade(BLACK, 0.22f));
                DrawRectangleLinesEx(button, 2.0f, Color{ 15, 20, 30, 255 });
            }

            // Placa semi-transparente centrada para legibilidad del texto
            const Vector2 textSize = MeasureLabel(labels[i], 25.0f);
            const Rectangle badgeRect
            {
                kMenuButtonX + (kMenuButtonW - textSize.x) / 2.0f - 18.0f,
                buttonY + (kMenuButtonH - textSize.y) / 2.0f - 4.0f,
                textSize.x + 36.0f,
                textSize.y + 8.0f
            };
            DrawRectangleRec(badgeRect, Fade(Color{ 12, 16, 25, 255 }, active ? 0.75f : 0.85f));
            DrawRectangleLinesEx
            (
                badgeRect,
                active ? 2.0f : 1.0f,
                active ? kMenuAccents[i] : Color{ 50, 62, 84, 255 }
            );

            // Texto centrado dentro de la pieza horizontal
            const float textX = kMenuButtonX + (kMenuButtonW - textSize.x) / 2.0f;
            const float textY = buttonY + (kMenuButtonH - textSize.y) / 2.0f;
            DrawLabel(labels[i], textX + 2.0f, textY + 2.0f, 25.0f, Fade(BLACK, 0.9f));
            DrawLabel(labels[i], textX, textY, 25.0f, active ? RAYWHITE : Color{ 225, 235, 245, 255 });
        }

        DrawCenteredLabel
        (
            "Flechas para elegir  |  ENTER para confirmar",
            kWindowWidth / 2.0f, 542.0f, 17.0f,
            Color{ 139, 157, 183, 255 }
        );
    }

    void DrawBackButton()
    {
        const Rectangle button{ 235.0f, 530.0f, 170.0f, 46.0f };
        const bool hovered = CheckCollisionPointRec(GetVirtualMouse(), button);
        DrawRectangleRec(button, hovered ? Color{ 49, 80, 117, 255 }
        : Color{ 30, 38, 54, 255 });
        DrawRectangleLinesEx(button, 2, Color{ 91, 205, 220, 255 });
        DrawCenteredLabel("VOLVER", 320.0f, 540.0f, 21.0f, RAYWHITE);
    }

    void DrawHistory(const std::array<int, kHistoryCapacity>& scores, int count)
    {
        DrawCenteredLabel("HISTORIAL", 320.0f, 77.0f, 42.0f, RAYWHITE);
        DrawCenteredLabel
        (
            "Puntajes de esta sesion",
            320.0f,
            130.0f,
            18.0f,
            Color{ 139, 157, 183, 255 }
        );
        if (count == 0)
        {
            DrawCenteredLabel("Aun no hay partidas terminadas.", 320.0f,
                250.0f, 21.0f, RAYWHITE);
        }
        else
        {
            for (int i = 0; i < count; ++i)
            {
                DrawCenteredLabel
                (
                    TextFormat("%02i.  %06i", i + 1, scores[i]),
                    320.0f,
                    192.0f + i * 31.0f,
                    22.0f,
                    RAYWHITE
                );
            }
        }
        DrawBackButton();
    }

    void DrawCredits()
    {
        DrawCenteredLabel("CREDITOS", 320.0f, 77.0f, 42.0f, RAYWHITE);
        DrawCenteredLabel("TETRIS", 320.0f, 180.0f, 28.0f, RAYWHITE);
        DrawCenteredLabel
        (
            "Logica del juego: Ensamblador MASM x86",
            320.0f,
            260.0f,
            19.0f,
            RAYWHITE
        );
        DrawCenteredLabel("Interfaz grafica: C++ y Raylib", 320.0f, 305.0f, 19.0f, RAYWHITE);
        DrawBackButton();
    }
}

int main()
{
    InitWindow
    (
        static_cast<int>(kWindowWidth * kUiScale),
        static_cast<int>(kWindowHeight * kUiScale),
        "Tetris"
    );
    SetExitKey(KEY_NULL); // Escape vuelve al menu dentro de la aplicacion.
    SetTargetFPS(60);

    Camera2D camera{};
    camera.zoom = kUiScale;

    gBlockTiles = LoadTexture("assets/block_tiles.png");
    if (gBlockTiles.id != 0)
    {
        SetTextureFilter(gBlockTiles, TEXTURE_FILTER_POINT);
    }
    gTetrisLogo = LoadTexture("assets/tetris_logo.png");
    if (gTetrisLogo.id != 0)
    {
        SetTextureFilter(gTetrisLogo, TEXTURE_FILTER_BILINEAR);
    }
    gTetrisFont = LoadFontEx("assets/Tetris.ttf", 48, nullptr, 0);
    if (gTetrisFont.texture.id != 0)
    {
        SetTextureFilter(gTetrisFont.texture, TEXTURE_FILTER_POINT);
    }

    std::uint32_t seed = static_cast<std::uint32_t>(GetTime() * 1000000.0);
    std::array<std::uint8_t, kBoardWidth* kBoardHeight> board{};
    std::array<std::uint8_t, 16> nextPiece{};
    std::array<int, kHistoryCapacity> scores{};
    int scoresCount = 0;
    int selectedMenuItem = 0;
    Screen screen = Screen::Menu;
    bool gameRecorded = false;
    float fallTimer = 0.0f;
    float softDropTimer = 0.0f;

    while (!WindowShouldClose())
    {
        const float frameTime = GetFrameTime();
        BeginDrawing();
        ClearBackground(Color{ 20, 25, 36, 255 });
        BeginMode2D(camera);

        if (screen == Screen::Menu)
        {
            if (IsKeyPressed(KEY_UP))
            {
                selectedMenuItem = (selectedMenuItem + 3) % 4;
            }
            if (IsKeyPressed(KEY_DOWN))
            {
                selectedMenuItem = (selectedMenuItem + 1) % 4;
            }
            const Vector2 mouse = GetVirtualMouse();
            int hovered = -1;
            for (int i = 0; i < 4; ++i)
            {
                const Rectangle button
                {
                    static_cast<float>(kMenuButtonX),
                    static_cast<float>(kMenuButtonY + i * (kMenuButtonH + kMenuButtonGap)),
                    static_cast<float>(kMenuButtonW),
                    static_cast<float>(kMenuButtonH)
                };
                if (CheckCollisionPointRec(mouse, button)) hovered = i;
            }
            if (hovered >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                selectedMenuItem = hovered;
            }
            const bool activate = IsKeyPressed(KEY_ENTER) ||
                IsKeyPressed(KEY_KP_ENTER) ||
                (hovered >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));

            if (activate)
            {
                if (selectedMenuItem == 0)
                {
                    ++seed;
                    Tetris_Init(seed);
                    gameRecorded = false;
                    fallTimer = 0.0f;
                    softDropTimer = 0.0f;
                    screen = Screen::Playing;
                }
                else if (selectedMenuItem == 1)
                {
                    screen = Screen::History;
                }
                else if (selectedMenuItem == 2)
                {
                    screen = Screen::Credits;
                }
                else
                {
                    EndMode2D();
                    EndDrawing();
                    if (gBlockTiles.id != 0) UnloadTexture(gBlockTiles);
                    if (gTetrisLogo.id != 0) UnloadTexture(gTetrisLogo);
                    if (gTetrisFont.texture.id != 0) UnloadFont(gTetrisFont);
                    CloseWindow();
                    return 0;
                }
            }
            DrawMenu(selectedMenuItem);
        }
        else if (screen == Screen::History)
        {
            DrawHistory(scores, scoresCount);
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) ||
                (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                    CheckCollisionPointRec(GetVirtualMouse(), { 235, 530, 170, 46 })))
            {
                screen = Screen::Menu;
            }
        }
        else if (screen == Screen::Credits)
        {
            DrawCredits();
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) ||
                (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                    CheckCollisionPointRec(GetVirtualMouse(), { 235, 530, 170, 46 })))
            {
                screen = Screen::Menu;
            }
        }
        else
        {
            const bool gameOver = Tetris_IsGameOver() != 0;
            if (gameOver && !gameRecorded)
            {
                for (int i = kHistoryCapacity - 1; i > 0; --i)
                {
                    scores[i] = scores[i - 1];
                }
                scores[0] = Tetris_GetScore();
                scoresCount = scoresCount < kHistoryCapacity ? scoresCount + 1 : kHistoryCapacity;
                gameRecorded = true;
            }

            const Rectangle menuButton{ 352.0f, 550.0f, 224.0f, 40.0f };
            const bool clickedMenu = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetVirtualMouse(), menuButton);
            if (clickedMenu || (gameOver && IsKeyPressed(KEY_ESCAPE)))
            {
                screen = Screen::Menu;
            }
            else if (gameOver && IsKeyPressed(KEY_R))
            {
                ++seed;
                Tetris_Init(seed);
                gameRecorded = false;
                fallTimer = 0.0f;
                softDropTimer = 0.0f;
            }
            else if (!gameOver)
            {
                if (IsKeyPressed(KEY_ESCAPE))
                {
                    screen = Screen::Menu;
                }
                else
                {
                    if (IsKeyPressed(KEY_LEFT)) Tetris_MoveLeft();
                    if (IsKeyPressed(KEY_RIGHT)) Tetris_MoveRight();
                    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_X)) Tetris_RotateCW();

                    if (IsKeyDown(KEY_DOWN))
                    {
                        softDropTimer += frameTime;
                        if (softDropTimer >= kSoftDropPeriod)
                        {
                            Tetris_SoftDrop();
                            softDropTimer = 0.0f;
                        }
                        fallTimer = 0.0f;
                    }
                    else
                    {
                        softDropTimer = 0.0f;
                        fallTimer += frameTime;
                        if (fallTimer >= kFallPeriod)
                        {
                            Tetris_Tick();
                            fallTimer = 0.0f;
                        }
                    }
                }
            }

            Tetris_CopyBoard(board.data());
            Tetris_CopyNextPiece(nextPiece.data());
            DrawBoard(board);
            DrawPanel(Tetris_GetScore(), nextPiece, Tetris_IsGameOver() != 0);
        }

        EndMode2D();
        EndDrawing();
    }

    if (gBlockTiles.id != 0) UnloadTexture(gBlockTiles);
    if (gTetrisLogo.id != 0) UnloadTexture(gTetrisLogo);
    if (gTetrisFont.texture.id != 0) UnloadFont(gTetrisFont);
    CloseWindow();
    return 0;
}