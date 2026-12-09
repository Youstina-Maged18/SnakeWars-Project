#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <GL/glut.h>
#include "GameLogic.h"

namespace {
    GameWorld gWorld;
    const int CELL_SIZE = 22;
    const int TICK_MS = 120;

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

    void DrawBitmapText(float x, float y, const char* text) {
        glRasterPos2f(x, y);
        for (const char* c = text; *c != '\0'; ++c) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
        }
    }

    void DrawSnake(const Snake& s, float headR, float headG, float headB,
        float bodyR, float bodyG, float bodyB) {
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
        DrawBitmapText(W * 0.35f, H * 0.70f, "SNAKE WARS");

        glColor3f(0.85f, 0.85f, 0.85f);
        DrawBitmapText(W * 0.28f, H * 0.60f, "First to 5 Rounds Wins");

        glColor3f(1.0f, 1.0f, 1.0f);
        DrawBitmapText(W * 0.24f, H * 0.48f, "Press [1] : Play vs AI");
        DrawBitmapText(W * 0.24f, H * 0.40f, "Press [2] : 2 Players (Arrows vs WASD)");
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

        // التفاحتان الحمراوان
        for (const auto& apple : gWorld.apples) {
            DrawCell(apple.x, apple.y, 0.95f, 0.2f, 0.2f);
        }

        // النجمة الصفراء
        if (gWorld.star.active) {
            DrawYellowStar(gWorld.star.pos.x, gWorld.star.pos.y);
        }

        // Player 1 (أخضر)
        if (gWorld.p1.alive) {
            DrawSnake(gWorld.p1, 0.2f, 0.95f, 0.35f, 0.1f, 0.65f, 0.2f);
        }

        // Player 2 أو AI (أزرق)
        if (gWorld.p2.alive) {
            DrawSnake(gWorld.p2, 0.25f, 0.7f, 1.0f, 0.1f, 0.4f, 0.8f);
        }

        // شريط علوي يعرض النقاط والجولة الحالية
        char hud[140];
        std::snprintf(hud, sizeof(hud), "Round %d/%d  |  P1: %d (R:%d)  |  %s: %d (R:%d)",
            gWorld.currentRound, gWorld.targetRoundsToWin,
            gWorld.p1.score, gWorld.p1.roundsWon,
            (gWorld.mode == GameMode::VsAI ? "AI" : "P2"),
            gWorld.p2.score, gWorld.p2.roundsWon);
        glColor3f(1.0f, 1.0f, 1.0f);
        DrawBitmapText(10.0f, static_cast<float>(gWorld.gridHeight * CELL_SIZE - 22), hud);

        glutSwapBuffers();
    }

    void TimerCallback(int value) {
        (void)value;
        UpdateGame(gWorld);
        glutPostRedisplay();
        glutTimerFunc(TICK_MS, TimerCallback, 0);
    }

    void KeyboardCallback(unsigned char key, int x, int y) {
        (void)x;
        (void)y;

        if (gWorld.state == GameState::Menu) {
            if (key == '1') {
                StartMatch(gWorld, GameMode::VsAI);
                glutPostRedisplay();
            }
            else if (key == '2') {
                StartMatch(gWorld, GameMode::TwoPlayers);
                glutPostRedisplay();
            }
            else if (key == 27) {
                glutDestroyWindow(glutGetWindow());
            }
            return;
        }

        if (gWorld.state == GameState::RoundSummary) {
            if (key == 'n' || key == 'N' || key == 13 || key == ' ') {
                StartNextRound(gWorld);
                glutPostRedisplay();
            }
            else if (key == 'r' || key == 'R') {
                RestartMatch(gWorld);
                glutPostRedisplay();
            }
            else if (key == 'm' || key == 'M') {
                ReturnToMenu(gWorld);
                glutPostRedisplay();
            }
            return;
        }

        if (gWorld.state == GameState::MatchOver) {
            if (key == 'r' || key == 'R') {
                RestartMatch(gWorld);
                glutPostRedisplay();
            }
            else if (key == 'm' || key == 'M') {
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

        case 'r': case 'R': RestartMatch(gWorld); glutPostRedisplay(); break;
        case 'm': case 'M': ReturnToMenu(gWorld); glutPostRedisplay(); break;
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
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);

    InitGame(gWorld);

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