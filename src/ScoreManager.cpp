#include "GameCore.hpp"

using namespace std;
using namespace sf;

void ScoreManager::init()
{
    for (int i = 0; i < 10; ++i)
    {
        levelCompleted[i] = false;
        levelStars[i] = 0;
    }
    for (int a = 0; a < 5; ++a)
        actUnlocked[a] = (a == 0);
    allUnlocked = false;
    currentHeat = 0;
    heatCapacity = 10;
    currentMistakes = 0;
}

void ScoreManager::resetAttempt(int optimalCost, bool isRouteLevel)
{
    currentHeat = 0;
    currentMistakes = 0;
    if (isRouteLevel && optimalCost > 0)
        heatCapacity = (optimalCost * 3 + 1) / 2 + 2;
    else
        heatCapacity = 10;
}

void ScoreManager::addMistake(int penalty)
{
    ++currentMistakes;
    currentHeat += penalty;
}

int ScoreManager::computeEarnedStars(bool passed) const
{
    if (!passed || currentHeat > heatCapacity)
        return 0;
    if (currentMistakes == 0)
        return 3;
    if (currentMistakes == 1)
        return 2;
    return 1;
}

void ScoreManager::recordLevelResult(int levelIndex, bool passed, int stars)
{
    if (levelIndex < 0 || levelIndex >= 10)
        return;
    if (passed)
    {
        levelCompleted[levelIndex] = true;
        if (stars > levelStars[levelIndex])
            levelStars[levelIndex] = stars;
        int actIdx = levelIndex / 2;
        if (actIdx + 1 < 5)
            actUnlocked[actIdx + 1] = true;
    }
}

void ScoreManager::unlockAll()
{
    allUnlocked = true;
}

void ScoreManager::toggleUnlockAll()
{
    allUnlocked = !allUnlocked;
}

bool ScoreManager::isActUnlocked(int actIndex) const
{
    if (actIndex < 0 || actIndex >= 5)
        return false;
    return allUnlocked || actUnlocked[actIndex];
}

int ScoreManager::getTotalStars() const
{
    int total = 0;
    for (int i = 0; i < 10; ++i)
        total += levelStars[i];
    return total;
}

int ScoreManager::getCompletedCount() const
{
    int count = 0;
    for (int i = 0; i < 10; ++i)
    {
        if (levelCompleted[i])
            ++count;
    }
    return count;
}
