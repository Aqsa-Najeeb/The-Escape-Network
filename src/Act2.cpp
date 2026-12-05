#include "GameCore.hpp"

using namespace std;
using namespace sf;

static const char* ACT2_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act2.png";
static const char* L21_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\2_1.png";
static const char* L22_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\2_2.png";
static const char* PASS2_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass2.png";
static const char* FAIL2_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail2.png";

struct Act2L1State
{
    Graph graph;
    int startVertex;
    int nextVertexChoice;
    bool startDropdownOpen;
    bool nextDropdownOpen;
    char distInput[16];
    char pathInput[64];
    int activeField;
    RouteStepList steps;
    int currentStep;
    bool showShortestPath;
    char statePanelText[768];

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "DIJKSTRA STATE\n\n");
        if (currentStep >= 0 && currentStep < steps.size())
        {
            const RouteStep& rs = steps[currentStep];
            appendStrBuf(statePanelText, pos, 768, rs.statusText);
            appendStrBuf(statePanelText, pos, 768, "\n\nV | Dist | Prev | State\n");
            appendStrBuf(statePanelText, pos, 768, "-----------------------\n");
            for (int i = 0; i < graph.vertexCount; ++i)
            {
                appendCharBuf(statePanelText, pos, 768, graph.vertices[i].label);
                appendStrBuf(statePanelText, pos, 768, " | ");
                appendIntBuf(statePanelText, pos, 768, rs.dist[i]);
                appendStrBuf(statePanelText, pos, 768, " | ");
                appendCharBuf(statePanelText, pos, 768, rs.parent[i] == -1 ? '-' : graph.vertices[rs.parent[i]].label);
                appendStrBuf(statePanelText, pos, 768, " | ");
                if (rs.vertexState[i] == 2) appendStrBuf(statePanelText, pos, 768, "Done\n");
                else if (rs.vertexState[i] == 1) appendStrBuf(statePanelText, pos, 768, "Open\n");
                else appendStrBuf(statePanelText, pos, 768, "Unvis\n");
            }
            if (showShortestPath)
            {
                IntArray path;
                reconstructPath(rs.parent, startVertex, graph.vertexCount - 1, path);
                appendStrBuf(statePanelText, pos, 768, "\nShortest Path:\n");
                if (path.size() == 0) appendStrBuf(statePanelText, pos, 768, "Unreachable");
                else
                {
                    for (int i = 0; i < path.size(); ++i)
                    {
                        if (i > 0) appendStrBuf(statePanelText, pos, 768, " -> ");
                        appendCharBuf(statePanelText, pos, 768, graph.vertices[path[i]].label);
                    }
                    appendStrBuf(statePanelText, pos, 768, "\nTotal Cost: ");
                    appendIntBuf(statePanelText, pos, 768, rs.dist[graph.vertexCount - 1]);
                }
            }
        }
    }

    void rebuildSteps()
    {
        buildDijkstraSteps(graph, startVertex, steps);
        currentStep = 0;
        showShortestPath = false;
        updateStatePanel();
    }

    void reset()
    {
        setupLevel2_1Graph(graph);
        startVertex = 0;
        nextVertexChoice = -1;
        startDropdownOpen = false;
        nextDropdownOpen = false;
        distInput[0] = '\0';
        pathInput[0] = '\0';
        activeField = -1;
        rebuildSteps();
    }
};

