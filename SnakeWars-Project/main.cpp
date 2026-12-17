#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <GL/glut.h>
#include "GameLogic.h"

void SetActiveMap(int mapId);

namespace {
    GameWorld gWorld;
    const int CELL_SIZE = 22;
    const int TICK_MS = 180;

    // 1 = Classic Arena, 2 = Twin Walls, 3 = Four Pillars
    int gSelectedMap = 1;

    // 0 = صفحة اختيار مع مين (AI أو 2 Players)
    // 1 = صفحة اختيار الخريطة (Map 1 / Map 2 / Map 3)
    int gMenuStep = 0;
    GameMode gPendingMode = GameMode::VsAI;

    void DrawCell(int gx, int gy, float r, float g, float b) {
        float x0 = static_cast<float>(gx * CELL_SIZE);
        float y0 = static_cast<float>(gy * CELL_SIZE);
        float x1 = x0 + CELL_SIZE - 2.0f;
        float y1 = y0 + CELL_SIZE - 2.0f;

        glColor3f(r, g, b);
        glBegin(GL_QUADS);
        glVertex2f(x0 + 1.0f, y0 + 1.0f);
        glVertex2f(x1, y0 + 1.0f);
        glVertex2f(x1, y1);
        glVertex2f(x0 + 1.0f, y1);
        glEnd();
    }

    void DrawMapObstacles(int mapId) {
        int w = gWorld.gridWidth;
        int h = gWorld.gridHeight;

        if (mapId == 1) {
            for (int x = 0; x < w; ++x) {
                DrawCell(x, 0, 0.25f, 0.30f, 0.35f);
                DrawCell(x, h - 1, 0.25f, 0.30f, 0.35f);
            }
            for (int y = 0; y < h; ++y) {
                DrawCell(0, y, 0.25f, 0.30f, 0.35f);
                DrawCell(w - 1, y, 0.25f, 0.30f, 0.35f);
            }
        }
        else if (mapId == 2) {
            int leftWallStart = w / 5;
            int leftWallEnd = (w / 2) - 2;
            int rightWallStart = (w / 2) + 3;
            int rightWallEnd = w - (w / 5);

            int topY = (h * 2) / 3;
            int bottomY = h / 3;

            for (int x = leftWallStart; x <= leftWallEnd; ++x) {
                DrawCell(x, topY, 0.75f, 0.45f, 0.15f);
            }
            for (int x = rightWallStart; x <= rightWallEnd; ++x) {
                DrawCell(x, bottomY, 0.75f, 0.45f, 0.15f);
            }
        }
        else if (mapId == 3) {
            int blockW = 3;
            int blockH = 3;

            int xLeft = w / 4 - 1;
            int xRight = (w * 3) / 4 - 1;
            int yBottom = h / 4 - 1;
            int yTop = (h * 3) / 4 - 1;

            int startsX[2] = { xLeft, xRight };
            int startsY[2] = { yBottom, yTop };

            for (int bx = 0; bx < 2; ++bx) {
                for (int by = 0; by < 2; ++by) {
                    for (int dx = 0; dx < blockW; ++dx) {
                        for (int dy = 0; dy < blockH; ++dy) {
                            DrawCell(startsX[bx] + dx, startsY[by] + dy, 0.65f, 0.25f, 0.75f);
                        }
                    }
                }
            }
        }
    }

    void DrawYellowStar(int gx, int gy) {
        float cx = static_cast<float>(gx * CELL_SIZE) + CELL_SIZE * 0.5f;
        float cy = static_cast<float>(gy * CELL_SIZE) + CELL_SIZE * 0.5f;
        float outerR = CELL_SIZE * 0.45f;
        float innerR = CELL_SIZE * 0.20f;

        glColor3f(1.0f, 0.88f, 0.1f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= 10; ++i) {
            double angle = i * (3.14159265 / 5.0) - (3.14159265 / 2.0);
            float r = (i % 2 == 0) ? outerR : innerR;
            glVertex2f(cx + static_cast<float>(std::cos(angle)) * r,
                cy + static_cast<float>(std::sin(angle)) * r);
        }
        glEnd();
    }

