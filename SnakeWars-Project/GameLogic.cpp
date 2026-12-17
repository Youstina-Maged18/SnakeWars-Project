#include "GameLogic.h"
#include <cstdlib>
#include <ctime>
#include <cmath>

namespace {
    // 1 = Classic Arena, 2 = Twin Walls, 3 = Four Pillars
    int gActiveMap = 1;

    bool IsMapObstacle(const GameWorld& world, int x, int y) {
        int w = world.gridWidth;
        int h = world.gridHeight;

        // خارج الحدود يُعد خسارة
        if (x < 0 || x >= w || y < 0 || y >= h) {
            return true;
        }

        if (gActiveMap == 1) {
            // الخريطة 1: الإطار الخارجي
            return (x == 0 || x == w - 1 || y == 0 || y == h - 1);
        }
        else if (gActiveMap == 2) {
            // الخريطة 2: جداران أفقيان في المنتصف
            int leftWallStart = w / 5;
            int leftWallEnd = (w / 2) - 2;
            int rightWallStart = (w / 2) + 3;
            int rightWallEnd = w - (w / 5);

            int topY = (h * 2) / 3;
            int bottomY = h / 3;

            bool onTopWall = (y == topY && x >= leftWallStart && x <= leftWallEnd);
            bool onBottomWall = (y == bottomY && x >= rightWallStart && x <= rightWallEnd);
            return onTopWall || onBottomWall;
        }
        else if (gActiveMap == 3) {
            // الخريطة 3: 4 كتل (3x3) في الأرباع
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
                    if (x >= startsX[bx] && x < startsX[bx] + blockW &&
                        y >= startsY[by] && y < startsY[by] + blockH) {
                        return true;
                    }
                }
            }
        }

        return false;
    }

    bool IsOpposite(Direction a, Direction b) {
        return (a == Direction::Up && b == Direction::Down) ||
            (a == Direction::Down && b == Direction::Up) ||
            (a == Direction::Left && b == Direction::Right) ||
            (a == Direction::Right && b == Direction::Left);
    }

    Vec2i StepVec(Direction d) {
        switch (d) {
        case Direction::Up:    return { 0, 1 };
        case Direction::Down:  return { 0, -1 };
        case Direction::Left:  return { -1, 0 };
        case Direction::Right: return { 1, 0 };
        }
        return { 0, 0 };
    }

    bool IsOccupied(const GameWorld& world, int x, int y) {
        if (IsMapObstacle(world, x, y)) return true;

        if (world.p1.alive) {
            for (const auto& s : world.p1.body) {
                if (s.x == x && s.y == y) return true;
            }
        }
        if (world.p2.alive) {
            for (const auto& s : world.p2.body) {
                if (s.x == x && s.y == y) return true;
            }
        }
        for (const auto& a : world.apples) {
            if (a.x == x && a.y == y) return true;
        }
        if (world.star.active && world.star.pos.x == x && world.star.pos.y == y) return true;
        return false;
    }

    Vec2i FindFreeCell(const GameWorld& world) {
        for (int attempt = 0; attempt < 800; ++attempt) {
            int fx = std::rand() % world.gridWidth;
            int fy = std::rand() % world.gridHeight;
            if (!IsOccupied(world, fx, fy)) {
                return { fx, fy };
            }
        }
        return { -1, -1 };
    }

    void EnsureTwoApples(GameWorld& world) {
        while (static_cast<int>(world.apples.size()) < 2) {
            Vec2i cell = FindFreeCell(world);
            if (cell.x == -1) break;
            world.apples.push_back(cell);
        }
    }

    void UpdateStar(GameWorld& world) {
        if (world.star.active) {
            world.star.ttlTicks--;
            if (world.star.ttlTicks <= 0) {
                world.star.active = false;
                world.star.pos = { -1, -1 };
            }
            return;
        }

        if ((std::rand() % 100) < 3) {
            Vec2i cell = FindFreeCell(world);
            if (cell.x != -1) {
                world.star.active = true;
                world.star.pos = cell;
                world.star.ttlTicks = 70;
            }
        }
    }
    void UpdatePowerUp(GameWorld& world) {
        if (world.powerUp.active) {
            world.powerUp.ttlTicks--;

            if (world.powerUp.ttlTicks <= 0) {
                world.powerUp.active = false;
                world.powerUp.pos = { -1, -1 };
            }
            return;
        }

        if ((std::rand() % 100) < 20) {
            Vec2i cell = FindFreeCell(world);

            if (cell.x != -1) {
                world.powerUp.active = true;
                world.powerUp.pos = cell;
                world.powerUp.type =
                    static_cast<PowerUpType>(std::rand() % 3);
                world.powerUp.ttlTicks = 100;
            }
        }
    }

    bool HitsAnySnake(const GameWorld& world, Vec2i cell) {
        if (world.p1.alive) {
            for (const auto& seg : world.p1.body) {
                if (seg == cell) return true;
            }
        }
        if (world.p2.alive) {
            for (const auto& seg : world.p2.body) {
                if (seg == cell) return true;
            }
        }
        return false;
    }

    void RespawnAI(GameWorld& world, Snake& ai) {
        Vec2i p1Head = world.p1.body.empty() ? Vec2i{ 15, 15 } : world.p1.body.front();

        for (int attempt = 0; attempt < 250; ++attempt) {
            int startX = 4 + (std::rand() % (world.gridWidth - 8));
            int startY = 4 + (std::rand() % (world.gridHeight - 8));
            int dist = std::abs(startX - p1Head.x) + std::abs(startY - p1Head.y);
            if (dist < 8) continue;

            Direction dirs[4] = { Direction::Left, Direction::Right, Direction::Up, Direction::Down };
            Direction chosen = dirs[std::rand() % 4];
            Vec2i st = StepVec(chosen);

            Vec2i c0{ startX, startY };
            Vec2i c1{ startX - st.x, startY - st.y };
            Vec2i c2{ startX - 2 * st.x, startY - 2 * st.y };

            if (!IsOccupied(world, c0.x, c0.y) &&
                !IsOccupied(world, c1.x, c1.y) &&
                !IsOccupied(world, c2.x, c2.y)) {
                ai.body = { c0, c1, c2 };
                ai.dir = chosen;
                ai.nextDir = chosen;
                ai.alive = true;
                ai.growPending = 0;
                ai.respawnCooldown = 0;
                if (static_cast<int>(ai.body.size()) > ai.stats.maxLength) {
                    ai.stats.maxLength = static_cast<int>(ai.body.size());
                }
                return;
            }
        }

        ai.body = { { 4, 4 },{ 3, 4 },{ 2, 4 } };
        ai.dir = Direction::Right;
        ai.nextDir = Direction::Right;
        ai.alive = true;
        ai.growPending = 0;
        ai.respawnCooldown = 0;
    }

    Vec2i NearestFoodTarget(const GameWorld& world, Vec2i head) {
        Vec2i bestTarget = world.star.active ? world.star.pos : Vec2i{ 15, 15 };
        int bestDist = 1000000;

        for (const auto& a : world.apples) {
            int d = std::abs(a.x - head.x) + std::abs(a.y - head.y);
            if (d < bestDist) {
                bestDist = d;
                bestTarget = a;
            }
        }

        if (world.star.active) {
            int sd = std::abs(world.star.pos.x - head.x) + std::abs(world.star.pos.y - head.y);
            if (sd < bestDist + 2) {
                bestTarget = world.star.pos;
            }
        }
        return bestTarget;
    }
   

    void ComputeAIDirection(const GameWorld& world, Snake& ai) {
        if (!ai.alive || ai.body.empty()) return;

        Direction candidates[4] = {
            Direction::Up, Direction::Down,
            Direction::Left, Direction::Right
        };

        Vec2i head = ai.body.front();
        Vec2i target = NearestFoodTarget(world, head);

        int bestScore = -1000000;
        Direction bestDir = ai.dir;
        bool foundSafe = false;

        for (Direction d : candidates) {
            if (IsOpposite(d, ai.dir)) continue;

            Vec2i st = StepVec(d);
            Vec2i nextPos{ head.x + st.x, head.y + st.y };

            if (IsMapObstacle(world, nextPos.x, nextPos.y))
                continue;

            if (HitsAnySnake(world, nextPos))
                continue;

            foundSafe = true;

            int dist = std::abs(nextPos.x - target.x)
                + std::abs(nextPos.y - target.y);

            int score;

            if (ai.reverseControlsTicks > 0) {
                // During reverse effect, AI moves away from its target
                score = dist * 10 + (d == ai.dir ? 2 : 0);
            }
            else {
                // Normal AI movement
                score = -dist * 10 + (d == ai.dir ? 2 : 0);
            }

            if (score > bestScore) {
                bestScore = score;
                bestDir = d;
            }
        }

        if (foundSafe) {
            ai.nextDir = bestDir;
        }
    }



   

    void MoveSnake(GameWorld& world, Snake& s, const Snake& other) {
        if (!s.alive) {
            if (s.isAI && world.mode == GameMode::VsAI) {
                if (s.respawnCooldown > 0) {
                    s.respawnCooldown--;
                }
                else {
                    RespawnAI(world, s);
                }
            }
            return;
        }

        if (s.body.empty()) return;

        if (!IsOpposite(s.nextDir, s.dir)) {
            s.dir = s.nextDir;
        }

        Vec2i st = StepVec(s.dir);
        Vec2i newHead{ s.body.front().x + st.x, s.body.front().y + st.y };

        // Check collisions
        bool collision = IsMapObstacle(world, newHead.x, newHead.y);

        if (!collision) {
            for (size_t i = 0; i < s.body.size(); ++i) {
                if (s.body[i] == newHead) {
                    if (i == s.body.size() - 1 && s.growPending == 0)
                        continue;
                    collision = true;
                    break;
                }
            }
        }

        if (!collision && other.alive) {
            for (const auto& seg : other.body) {
                if (seg == newHead) {
                    collision = true;
                    break;
                }
            }
        }

        // Shield absorbs one collision and searches for a safe direction
        if (collision) {
            if (s.shieldActive) {
                s.shieldActive = false;

                Direction options[4] = {
                    Direction::Up, Direction::Down,
                    Direction::Left, Direction::Right
                };

                for (Direction d : options) {
                    if (IsOpposite(d, s.dir)) continue;

                    Vec2i step = StepVec(d);
                    Vec2i pos{
                        s.body.front().x + step.x,
                        s.body.front().y + step.y
                    };

                    if (IsMapObstacle(world, pos.x, pos.y))
                        continue;

                    bool occupied = false;

                    for (const auto& part : s.body) {
                        if (part == pos) {
                            occupied = true;
                            break;
                        }
                    }

                    if (occupied) continue;

                    if (other.alive) {
                        for (const auto& part : other.body) {
                            if (part == pos) {
                                occupied = true;
                                break;
                            }
                        }
                    }

                    if (occupied) continue;

                    s.nextDir = d;
                    return;
                }

                return;
            }

            s.alive = false;
            if (s.isAI) s.respawnCooldown = 8;
            return;
        }

        s.body.insert(s.body.begin(), newHead);

        // Red apple
        for (size_t i = 0; i < world.apples.size(); ++i) {
            if (world.apples[i] == newHead) {
                s.score += 1;
                s.growPending += 1;
                s.stats.applesEaten += 1;
                world.apples.erase(world.apples.begin() + static_cast<long>(i));
                EnsureTwoApples(world);
                break;
            }
        }

        // Yellow star
        if (world.star.active && newHead == world.star.pos) {
            s.score += 3;
            s.growPending += 3;
            s.stats.starsEaten += 1;
            world.star.active = false;
            world.star.pos = { -1, -1 };
        }

        // Power-Up
        if (world.powerUp.active && newHead == world.powerUp.pos) {
            switch (world.powerUp.type) {
            case PowerUpType::SpeedBoost:
                s.speedBoostTicks = 42;
                break;

            case PowerUpType::Shield:
                s.shieldActive = true;
                break;

            case PowerUpType::ReverseControls:
                if (&s == &world.p1) {
                    world.p2.reverseControlsTicks = 28;
                }
                else {
                    world.p1.reverseControlsTicks = 28;
                }
                break;
            }

            world.powerUp.active = false;
            world.powerUp.pos = { -1, -1 };
        }

        if (s.growPending > 0) {
            s.growPending--;
        }
        else {
            s.body.pop_back();
        }

        int currentLen = static_cast<int>(s.body.size());
        if (currentLen > s.stats.maxLength) {
            s.stats.maxLength = currentLen;
        }
    }


    void ResetRoundEntities(GameWorld& world) {
        world.p1.body = { { 22, 15 },{ 23, 15 },{ 24, 15 } };
        world.p1.dir = Direction::Left;
        world.p1.nextDir = Direction::Left;
        world.p1.alive = true;
        world.p1.growPending = 0;
        world.p1.isAI = false;
        world.p1.respawnCooldown = 0;
        world.p1.speedBoostTicks = 0;
        world.p1.shieldActive = false;
        world.p1.reverseControlsTicks = 0;
        world.p1.stats = { 0, 0, 3 };

        world.p2.body = { { 7, 15 },{ 6, 15 },{ 5, 15 } };
        world.p2.dir = Direction::Right;
        world.p2.nextDir = Direction::Right;
        world.p2.alive = true;
        world.p2.growPending = 0;
        world.p2.isAI = (world.mode == GameMode::VsAI);
        world.p2.respawnCooldown = 0;
        world.p2.speedBoostTicks = 0;
        world.p2.shieldActive = false;
        world.p2.reverseControlsTicks = 0;
        world.p2.stats = { 0, 0, 3 };

        world.star.active = false;
        world.star.pos = { -1, -1 };
        world.star.ttlTicks = 0;

        world.powerUp.active = false;
        world.powerUp.pos = { -1, -1 };
        world.powerUp.ttlTicks = 0;

        world.apples.clear();
        EnsureTwoApples(world);
    }

    void ConcludeRound(GameWorld& world, int winner) {
        world.lastWinner = winner;
        if (winner == 1) {
            world.p1.roundsWon += 1;
        }
        else if (winner == 2) {
            world.p2.roundsWon += 1;
        }

        if (world.p1.roundsWon >= world.targetRoundsToWin) {
            world.matchWinner = 1;
            world.state = GameState::MatchOver;
        }
        else if (world.p2.roundsWon >= world.targetRoundsToWin) {
            world.matchWinner = 2;
            world.state = GameState::MatchOver;
        }
        else {
            world.state = GameState::RoundSummary;
        }
    }
}

