#include "GameCore.hpp"

using namespace std;
using namespace sf;

static const char* MAP_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\map.png";
static const char* FONT_PATH =
    "C:\\Windows\\Fonts\\segoeui.ttf";

void runMap(RenderWindow& window, ScoreManager& score)
{
    Font uiFont;
    if (!uiFont.openFromFile(FONT_PATH))
        return;

    Texture mapTexture;
    if (!mapTexture.loadFromFile(MAP_IMAGE_PATH))
        return;

    Sprite mapSprite(mapTexture);
    fitSpriteToWindow(mapSprite, mapTexture);

    const FloatRect backArrowRect({ 36.f, 18.f }, { 110.f, 92.f });
    const FloatRect actBoxes[5] = {
        FloatRect({ 302.f, 98.f }, { 300.f, 432.f }),
        FloatRect({ 166.f, 650.f }, { 453.f, 291.f }),
        FloatRect({ 550.f, 611.f }, { 375.f, 258.f }),
        FloatRect({ 1056.f, 616.f }, { 291.f, 249.f }),
        FloatRect({ 966.f, 225.f }, { 495.f, 318.f })
    };

    Vector2f mousePos(0.f, 0.f);

    auto launchAct = [&](int actIdx)
    {
        int currentAct = actIdx;
        while (currentAct >= 0 && currentAct < 5 && window.isOpen())
        {
            if (!score.isActUnlocked(currentAct))
                break;
            int res = ACT_RET_TO_MAP;
            if (currentAct == 0) res = runAct1(window, uiFont, score, 0);
            else if (currentAct == 1) res = runAct2(window, uiFont, score, 0);
            else if (currentAct == 2) res = runAct3(window, uiFont, score, 0);
            else if (currentAct == 3) res = runAct4(window, uiFont, score, 0);
            else if (currentAct == 4) res = runAct5(window, uiFont, score, 0);

            if (res == ACT_RET_CLOSE)
                return;
            else if (res == ACT_RET_NEXT_ACT)
                ++currentAct;
            else
                break;
        }
    };

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<Event::Closed>())
            {
                window.close();
                return;
            }
            else if (const auto* mm = event->getIf<Event::MouseMoved>())
            {
                mousePos = window.mapPixelToCoords(mm->position);
            }
            else if (const auto* mp = event->getIf<Event::MouseButtonPressed>())
            {
                if (mp->button == Mouse::Button::Left)
                {
                    const Vector2f clickPos = window.mapPixelToCoords(mp->position);
                    mousePos = clickPos;
                    if (backArrowRect.contains(clickPos))
                        return;
                    for (int a = 0; a < 5; ++a)
                    {
                        if (actBoxes[a].contains(clickPos) && score.isActUnlocked(a))
                        {
                            launchAct(a);
                            break;
                        }
                    }
                }
            }
            else if (const auto* kp = event->getIf<Event::KeyPressed>())
            {
                if (kp->code == Keyboard::Key::Escape)
                    return;
                else if (kp->code == Keyboard::Key::U)
                    score.toggleUnlockAll();
            }
        }

        window.clear();
        window.draw(mapSprite);

        drawHoverHighlight(window, backArrowRect, backArrowRect.contains(mousePos), Color(255, 255, 255, 235));

        for (int a = 0; a < 5; ++a)
        {
            const bool unlocked = score.isActUnlocked(a);
            const bool hovered = unlocked && actBoxes[a].contains(mousePos);

            if (!unlocked)
            {
                drawRoundedBox(window, actBoxes[a], 16.f, Color(8, 12, 18, 175), Color(95, 105, 115, 180), 2.f);
                Text lockTxt(uiFont, "LOCKED", 24u);
                lockTxt.setFillColor(Color(215, 225, 235, 220));
                FloatRect tb = lockTxt.getLocalBounds();
                lockTxt.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
                lockTxt.setPosition({ actBoxes[a].position.x + actBoxes[a].size.x * 0.5f, actBoxes[a].position.y + actBoxes[a].size.y * 0.5f + 40.f });
                window.draw(lockTxt);
            }
            else
            {
                drawRoundedBox(
                    window,
                    actBoxes[a],
                    16.f,
                    hovered ? Color(45, 235, 115, 55) : Color(30, 175, 85, 0),
                    hovered ? Color(55, 255, 130, 255) : Color(30, 175, 85, 140),
                    hovered ? 5.f : 2.f
                );
                int actStars = score.levelStars[a * 2] + score.levelStars[a * 2 + 1];
                char sBuf[32];
                int p = 0;
                appendStrBuf(sBuf, p, 32, "Stars: ");
                appendIntBuf(sBuf, p, 32, actStars);
                appendStrBuf(sBuf, p, 32, "/6");
                Text stTxt(uiFont, sBuf, 20u);
                stTxt.setFillColor(Color(245, 210, 90));
                FloatRect tb = stTxt.getLocalBounds();
                stTxt.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
                stTxt.setPosition({ actBoxes[a].position.x + actBoxes[a].size.x * 0.5f, actBoxes[a].position.y + actBoxes[a].size.y - 26.f });
                window.draw(stTxt);
            }
        }

        char progBuf[96];
        int p = 0;
        appendStrBuf(progBuf, p, 96, "Progress: ");
        appendIntBuf(progBuf, p, 96, score.getCompletedCount());
        appendStrBuf(progBuf, p, 96, "/10  |  Stars: ");
        appendIntBuf(progBuf, p, 96, score.getTotalStars());
        appendStrBuf(progBuf, p, 96, "/30  |  U: ");
        appendStrBuf(progBuf, p, 96, score.allUnlocked ? "Lock" : "Unlock All");

        drawRoundedBox(window, FloatRect({ 1345.f, 24.f }, { 540.f, 40.f }), 12.f, Color(12, 22, 32, 215), Color(65, 195, 130, 200), 2.f);

        Text hudTxt(uiFont, progBuf, 18u);
        hudTxt.setFillColor(Color(225, 245, 235));
        hudTxt.setPosition({ 1362.f, 32.f });
        window.draw(hudTxt);

        window.display();
    }
}