    void DrawPowerUp(int gx, int gy, PowerUpType type) {
        float cx = static_cast<float>(gx * CELL_SIZE) + CELL_SIZE * 0.5f;
        float cy = static_cast<float>(gy * CELL_SIZE) + CELL_SIZE * 0.5f;
        float r = CELL_SIZE * 0.4f;

        if (type == PowerUpType::SpeedBoost) {
            glColor3f(1.0f, 0.5f, 0.0f);
            glBegin(GL_POLYGON);
            glVertex2f(cx + r * 0.1f, cy + r);
            glVertex2f(cx - r * 0.5f, cy + r * 0.05f);
            glVertex2f(cx - r * 0.05f, cy + r * 0.05f);
            glVertex2f(cx - r * 0.25f, cy - r);
            glVertex2f(cx + r * 0.5f, cy - r * 0.05f);
            glVertex2f(cx + r * 0.05f, cy - r * 0.05f);
            glEnd();
        }
        else if (type == PowerUpType::Shield) {
            glColor3f(0.0f, 0.8f, 1.0f);
            glBegin(GL_POLYGON);
            glVertex2f(cx - r * 0.8f, cy + r * 0.8f);
            glVertex2f(cx + r * 0.8f, cy + r * 0.8f);
            glVertex2f(cx + r * 0.65f, cy - r * 0.2f);
            glVertex2f(cx, cy - r);
            glVertex2f(cx - r * 0.65f, cy - r * 0.2f);
            glEnd();
        }
        else {
            glColor3f(1.0f, 0.0f, 1.0f);
            glLineWidth(3.0f);
            glBegin(GL_LINES);
            glVertex2f(cx - r, cy + r * 0.4f);
            glVertex2f(cx + r, cy + r * 0.4f);
            glVertex2f(cx + r, cy + r * 0.4f);
            glVertex2f(cx + r * 0.5f, cy + r * 0.8f);

            glVertex2f(cx + r, cy - r * 0.4f);
            glVertex2f(cx - r, cy - r * 0.4f);
            glVertex2f(cx - r, cy - r * 0.4f);
            glVertex2f(cx - r * 0.5f, cy - r * 0.8f);
            glEnd();
            glLineWidth(1.0f);
        }
    }