void SetActiveMap(int mapId) {
    if (mapId >= 1 && mapId <= 3) {
        gActiveMap = mapId;
    }
}

void InitGame(GameWorld& world) {
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        seeded = true;
    }
    world.gridWidth = 30;
    world.gridHeight = 30;
    world.targetRoundsToWin = 5;
    world.state = GameState::Menu;
}

void StartMatch(GameWorld& world, GameMode mode) {
    world.mode = mode;
    RestartMatch(world);
}

void StartNextRound(GameWorld& world) {
    if (world.state != GameState::RoundSummary) return;
    world.currentRound += 1;
    world.lastWinner = 0;
    ResetRoundEntities(world);
    world.state = GameState::Playing;
}

void RestartMatch(GameWorld& world) {
    world.currentRound = 1;
    world.lastWinner = 0;
    world.matchWinner = 0;
    world.p1.score = 0;
    world.p1.roundsWon = 0;
    world.p2.score = 0;
    world.p2.roundsWon = 0;

    ResetRoundEntities(world);
    world.state = GameState::Playing;
}

void ReturnToMenu(GameWorld& world) {
    world.state = GameState::Menu;
}

Direction ReverseDirection(Direction dir) {
    switch (dir) {
    case Direction::Up:    return Direction::Down;
    case Direction::Down:  return Direction::Up;
    case Direction::Left:  return Direction::Right;
    case Direction::Right: return Direction::Left;
    }
    return dir;
}

