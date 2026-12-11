#pragma once
#include "Types.h"

void InitGame(GameWorld& world);
void StartMatch(GameWorld& world, GameMode mode);
void StartNextRound(GameWorld& world);
void RestartMatch(GameWorld& world);
void ReturnToMenu(GameWorld& world);
void QueueDirectionP1(GameWorld& world, Direction dir);
void QueueDirectionP2(GameWorld& world, Direction dir);
void UpdateGame(GameWorld& world);
void SetActiveMap(int mapId);