struct Act2L2State
{
    Graph graph;
    int startVertex;
    int passesChoice;
    bool startDropdownOpen;
    bool passesDropdownOpen;
    char distInput[16];
    int activeField;
    int cycleRadio;
    RouteStepList steps;
    int currentStep;
    char statePanelText[768];

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "BELLMAN-FORD STATE\n\n");
        if (currentStep >= 0 && currentStep < steps.size())
        {
            const RouteStep& rs = steps[currentStep];
            appendStrBuf(statePanelText, pos, 768, rs.statusText);
            appendStrBuf(statePanelText, pos, 768, "\nPass: ");
            appendIntBuf(statePanelText, pos, 768, rs.passNumber);
            appendStrBuf(statePanelText, pos, 768, " / ");
            appendIntBuf(statePanelText, pos, 768, graph.vertexCount - 1);
            appendStrBuf(statePanelText, pos, 768, "\n\nV | Dist | Prev\n");
            appendStrBuf(statePanelText, pos, 768, "----------------\n");
            for (int i = 0; i < graph.vertexCount; ++i)
            {
                appendCharBuf(statePanelText, pos, 768, graph.vertices[i].label);
                appendStrBuf(statePanelText, pos, 768, " | ");
                appendIntBuf(statePanelText, pos, 768, rs.dist[i]);
                appendStrBuf(statePanelText, pos, 768, " | ");
                appendCharBuf(statePanelText, pos, 768, rs.parent[i] == -1 ? '-' : graph.vertices[rs.parent[i]].label);
                appendCharBuf(statePanelText, pos, 768, '\n');
            }
        }
        else
        {
            appendStrBuf(statePanelText, pos, 768, "Click START PATH, NEXT PATH,\nRUN, or CHECK NEGATIVE CYCLE.");
        }
    }

    void rebuildSteps()
    {
        buildBellmanFordSteps(graph, startVertex, steps);
        currentStep = -1;
        updateStatePanel();
    }

    void reset()
    {
        setupLevel2_2Graph(graph);
        startVertex = 0;
        passesChoice = -1;
        startDropdownOpen = false;
        passesDropdownOpen = false;
        distInput[0] = '\0';
        activeField = -1;
        cycleRadio = -1;
        rebuildSteps();
    }
};