    void DrawBitmapText(float x, float y, const char* text) {
        glRasterPos2f(x, y);
        for (const char* c = text; *c != '\0'; ++c) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
        }
    }

    void DrawSnake(const Snake& s, float headR, float headG, float headB,
        float bodyR, float bodyG, float bodyB) {
        if (!s.alive) return;

        if (s.speedBoostTicks > 0) {
            glColor3f(1.0f, 0.5f, 0.0f);
        }
        else if (s.shieldActive) {
            glColor3f(0.0f, 0.5f, 1.0f);
        }
        else if (s.reverseControlsTicks > 0) {
            glColor3f(0.7f, 0.0f, 1.0f);
        }

        if (s.speedBoostTicks > 0 || s.shieldActive || s.reverseControlsTicks > 0) {
            glLineWidth(4.0f);
            for (size_t i = 0; i < s.body.size(); ++i) {
                float x = static_cast<float>(s.body[i].x * CELL_SIZE);
                float y = static_cast<float>(s.body[i].y * CELL_SIZE);

                glBegin(GL_LINE_LOOP);
                glVertex2f(x - 2, y - 2);
                glVertex2f(x + CELL_SIZE, y - 2);
                glVertex2f(x + CELL_SIZE, y + CELL_SIZE);
                glVertex2f(x - 2, y + CELL_SIZE);
                glEnd();
            }
            glLineWidth(1.0f);
        }

        for (size_t i = 0; i < s.body.size(); ++i) {
            if (i == 0) {
                DrawCell(s.body[i].x, s.body[i].y, headR, headG, headB);
            }
            else {
                DrawCell(s.body[i].x, s.body[i].y, bodyR, bodyG, bodyB);
            }
        }
    }

    void DrawStartMenu() {
        float W = static_cast<float>(gWorld.gridWidth * CELL_SIZE);
        float H = static_cast<float>(gWorld.gridHeight * CELL_SIZE);

        glColor3f(0.2f, 0.95f, 0.45f);
        DrawBitmapText(W * 0.35f, H * 0.76f, "SNAKE WARS");

        glColor3f(0.85f, 0.85f, 0.85f);
        DrawBitmapText(W * 0.28f, H * 0.67f, "First to 5 Rounds Wins");

        if (gMenuStep == 0) {
            glColor3f(1.0f, 0.85f, 0.2f);
            DrawBitmapText(W * 0.22f, H * 0.54f, "Step 1: Choose Who to Play With");

            glColor3f(1.0f, 1.0f, 1.0f);
            DrawBitmapText(W * 0.24f, H * 0.43f, "Press [1] : Play vs AI");
            DrawBitmapText(W * 0.24f, H * 0.35f, "Press [2] : 2 Players (Arrows vs WASD)");
        }
        else {
            char modeLine[120];
            std::snprintf(modeLine, sizeof(modeLine), "Mode: %s",
                (gPendingMode == GameMode::VsAI ? "Play vs AI" : "2 Players"));

            glColor3f(0.4f, 0.85f, 1.0f);
            DrawBitmapText(W * 0.28f, H * 0.56f, modeLine);

            glColor3f(1.0f, 0.85f, 0.2f);
            DrawBitmapText(W * 0.22f, H * 0.48f, "Step 2: Choose Map & Start");

            glColor3f(1.0f, 1.0f, 1.0f);
            DrawBitmapText(W * 0.22f, H * 0.39f, "Press [1] : Map 1 (Classic Arena)");
            DrawBitmapText(W * 0.22f, H * 0.32f, "Press [2] : Map 2 (Twin Walls)");
            DrawBitmapText(W * 0.22f, H * 0.25f, "Press [3] : Map 3 (Four Pillars)");

            glColor3f(0.3f, 0.95f, 0.5f);
            DrawBitmapText(W * 0.22f, H * 0.16f, "[B] Back to Mode Selection");
        }
    }

    void DrawRoundSummary() {
        float W = static_cast<float>(gWorld.gridWidth * CELL_SIZE);
        float H = static_cast<float>(gWorld.gridHeight * CELL_SIZE);

        char line1[120];
        if (gWorld.lastWinner == 0) {
            std::snprintf(line1, sizeof(line1), "Round %d Result: Draw!", gWorld.currentRound);
        }
        else if (gWorld.lastWinner == 1) {
            std::snprintf(line1, sizeof(line1), "Round %d Winner: Player 1", gWorld.currentRound);
        }
        else {
            std::snprintf(line1, sizeof(line1), "Round %d Winner: %s",
                gWorld.currentRound,
                (gWorld.mode == GameMode::VsAI ? "AI" : "Player 2"));
        }

        char p1Line[140];
        std::snprintf(p1Line, sizeof(p1Line), "P1 -> Rounds: %d | Score: %d | MaxLen: %d | Apples: %d",
            gWorld.p1.roundsWon, gWorld.p1.score, gWorld.p1.stats.maxLength, gWorld.p1.stats.applesEaten);

        char p2Line[140];
        std::snprintf(p2Line, sizeof(p2Line), "%s -> Rounds: %d | Score: %d | MaxLen: %d | Apples: %d",
            (gWorld.mode == GameMode::VsAI ? "AI" : "P2"),
            gWorld.p2.roundsWon, gWorld.p2.score, gWorld.p2.stats.maxLength, gWorld.p2.stats.applesEaten);

        glColor3f(1.0f, 0.85f, 0.2f);
        DrawBitmapText(W * 0.16f, H * 0.66f, line1);

        glColor3f(1.0f, 1.0f, 1.0f);
        DrawBitmapText(W * 0.10f, H * 0.54f, p1Line);
        DrawBitmapText(W * 0.10f, H * 0.46f, p2Line);

        glColor3f(0.3f, 0.95f, 0.5f);
        DrawBitmapText(W * 0.16f, H * 0.32f, "[N] / [Enter] Next Round   |   [R] Restart");
    }

    void DrawMatchOver() {
        float W = static_cast<float>(gWorld.gridWidth * CELL_SIZE);
        float H = static_cast<float>(gWorld.gridHeight * CELL_SIZE);

        char winText[120];
        if (gWorld.matchWinner == 1) {
            std::snprintf(winText, sizeof(winText), "MATCH WINNER: Player 1 (%d - %d)",
                gWorld.p1.roundsWon, gWorld.p2.roundsWon);
        }
        else {
            std::snprintf(winText, sizeof(winText), "MATCH WINNER: %s (%d - %d)",
                (gWorld.mode == GameMode::VsAI ? "AI" : "Player 2"),
                gWorld.p2.roundsWon, gWorld.p1.roundsWon);
        }

        glColor3f(1.0f, 0.85f, 0.2f);
        DrawBitmapText(W * 0.16f, H * 0.60f, winText);

        glColor3f(1.0f, 1.0f, 1.0f);
        DrawBitmapText(W * 0.18f, H * 0.45f, "[R] Play Match Again   |   [M] Main Menu");
    }

    void DisplayCallback() {
        glClear(GL_COLOR_BUFFER_BIT);

        if (gWorld.state == GameState::Menu) {
            DrawStartMenu();
            glutSwapBuffers();
            return;
        }

        if (gWorld.state == GameState::RoundSummary) {
            DrawRoundSummary();
            glutSwapBuffers();
            return;
        }

        if (gWorld.state == GameState::MatchOver) {
            DrawMatchOver();
            glutSwapBuffers();
            return;
        }

        DrawMapObstacles(gSelectedMap);

        for (const auto& apple : gWorld.apples) {
            DrawCell(apple.x, apple.y, 0.95f, 0.2f, 0.2f);
        }

        if (gWorld.star.active) {
            DrawYellowStar(gWorld.star.pos.x, gWorld.star.pos.y);
        }

        if (gWorld.powerUp.active) {
            DrawPowerUp(gWorld.powerUp.pos.x, gWorld.powerUp.pos.y, gWorld.powerUp.type);
        }

        DrawSnake(gWorld.p1, 0.2f, 0.95f, 0.45f, 0.1f, 0.7f, 0.3f);
        DrawSnake(gWorld.p2, 0.95f, 0.35f, 0.35f, 0.75f, 0.2f, 0.2f);

        glutSwapBuffers();
    }

    void KeyboardCallback(unsigned char key, int x, int y) {
        (void)x;
        (void)y;

        if (gWorld.state == GameState::Menu) {
            if (gMenuStep == 0) {
                if (key == '1') {
                    gPendingMode = GameMode::VsAI;
                    gMenuStep = 1;
                    glutPostRedisplay();
                }
                else if (key == '2') {
                    gPendingMode = GameMode::TwoPlayers;
                    gMenuStep = 1;
                    glutPostRedisplay();
                }
                else if (key == 27) {
                    glutDestroyWindow(glutGetWindow());
                }
            }
            else {
                if (key == '1' || key == '2' || key == '3') {
                    gSelectedMap = key - '0';
                    SetActiveMap(gSelectedMap);
                    StartMatch(gWorld, gPendingMode);
                    glutPostRedisplay();
                }
                else if (key == 'b' || key == 'B' || key == 8) {
                    gMenuStep = 0;
                    glutPostRedisplay();
                }
                else if (key == 27) {
                    gMenuStep = 0;
                    glutPostRedisplay();
                }
            }
            return;
        }

        if (gWorld.state == GameState::RoundSummary) {
            if (key == 'n' || key == 'N' || key == 13 || key == ' ') {
                StartNextRound(gWorld);
                glutPostRedisplay();
            }
            else if (key == 'r' || key == 'R') {
                SetActiveMap(gSelectedMap);
                RestartMatch(gWorld);
                glutPostRedisplay();
            }
            else if (key == 'm' || key == 'M') {
                gMenuStep = 0;
                ReturnToMenu(gWorld);
                glutPostRedisplay();
            }
            return;
        }

        if (gWorld.state == GameState::MatchOver) {
            if (key == 'r' || key == 'R') {
                SetActiveMap(gSelectedMap);
                RestartMatch(gWorld);
                glutPostRedisplay();
            }
            else if (key == 'm' || key == 'M') {
                gMenuStep = 0;
                ReturnToMenu(gWorld);
                glutPostRedisplay();
            }
            return;
        }

        switch (key) {
        case 'w': case 'W': QueueDirectionP2(gWorld, Direction::Up); break;
        case 's': case 'S': QueueDirectionP2(gWorld, Direction::Down); break;
        case 'a': case 'A': QueueDirectionP2(gWorld, Direction::Left); break;
        case 'd': case 'D': QueueDirectionP2(gWorld, Direction::Right); break;

        case 't': case 'T':
            gSelectedMap = (gSelectedMap % 3) + 1;
            SetActiveMap(gSelectedMap);
            glutPostRedisplay();
            break;

        case 'r': case 'R':
            SetActiveMap(gSelectedMap);
            RestartMatch(gWorld);
            glutPostRedisplay();
            break;
        case 'm': case 'M':
            gMenuStep = 0;
            ReturnToMenu(gWorld);
            glutPostRedisplay();
            break;
        case 27: glutDestroyWindow(glutGetWindow()); break;
        default: break;
        }
    }

    void SpecialKeyCallback(int key, int x, int y) {
        (void)x;
        (void)y;

        switch (key) {
        case GLUT_KEY_UP:    QueueDirectionP1(gWorld, Direction::Up); break;
        case GLUT_KEY_DOWN:  QueueDirectionP1(gWorld, Direction::Down); break;
        case GLUT_KEY_LEFT:  QueueDirectionP1(gWorld, Direction::Left); break;
        case GLUT_KEY_RIGHT: QueueDirectionP1(gWorld, Direction::Right); break;
        default: break;
        }
    }

    void ReshapeCallback(int w, int h) {
        if (h == 0) h = 1;
        glViewport(0, 0, w, h);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluOrtho2D(0.0, static_cast<double>(gWorld.gridWidth * CELL_SIZE),
            0.0, static_cast<double>(gWorld.gridHeight * CELL_SIZE));
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }

    void TimerCallback(int value) {
        (void)value;
        UpdateGame(gWorld);
        glutPostRedisplay();
        glutTimerFunc(TICK_MS, TimerCallback, 0);
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);

    InitGame(gWorld);
    SetActiveMap(gSelectedMap);

    glutInitWindowSize(gWorld.gridWidth * CELL_SIZE, gWorld.gridHeight * CELL_SIZE);
    glutCreateWindow("Snake Wars - 30x30");

    glClearColor(0.08f, 0.08f, 0.1f, 1.0f);

    glutDisplayFunc(DisplayCallback);
    glutReshapeFunc(ReshapeCallback);
    glutKeyboardFunc(KeyboardCallback);
    glutSpecialFunc(SpecialKeyCallback);
    glutTimerFunc(TICK_MS, TimerCallback, 0);

    glutMainLoop();
    return 0;
}