void QueueDirectionP1(GameWorld& world, Direction dir) {
    if (world.state != GameState::Playing) return;

    if (world.p1.reverseControlsTicks > 0) {
        dir = ReverseDirection(dir);
    }

    if (!IsOpposite(dir, world.p1.dir)) {
        world.p1.nextDir = dir;
    }
}

void QueueDirectionP2(GameWorld& world, Direction dir) {
    if (world.state != GameState::Playing ||
        world.mode != GameMode::TwoPlayers) return;

    if (world.p2.reverseControlsTicks > 0) {
        dir = ReverseDirection(dir);
    }

    if (!IsOpposite(dir, world.p2.dir)) {
        world.p2.nextDir = dir;
    }
}
void UpdateGame(GameWorld& world) {
    if (world.state != GameState::Playing) return;

    UpdateStar(world);
    UpdatePowerUp(world);

    if (world.mode == GameMode::VsAI && world.p2.alive) {
        ComputeAIDirection(world, world.p2);
    }

    Vec2i prevHead1 = world.p1.body.empty() ? Vec2i{ -1, -1 } : world.p1.body.front();
    Vec2i prevHead2 = world.p2.body.empty() ? Vec2i{ -1, -1 } : world.p2.body.front();

    MoveSnake(world, world.p1, world.p2);
    MoveSnake(world, world.p2, world.p1);

    // Speed Boost
    if (world.p1.speedBoostTicks > 0) {
        MoveSnake(world, world.p1, world.p2);
    }

    if (world.p2.speedBoostTicks > 0) {
        MoveSnake(world, world.p2, world.p1);
    }

    if (world.p1.reverseControlsTicks > 0) {
        world.p1.reverseControlsTicks--;
    }

    if (world.p2.reverseControlsTicks > 0) {
        world.p2.reverseControlsTicks--;
    }


    if (world.p1.speedBoostTicks > 0) {
        world.p1.speedBoostTicks--;
    }

    if (world.p2.speedBoostTicks > 0) {
        world.p2.speedBoostTicks--;
    }

    Vec2i nextHead1 = world.p1.body.empty() ? Vec2i{ -1, -1 } : world.p1.body.front();
    Vec2i nextHead2 = world.p2.body.empty() ? Vec2i{ -1, -1 } : world.p2.body.front();

    bool headOnCollision =
        (world.p1.alive && world.p2.alive) &&
        ((nextHead1 == nextHead2) || (nextHead1 == prevHead2 && nextHead2 == prevHead1));
   



    

    if (headOnCollision) {
        world.p1.alive = false;
        world.p2.alive = false;
        ConcludeRound(world, 0);
        return;
    }

    if (world.mode == GameMode::VsAI) {
        if (!world.p1.alive) {
            ConcludeRound(world, 2);
        }
        else if (!world.p2.alive) {
            ConcludeRound(world, 1);
        }
    }
        
    
    else {
        if (!world.p1.alive && !world.p2.alive) {
            ConcludeRound(world, 0);
        }
        else if (!world.p1.alive) {
            ConcludeRound(world, 2);
        }
        else if (!world.p2.alive) {
            ConcludeRound(world, 1);
        }
    }
}