int runAct2(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen)
{
    Texture actTex, l21Tex, l22Tex, passTex, failTex;
    if (!actTex.loadFromFile(ACT2_IMAGE_PATH) ||
        !l21Tex.loadFromFile(L21_IMAGE_PATH) ||
        !l22Tex.loadFromFile(L22_IMAGE_PATH) ||
        !passTex.loadFromFile(PASS2_IMAGE_PATH) ||
        !failTex.loadFromFile(FAIL2_IMAGE_PATH))
        return ACT_RET_TO_MAP;

    Sprite bg(actTex);
    fitSpriteToWindow(bg, actTex);

    int subScreen = initialSubScreen;
    int lastLevel = 1;
    int earnedStars = 0;

    Act2L1State l21; l21.reset();
    Act2L2State l22; l22.reset();

    auto setSub = [&](int s)
    {
        subScreen = s;
        if (s == 0) { bg.setTexture(actTex, true); fitSpriteToWindow(bg, actTex); }
        else if (s == 1) { lastLevel = 1; l21.reset(); score.resetAttempt(8, true); bg.setTexture(l21Tex, true); fitSpriteToWindow(bg, l21Tex); }
        else if (s == 2) { lastLevel = 2; l22.reset(); score.resetAttempt(0, false); bg.setTexture(l22Tex, true); fitSpriteToWindow(bg, l22Tex); }
        else if (s == 3) { bg.setTexture(passTex, true); fitSpriteToWindow(bg, passTex); }
        else if (s == 4) { bg.setTexture(failTex, true); fitSpriteToWindow(bg, failTex); }
    };
    setSub(initialSubScreen);

    const FloatRect actBackRect({ 36.f, 18.f }, { 86.f, 68.f });
    const FloatRect actM1Rect({ 996.f, 304.f }, { 752.f, 122.f });
    const FloatRect actM2Rect({ 996.f, 629.f }, { 752.f, 125.f });

    const FloatRect submitRect({ 48.f, 864.f }, { 268.f, 56.f });
    const FloatRect backToMapBottomRect({ 36.f, 970.f }, { 244.f, 90.f });
    const FloatRect resetBottomRect({ 295.f, 970.f }, { 155.f, 90.f });

    const FloatRect l2StartDropdownRect({ 50.f, 289.f }, { 228.f, 30.f });
    const FloatRect l2DistInputRect({ 50.f, 432.f }, { 236.f, 30.f });
    const FloatRect l21PathInputRect({ 50.f, 562.f }, { 244.f, 30.f });
    const FloatRect l21NextDropdownRect({ 50.f, 705.f }, { 244.f, 30.f });
    const FloatRect l21RunBtnRect({ 580.f, 970.f }, { 220.f, 90.f });
    const FloatRect l21StepBtnRect({ 825.f, 970.f }, { 220.f, 90.f });
    const FloatRect l21ShowPathBtnRect({ 1075.f, 970.f }, { 435.f, 90.f });

    const FloatRect l22YesRadioRect({ 48.f, 574.f }, { 64.f, 28.f });
    const FloatRect l22NoRadioRect({ 131.f, 574.f }, { 64.f, 28.f });
    const FloatRect l22PassesDropdownRect({ 50.f, 731.f }, { 228.f, 30.f });
    const FloatRect l22RunBtnRect({ 580.f, 970.f }, { 220.f, 90.f });
    const FloatRect l22StartBtnRect({ 825.f, 970.f }, { 250.f, 90.f });
    const FloatRect l22NextBtnRect({ 1100.f, 970.f }, { 250.f, 90.f });
    const FloatRect l22CheckCycleBtnRect({ 1375.f, 970.f }, { 400.f, 90.f });

    const FloatRect passBackRect({ 290.f, 755.f }, { 355.f, 77.f });
    const FloatRect passReplayRect({ 740.f, 755.f }, { 355.f, 77.f });
    const FloatRect passNextRect({ 1188.f, 755.f }, { 442.f, 77.f });
    const FloatRect failBackRect({ 528.f, 755.f }, { 357.f, 77.f });
    const FloatRect failTryAgainRect({ 978.f, 755.f }, { 436.f, 77.f });

    const char* vertexLabels[6] = { "A", "B", "C", "D", "E", "F" };
    const char* numLabels[6] = { "1", "2", "3", "4", "5", "6" };
    Vector2f mousePos(0.f, 0.f);

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<Event::Closed>())
            {
                window.close();
                return ACT_RET_CLOSE;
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

                    if (subScreen == 0)
                    {
                        if (actBackRect.contains(clickPos)) return ACT_RET_TO_MAP;
                        else if (actM1Rect.contains(clickPos)) setSub(1);
                        else if (actM2Rect.contains(clickPos)) setSub(2);
                    }
                    else if (subScreen == 1)
                    {
                        bool handled = false;
                        if (l21.startDropdownOpen)
                        {
                            for (int v = 0; v < l21.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l2StartDropdownRect.position.x, l2StartDropdownRect.position.y + 30.f + v * 28.f }, { l2StartDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l21.startVertex = v; l21.startDropdownOpen = false; l21.rebuildSteps(); handled = true; break; }
                            }
                        }
                        if (!handled && l21.nextDropdownOpen)
                        {
                            for (int v = 0; v < l21.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l21NextDropdownRect.position.x, l21NextDropdownRect.position.y + 30.f + v * 28.f }, { l21NextDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l21.nextVertexChoice = v; l21.nextDropdownOpen = false; handled = true; break; }
                            }
                        }
                        if (!handled)
                        {
                            if (l2StartDropdownRect.contains(clickPos)) { l21.startDropdownOpen = !l21.startDropdownOpen; l21.nextDropdownOpen = false; }
                            else if (l21NextDropdownRect.contains(clickPos)) { l21.nextDropdownOpen = !l21.nextDropdownOpen; l21.startDropdownOpen = false; }
                            else { l21.startDropdownOpen = false; l21.nextDropdownOpen = false; }

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l21.reset(); score.resetAttempt(8, true); }
                            else if (l21RunBtnRect.contains(clickPos)) { if (l21.steps.size() > 0) l21.currentStep = l21.steps.size() - 1; l21.updateStatePanel(); }
                            else if (l21StepBtnRect.contains(clickPos)) { if (l21.currentStep + 1 < l21.steps.size()) ++l21.currentStep; l21.updateStatePanel(); }
                            else if (l21ShowPathBtnRect.contains(clickPos)) { if (l21.steps.size() > 0) l21.currentStep = l21.steps.size() - 1; l21.showShortestPath = true; l21.updateStatePanel(); }
                            else if (l2DistInputRect.contains(clickPos)) l21.activeField = 0;
                            else if (l21PathInputRect.contains(clickPos)) l21.activeField = 1;
                            else if (submitRect.contains(clickPos))
                            {
                                const RouteStep& finalStep = l21.steps[l21.steps.size() - 1];
                                const int targetV = l21.graph.vertexCount - 1;
                                int distVal = -1;
                                const bool distOk = parseIntegerString(l21.distInput, distVal) && (distVal == finalStep.dist[targetV]);
                                IntArray expectedPath;
                                reconstructPath(finalStep.parent, l21.startVertex, targetV, expectedPath);
                                const bool pathOk = checkOrderAnswer(l21.graph, expectedPath, l21.pathInput);
                                const int expectedNext = (l21.currentStep >= 0 && l21.currentStep < l21.steps.size() && l21.steps[l21.currentStep].nextVertex != -1)
                                    ? l21.steps[l21.currentStep].nextVertex : l21.startVertex;
                                const bool nextOk = (l21.nextVertexChoice == expectedNext);
                                const bool passed = (distOk && pathOk && nextOk);
                                if (!passed) score.addMistake(3);
                                earnedStars = score.computeEarnedStars(passed);
                                score.recordLevelResult(2, passed, earnedStars);
                                setSub(passed ? 3 : 4);
                            }
                            else if (!l2StartDropdownRect.contains(clickPos) && !l21NextDropdownRect.contains(clickPos)) l21.activeField = -1;
                        }
                    }
                    else if (subScreen == 2)
                    {
                        bool handled = false;
                        if (l22.startDropdownOpen)
                        {
                            for (int v = 0; v < l22.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l2StartDropdownRect.position.x, l2StartDropdownRect.position.y + 30.f + v * 28.f }, { l2StartDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l22.startVertex = v; l22.startDropdownOpen = false; l22.rebuildSteps(); handled = true; break; }
                            }
                        }
                        if (!handled && l22.passesDropdownOpen)
                        {
                            for (int p = 1; p <= l22.graph.vertexCount; ++p)
                            {
                                FloatRect itemRect({ l22PassesDropdownRect.position.x, l22PassesDropdownRect.position.y + 30.f + (p - 1) * 28.f }, { l22PassesDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l22.passesChoice = p; l22.passesDropdownOpen = false; handled = true; break; }
                            }
                        }
                        if (!handled)
                        {
                            if (l2StartDropdownRect.contains(clickPos)) { l22.startDropdownOpen = !l22.startDropdownOpen; l22.passesDropdownOpen = false; }
                            else if (l22PassesDropdownRect.contains(clickPos)) { l22.passesDropdownOpen = !l22.passesDropdownOpen; l22.startDropdownOpen = false; }
                            else { l22.startDropdownOpen = false; l22.passesDropdownOpen = false; }

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l22.reset(); score.resetAttempt(0, false); }
                            else if (l22RunBtnRect.contains(clickPos)) { if (l22.steps.size() > 0) l22.currentStep = l22.steps.size() - 1; l22.updateStatePanel(); }
                            else if (l22StartBtnRect.contains(clickPos)) { l22.currentStep = 0; l22.updateStatePanel(); }
                            else if (l22NextBtnRect.contains(clickPos))
                            {
                                if (l22.currentStep + 1 < l22.steps.size() - 1) ++l22.currentStep;
                                else if (l22.steps.size() >= 2 && l22.currentStep < 0) l22.currentStep = 1;
                                l22.updateStatePanel();
                            }
                            else if (l22CheckCycleBtnRect.contains(clickPos)) { if (l22.steps.size() > 0) l22.currentStep = l22.steps.size() - 1; l22.updateStatePanel(); }
                            else if (l2DistInputRect.contains(clickPos)) l22.activeField = 0;
                            else if (l22YesRadioRect.contains(clickPos)) l22.cycleRadio = 1;
                            else if (l22NoRadioRect.contains(clickPos)) l22.cycleRadio = 0;
                            else if (submitRect.contains(clickPos))
                            {
                                const RouteStep& finalStep = l22.steps[l22.steps.size() - 1];
                                const int targetV = l22.graph.vertexCount - 1;
                                int distVal = 0;
                                const bool distOk = parseIntegerString(l22.distInput, distVal) && (distVal == finalStep.dist[targetV]);
                                const bool cycleOk = (l22.cycleRadio == (finalStep.negCycleFound ? 1 : 0));
                                const bool passesOk = (l22.passesChoice == l22.graph.vertexCount - 1);
                                const bool passed = (distOk && cycleOk && passesOk);
                                if (!passed) score.addMistake(2);
                                earnedStars = score.computeEarnedStars(passed);
                                score.recordLevelResult(3, passed, earnedStars);
                                setSub(passed ? 3 : 4);
                            }
                            else if (!l2StartDropdownRect.contains(clickPos) && !l22PassesDropdownRect.contains(clickPos)) l22.activeField = -1;
                        }
                    }
                    else if (subScreen == 3)
                    {
                        if (passBackRect.contains(clickPos)) return ACT_RET_TO_MAP;
                        else if (passReplayRect.contains(clickPos)) setSub(lastLevel);
                        else if (passNextRect.contains(clickPos))
                        {
                            if (lastLevel == 1) setSub(2);
                            else return ACT_RET_NEXT_ACT;
                        }
                    }
                    else if (subScreen == 4)
                    {
                        if (failBackRect.contains(clickPos)) return ACT_RET_TO_MAP;
                        else if (failTryAgainRect.contains(clickPos)) setSub(lastLevel);
                    }
                }
            }
            else if (const auto* te = event->getIf<Event::TextEntered>())
            {
                const uint32_t uc = te->unicode;
                auto handleChar = [&](char* buf, int maxLen, bool digitsOnly, bool allowMinus)
                {
                    if (uc == 8) popCharFromBuffer(buf);
                    else if (uc >= 32 && uc < 127)
                    {
                        char ch = static_cast<char>(uc);
                        if (!digitsOnly || (ch >= '0' && ch <= '9') || (allowMinus && ch == '-' && buf[0] == '\0'))
                            appendCharToBuffer(buf, maxLen, ch);
                    }
                };
                if (subScreen == 1 && l21.activeField != -1)
                {
                    if (l21.activeField == 0) handleChar(l21.distInput, 16, true, false);
                    else handleChar(l21.pathInput, 64, false, false);
                }
                else if (subScreen == 2 && l22.activeField == 0)
                {
                    handleChar(l22.distInput, 16, true, true);
                }
            }
            else if (const auto* kp = event->getIf<Event::KeyPressed>())
            {
                if (kp->code == Keyboard::Key::Escape)
                {
                    if (subScreen == 0) return ACT_RET_TO_MAP;
                    else if (subScreen == 1 || subScreen == 2) setSub(0);
                    else return ACT_RET_TO_MAP;
                }
            }
        }

        window.clear();
        window.draw(bg);

        if (subScreen == 0)
        {
            drawHoverHighlight(window, actBackRect, actBackRect.contains(mousePos), Color(255, 255, 255, 235));
            drawHoverHighlight(window, actM1Rect, actM1Rect.contains(mousePos), Color(85, 210, 145, 255));
            drawHoverHighlight(window, actM2Rect, actM2Rect.contains(mousePos), Color(85, 210, 145, 255));
        }
        else if (subScreen == 1)
        {
            const RouteStep* activeStep = (l21.currentStep >= 0 && l21.currentStep < l21.steps.size()) ? &l21.steps[l21.currentStep] : nullptr;
            IntArray shortestPath;
            if (l21.showShortestPath && activeStep != nullptr)
                reconstructPath(activeStep->parent, l21.startVertex, l21.graph.vertexCount - 1, shortestPath);

            drawLevelGraph(window, font, l21.graph, l21.startVertex, nullptr, activeStep, true, l21.showShortestPath ? &shortestPath : nullptr, false, -1, -1);
            drawPrescribedStatePanel(window, font, l21.statePanelText);
            drawHeatIndicator(window, font, score);

            Text startTxt(font, vertexLabels[l21.startVertex], 19u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l2StartDropdownRect.position.x + 14.f, l2StartDropdownRect.position.y + 2.f });
            window.draw(startTxt);

            Text distTxt(font, l21.distInput, 19u);
            distTxt.setFillColor(Color::White);
            distTxt.setPosition({ l2DistInputRect.position.x + 12.f, l2DistInputRect.position.y + 2.f });
            window.draw(distTxt);

            Text pathTxt(font, l21.pathInput, 19u);
            pathTxt.setFillColor(Color::White);
            pathTxt.setPosition({ l21PathInputRect.position.x + 12.f, l21PathInputRect.position.y + 2.f });
            window.draw(pathTxt);

            if (l21.nextVertexChoice >= 0 && l21.nextVertexChoice < l21.graph.vertexCount)
            {
                Text nextTxt(font, vertexLabels[l21.nextVertexChoice], 19u);
                nextTxt.setFillColor(Color::White);
                nextTxt.setPosition({ l21NextDropdownRect.position.x + 14.f, l21NextDropdownRect.position.y + 2.f });
                window.draw(nextTxt);
            }

            if (l21.activeField == 0) drawHoverHighlight(window, l2DistInputRect, true, Color(230, 175, 95, 255));
            else if (l21.activeField == 1) drawHoverHighlight(window, l21PathInputRect, true, Color(230, 175, 95, 255));

            drawHoverHighlight(window, l2StartDropdownRect, l2StartDropdownRect.contains(mousePos), Color(230, 175, 95, 220));
            drawHoverHighlight(window, l21NextDropdownRect, l21NextDropdownRect.contains(mousePos), Color(230, 175, 95, 220));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l21RunBtnRect, l21RunBtnRect.contains(mousePos), Color(230, 175, 95, 255));
            drawHoverHighlight(window, l21StepBtnRect, l21StepBtnRect.contains(mousePos), Color(230, 175, 95, 255));
            drawHoverHighlight(window, l21ShowPathBtnRect, l21ShowPathBtnRect.contains(mousePos) || l21.showShortestPath, Color(230, 175, 95, 255));

            if (l21.startDropdownOpen)
                drawDropdownMenu(window, font, l2StartDropdownRect, mousePos, vertexLabels, l21.graph.vertexCount, Color(25, 22, 18, 245), Color(95, 70, 40, 245), Color(210, 155, 85, 180));
            if (l21.nextDropdownOpen)
                drawDropdownMenu(window, font, l21NextDropdownRect, mousePos, vertexLabels, l21.graph.vertexCount, Color(25, 22, 18, 245), Color(95, 70, 40, 245), Color(210, 155, 85, 180));
        }
        else if (subScreen == 2)
        {
            const RouteStep* activeStep = (l22.currentStep >= 0 && l22.currentStep < l22.steps.size()) ? &l22.steps[l22.currentStep] : nullptr;
            drawLevelGraph(window, font, l22.graph, l22.startVertex, nullptr, activeStep, true, nullptr, false, -1, -1);
            drawPrescribedStatePanel(window, font, l22.statePanelText);
            drawHeatIndicator(window, font, score);

            Text startTxt(font, vertexLabels[l22.startVertex], 19u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l2StartDropdownRect.position.x + 14.f, l2StartDropdownRect.position.y + 2.f });
            window.draw(startTxt);

            Text distTxt(font, l22.distInput, 19u);
            distTxt.setFillColor(Color::White);
            distTxt.setPosition({ l2DistInputRect.position.x + 12.f, l2DistInputRect.position.y + 2.f });
            window.draw(distTxt);

            if (l22.passesChoice > 0 && l22.passesChoice <= 6)
            {
                Text passTxt(font, numLabels[l22.passesChoice - 1], 19u);
                passTxt.setFillColor(Color::White);
                passTxt.setPosition({ l22PassesDropdownRect.position.x + 14.f, l22PassesDropdownRect.position.y + 2.f });
                window.draw(passTxt);
            }

            if (l22.activeField == 0) drawHoverHighlight(window, l2DistInputRect, true, Color(230, 175, 95, 255));
            if (l22.cycleRadio == 1 || l22.cycleRadio == 0)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ l22.cycleRadio == 1 ? 60.f : 143.f, 587.f });
                dot.setFillColor(Color(80, 225, 145));
                window.draw(dot);
            }

            drawHoverHighlight(window, l2StartDropdownRect, l2StartDropdownRect.contains(mousePos), Color(230, 175, 95, 220));
            drawHoverHighlight(window, l22YesRadioRect, l22YesRadioRect.contains(mousePos), Color(230, 175, 95, 200));
            drawHoverHighlight(window, l22NoRadioRect, l22NoRadioRect.contains(mousePos), Color(230, 175, 95, 200));
            drawHoverHighlight(window, l22PassesDropdownRect, l22PassesDropdownRect.contains(mousePos), Color(230, 175, 95, 220));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l22RunBtnRect, l22RunBtnRect.contains(mousePos), Color(230, 175, 95, 255));
            drawHoverHighlight(window, l22StartBtnRect, l22StartBtnRect.contains(mousePos), Color(230, 175, 95, 255));
            drawHoverHighlight(window, l22NextBtnRect, l22NextBtnRect.contains(mousePos), Color(230, 175, 95, 255));
            drawHoverHighlight(window, l22CheckCycleBtnRect, l22CheckCycleBtnRect.contains(mousePos), Color(230, 175, 95, 255));

            if (l22.startDropdownOpen)
                drawDropdownMenu(window, font, l2StartDropdownRect, mousePos, vertexLabels, l22.graph.vertexCount, Color(25, 22, 18, 245), Color(95, 70, 40, 245), Color(210, 155, 85, 180));
            if (l22.passesDropdownOpen)
                drawDropdownMenu(window, font, l22PassesDropdownRect, mousePos, numLabels, l22.graph.vertexCount, Color(25, 22, 18, 245), Color(95, 70, 40, 245), Color(210, 155, 85, 180));
        }
        else if (subScreen == 3)
        {
            drawStarsOnPassScreen(window, earnedStars);
            drawHoverHighlight(window, passBackRect, passBackRect.contains(mousePos), Color(130, 235, 170, 255));
            drawHoverHighlight(window, passReplayRect, passReplayRect.contains(mousePos), Color(130, 235, 170, 255));
            drawHoverHighlight(window, passNextRect, passNextRect.contains(mousePos), Color(130, 235, 170, 255));
        }
        else if (subScreen == 4)
        {
            drawHoverHighlight(window, failBackRect, failBackRect.contains(mousePos), Color(235, 105, 105, 255));
            drawHoverHighlight(window, failTryAgainRect, failTryAgainRect.contains(mousePos), Color(235, 105, 105, 255));
        }

        window.display();
    }

    return ACT_RET_CLOSE;
}
