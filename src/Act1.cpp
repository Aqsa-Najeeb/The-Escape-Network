#include "GameCore.hpp"
#include <cstring>

using namespace std;
using namespace sf;

static const char* ACT1_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act1.png";
static const char* L11_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\1_1.png";
static const char* L12_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\1_2.png";
static const char* PASS1_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass1.png";
static const char* FAIL1_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail1.png";

struct Act1L1State
{
    Graph graph;
    char degreeInput[16];
    char neighboursInput[32];
    int activeField;
    int selectedRadio;
    int reprMode;
    int selectedVertex;
    char statePanelText[512];

    void reset()
    {
        setupLevel1_1Graph(graph);
        degreeInput[0] = '\0';
        neighboursInput[0] = '\0';
        activeField = -1;
        selectedRadio = -1;
        reprMode = 0;
        selectedVertex = -1;
        buildRepresentationText(graph, reprMode, statePanelText, 512);
    }
};

struct Act1L2State
{
    Graph graph;
    int startVertex;
    bool dropdownOpen;
    char bfsInput[64];
    char dfsInput[64];
    char compInput[16];
    int activeField;
    int cycleRadio;
    int algoMode;
    StepList steps;
    int currentStep;
    bool hasCycleResult;
    bool cycleFound;
    int cycleU;
    int cycleV;
    char statePanelText[512];

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 512, algoMode == 0 ? "BFS STATE\n\n" : "DFS STATE\n\n");
        if (currentStep >= 0 && currentStep < steps.size())
        {
            const TraversalStep& s = steps[currentStep];
            appendStrBuf(statePanelText, pos, 512, s.statusText);
            appendStrBuf(statePanelText, pos, 512, "\n\n");
            appendStrBuf(statePanelText, pos, 512, algoMode == 0 ? "Queue: " : "Stack: ");
            if (s.frontierSize == 0)
                appendStrBuf(statePanelText, pos, 512, "empty");
            for (int i = 0; i < s.frontierSize; ++i)
            {
                if (i > 0) appendCharBuf(statePanelText, pos, 512, ' ');
                appendCharBuf(statePanelText, pos, 512, graph.vertices[s.frontier[i]].label);
            }
            appendStrBuf(statePanelText, pos, 512, "\n\nOrder: ");
            for (int i = 0; i < s.orderSize; ++i)
            {
                if (i > 0) appendStrBuf(statePanelText, pos, 512, " -> ");
                appendCharBuf(statePanelText, pos, 512, graph.vertices[s.order[i]].label);
            }
        }
        else
        {
            appendStrBuf(statePanelText, pos, 512, "Select start vertex and\nclick RUN or STEP.");
        }
        if (hasCycleResult)
        {
            appendStrBuf(statePanelText, pos, 512, "\n\nCycle Detection:\n");
            appendStrBuf(statePanelText, pos, 512, cycleFound ? "Cycle detected!" : "No cycle.");
        }
    }

    void rebuildSteps()
    {
        IntArray dummy;
        if (algoMode == 0)
            buildBFSSteps(graph, startVertex, dummy, steps);
        else
            buildDFSSteps(graph, startVertex, dummy, steps);
        currentStep = -1;
        updateStatePanel();
    }

    void reset()
    {
        setupLevel1_2Graph(graph);
        startVertex = 0;
        dropdownOpen = false;
        bfsInput[0] = '\0';
        dfsInput[0] = '\0';
        compInput[0] = '\0';
        activeField = -1;
        cycleRadio = -1;
        algoMode = 0;
        hasCycleResult = false;
        cycleFound = false;
        cycleU = -1;
        cycleV = -1;
        rebuildSteps();
    }
};

int runAct1(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen)
{
    Texture actTex, l11Tex, l12Tex, passTex, failTex;
    if (!actTex.loadFromFile(ACT1_IMAGE_PATH) ||
        !l11Tex.loadFromFile(L11_IMAGE_PATH) ||
        !l12Tex.loadFromFile(L12_IMAGE_PATH) ||
        !passTex.loadFromFile(PASS1_IMAGE_PATH) ||
        !failTex.loadFromFile(FAIL1_IMAGE_PATH))
        return ACT_RET_TO_MAP;

    Sprite bg(actTex);
    fitSpriteToWindow(bg, actTex);

    int subScreen = initialSubScreen;
    int lastLevel = 1;
    int earnedStars = 0;

    Act1L1State l11; l11.reset();
    Act1L2State l12; l12.reset();

    auto setSub = [&](int s)
    {
        subScreen = s;
        if (s == 0) { bg.setTexture(actTex, true); fitSpriteToWindow(bg, actTex); }
        else if (s == 1) { lastLevel = 1; l11.reset(); score.resetAttempt(0, false); bg.setTexture(l11Tex, true); fitSpriteToWindow(bg, l11Tex); }
        else if (s == 2) { lastLevel = 2; l12.reset(); score.resetAttempt(0, false); bg.setTexture(l12Tex, true); fitSpriteToWindow(bg, l12Tex); }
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

    const FloatRect l11DegreeRect({ 50.f, 296.f }, { 218.f, 39.f });
    const FloatRect l11NeighRect({ 50.f, 485.f }, { 218.f, 39.f });
    const FloatRect l11RadioRects[3] = {
        FloatRect({ 50.f, 675.f }, { 220.f, 28.f }),
        FloatRect({ 50.f, 715.f }, { 220.f, 28.f }),
        FloatRect({ 50.f, 753.f }, { 220.f, 28.f })
    };
    const FloatRect l11ListBtnRect({ 575.f, 970.f }, { 270.f, 90.f });
    const FloatRect l11MatrixBtnRect({ 890.f, 970.f }, { 270.f, 90.f });
    const FloatRect l11EdgeListBtnRect({ 1205.f, 970.f }, { 270.f, 90.f });

    const FloatRect l12DropdownRect({ 50.f, 282.f }, { 224.f, 34.f });
    const FloatRect l12BfsInputRect({ 50.f, 408.f }, { 224.f, 34.f });
    const FloatRect l12DfsInputRect({ 50.f, 530.f }, { 224.f, 34.f });
    const FloatRect l12CompInputRect({ 50.f, 684.f }, { 224.f, 34.f });
    const FloatRect l12YesRadioRect({ 48.f, 772.f }, { 64.f, 28.f });
    const FloatRect l12NoRadioRect({ 128.f, 772.f }, { 64.f, 28.f });
    const FloatRect l12BfsBtnRect({ 575.f, 970.f }, { 210.f, 90.f });
    const FloatRect l12DfsBtnRect({ 825.f, 970.f }, { 210.f, 90.f });
    const FloatRect l12RunBtnRect({ 1075.f, 970.f }, { 210.f, 90.f });
    const FloatRect l12StepBtnRect({ 1325.f, 970.f }, { 210.f, 90.f });
    const FloatRect l12CycleBtnRect({ 1575.f, 970.f }, { 295.f, 90.f });

    const FloatRect passBackRect({ 290.f, 755.f }, { 355.f, 77.f });
    const FloatRect passReplayRect({ 740.f, 755.f }, { 355.f, 77.f });
    const FloatRect passNextRect({ 1188.f, 755.f }, { 442.f, 77.f });
    const FloatRect failBackRect({ 528.f, 755.f }, { 357.f, 77.f });
    const FloatRect failTryAgainRect({ 978.f, 755.f }, { 436.f, 77.f });

    const char* vertexLabels[7] = { "A", "B", "C", "D", "E", "F", "G" };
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
                        if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                        else if (resetBottomRect.contains(clickPos)) { l11.reset(); score.resetAttempt(0, false); }
                        else if (l11ListBtnRect.contains(clickPos)) { l11.reprMode = 0; buildRepresentationText(l11.graph, 0, l11.statePanelText, 512); }
                        else if (l11MatrixBtnRect.contains(clickPos)) { l11.reprMode = 1; buildRepresentationText(l11.graph, 1, l11.statePanelText, 512); }
                        else if (l11EdgeListBtnRect.contains(clickPos)) { l11.reprMode = 2; buildRepresentationText(l11.graph, 2, l11.statePanelText, 512); }
                        else if (l11DegreeRect.contains(clickPos)) l11.activeField = 0;
                        else if (l11NeighRect.contains(clickPos)) l11.activeField = 1;
                        else if (l11RadioRects[0].contains(clickPos)) l11.selectedRadio = 0;
                        else if (l11RadioRects[1].contains(clickPos)) l11.selectedRadio = 1;
                        else if (l11RadioRects[2].contains(clickPos)) l11.selectedRadio = 2;
                        else if (submitRect.contains(clickPos))
                        {
                            int degVal = -1;
                            const bool degOk = parseIntegerString(l11.degreeInput, degVal) && (degVal == l11.graph.adj[1].size());
                            const bool neighOk = checkNeighboursAnswer(l11.graph, 2, l11.neighboursInput);
                            const bool radioOk = (l11.selectedRadio == 1);
                            const bool passed = (degOk && neighOk && radioOk);
                            if (!passed) score.addMistake(2);
                            earnedStars = score.computeEarnedStars(passed);
                            score.recordLevelResult(0, passed, earnedStars);
                            setSub(passed ? 3 : 4);
                        }
                        else
                        {
                            l11.activeField = -1;
                            for (int v = 0; v < l11.graph.vertexCount; ++v)
                            {
                                float dx = clickPos.x - l11.graph.vertices[v].x;
                                float dy = clickPos.y - l11.graph.vertices[v].y;
                                if (dx * dx + dy * dy <= 34.f * 34.f) { l11.selectedVertex = v; break; }
                            }
                        }
                    }
                    else if (subScreen == 2)
                    {
                        bool handled = false;
                        if (l12.dropdownOpen)
                        {
                            for (int v = 0; v < l12.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l12DropdownRect.position.x, l12DropdownRect.position.y + 34.f + v * 28.f }, { l12DropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos))
                                {
                                    l12.startVertex = v;
                                    l12.dropdownOpen = false;
                                    l12.rebuildSteps();
                                    handled = true;
                                    break;
                                }
                            }
                        }
                        if (!handled)
                        {
                            if (l12DropdownRect.contains(clickPos)) l12.dropdownOpen = !l12.dropdownOpen;
                            else l12.dropdownOpen = false;

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l12.reset(); score.resetAttempt(0, false); }
                            else if (l12BfsBtnRect.contains(clickPos)) { l12.algoMode = 0; l12.rebuildSteps(); }
                            else if (l12DfsBtnRect.contains(clickPos)) { l12.algoMode = 1; l12.rebuildSteps(); }
                            else if (l12RunBtnRect.contains(clickPos)) { if (l12.steps.size() > 0) l12.currentStep = l12.steps.size() - 1; l12.updateStatePanel(); }
                            else if (l12StepBtnRect.contains(clickPos)) { if (l12.currentStep + 1 < l12.steps.size()) ++l12.currentStep; l12.updateStatePanel(); }
                            else if (l12CycleBtnRect.contains(clickPos)) { l12.hasCycleResult = true; l12.cycleFound = detectUndirectedCycle(l12.graph, l12.cycleU, l12.cycleV); l12.updateStatePanel(); }
                            else if (l12BfsInputRect.contains(clickPos)) l12.activeField = 0;
                            else if (l12DfsInputRect.contains(clickPos)) l12.activeField = 1;
                            else if (l12CompInputRect.contains(clickPos)) l12.activeField = 2;
                            else if (l12YesRadioRect.contains(clickPos)) l12.cycleRadio = 1;
                            else if (l12NoRadioRect.contains(clickPos)) l12.cycleRadio = 0;
                            else if (submitRect.contains(clickPos))
                            {
                                IntArray expectedBfs, expectedDfs;
                                StepList tmpSteps;
                                buildBFSSteps(l12.graph, l12.startVertex, expectedBfs, tmpSteps);
                                buildDFSSteps(l12.graph, l12.startVertex, expectedDfs, tmpSteps);
                                const bool bfsOk = checkOrderAnswer(l12.graph, expectedBfs, l12.bfsInput);
                                const bool dfsOk = checkOrderAnswer(l12.graph, expectedDfs, l12.dfsInput);
                                int compVal = -1;
                                const bool compOk = parseIntegerString(l12.compInput, compVal) && (compVal == countConnectedComponents(l12.graph));
                                int cu = -1, cv = -1;
                                const bool actualCycle = detectUndirectedCycle(l12.graph, cu, cv);
                                const bool cycleOk = (l12.cycleRadio == (actualCycle ? 1 : 0));
                                const bool passed = (bfsOk && dfsOk && compOk && cycleOk);
                                if (!passed) score.addMistake(2);
                                earnedStars = score.computeEarnedStars(passed);
                                score.recordLevelResult(1, passed, earnedStars);
                                setSub(passed ? 3 : 4);
                            }
                            else if (!l12DropdownRect.contains(clickPos)) l12.activeField = -1;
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
                auto handleChar = [&](char* buf, int maxLen, bool digitsOnly)
                {
                    if (uc == 8) popCharFromBuffer(buf);
                    else if (uc >= 32 && uc < 127)
                    {
                        char ch = static_cast<char>(uc);
                        if (!digitsOnly || (ch >= '0' && ch <= '9'))
                            appendCharToBuffer(buf, maxLen, ch);
                    }
                };
                if (subScreen == 1 && l11.activeField != -1)
                {
                    if (l11.activeField == 0) handleChar(l11.degreeInput, 16, true);
                    else handleChar(l11.neighboursInput, 32, false);
                }
                else if (subScreen == 2 && l12.activeField != -1)
                {
                    if (l12.activeField == 0) handleChar(l12.bfsInput, 64, false);
                    else if (l12.activeField == 1) handleChar(l12.dfsInput, 64, false);
                    else handleChar(l12.compInput, 16, true);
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
            drawHoverHighlight(window, actM1Rect, actM1Rect.contains(mousePos), Color(145, 165, 255, 255));
            drawHoverHighlight(window, actM2Rect, actM2Rect.contains(mousePos), Color(145, 165, 255, 255));
        }
        else if (subScreen == 1)
        {
            drawLevelGraph(window, font, l11.graph, l11.selectedVertex, nullptr, nullptr, false, nullptr, false, -1, -1);
            drawPrescribedStatePanel(window, font, l11.statePanelText);
            drawHeatIndicator(window, font, score);

            Text degTxt(font, l11.degreeInput, 20u);
            degTxt.setFillColor(Color::White);
            degTxt.setPosition({ l11DegreeRect.position.x + 12.f, l11DegreeRect.position.y + 6.f });
            window.draw(degTxt);

            Text neighTxt(font, l11.neighboursInput, 20u);
            neighTxt.setFillColor(Color::White);
            neighTxt.setPosition({ l11NeighRect.position.x + 12.f, l11NeighRect.position.y + 6.f });
            window.draw(neighTxt);

            if (l11.activeField == 0) drawHoverHighlight(window, l11DegreeRect, true, Color(90, 200, 235, 255));
            else if (l11.activeField == 1) drawHoverHighlight(window, l11NeighRect, true, Color(90, 200, 235, 255));

            const float radioCentersY[3] = { 687.f, 727.f, 766.f };
            for (int r = 0; r < 3; ++r)
            {
                if (l11.selectedRadio == r)
                {
                    CircleShape dot(5.f);
                    dot.setOrigin({ 5.f, 5.f });
                    dot.setPosition({ 61.f, radioCentersY[r] });
                    dot.setFillColor(Color(80, 225, 145));
                    window.draw(dot);
                }
                drawHoverHighlight(window, l11RadioRects[r], l11RadioRects[r].contains(mousePos), Color(130, 195, 225, 200));
            }

            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l11ListBtnRect, l11ListBtnRect.contains(mousePos) || l11.reprMode == 0, Color(90, 210, 235, 255));
            drawHoverHighlight(window, l11MatrixBtnRect, l11MatrixBtnRect.contains(mousePos) || l11.reprMode == 1, Color(90, 210, 235, 255));
            drawHoverHighlight(window, l11EdgeListBtnRect, l11EdgeListBtnRect.contains(mousePos) || l11.reprMode == 2, Color(90, 210, 235, 255));
        }
        else if (subScreen == 2)
        {
            const TraversalStep* activeStep = (l12.currentStep >= 0 && l12.currentStep < l12.steps.size()) ? &l12.steps[l12.currentStep] : nullptr;
            drawLevelGraph(window, font, l12.graph, l12.startVertex, activeStep, nullptr, false, nullptr, l12.hasCycleResult && l12.cycleFound, l12.cycleU, l12.cycleV);
            drawPrescribedStatePanel(window, font, l12.statePanelText);
            drawHeatIndicator(window, font, score);

            Text startTxt(font, vertexLabels[l12.startVertex], 20u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l12DropdownRect.position.x + 14.f, l12DropdownRect.position.y + 4.f });
            window.draw(startTxt);

            Text bfsTxt(font, l12.bfsInput, 19u);
            bfsTxt.setFillColor(Color::White);
            bfsTxt.setPosition({ l12BfsInputRect.position.x + 12.f, l12BfsInputRect.position.y + 4.f });
            window.draw(bfsTxt);

            Text dfsTxt(font, l12.dfsInput, 19u);
            dfsTxt.setFillColor(Color::White);
            dfsTxt.setPosition({ l12DfsInputRect.position.x + 12.f, l12DfsInputRect.position.y + 4.f });
            window.draw(dfsTxt);

            Text compTxt(font, l12.compInput, 19u);
            compTxt.setFillColor(Color::White);
            compTxt.setPosition({ l12CompInputRect.position.x + 12.f, l12CompInputRect.position.y + 4.f });
            window.draw(compTxt);

            if (l12.activeField == 0) drawHoverHighlight(window, l12BfsInputRect, true, Color(90, 200, 235, 255));
            else if (l12.activeField == 1) drawHoverHighlight(window, l12DfsInputRect, true, Color(90, 200, 235, 255));
            else if (l12.activeField == 2) drawHoverHighlight(window, l12CompInputRect, true, Color(90, 200, 235, 255));

            if (l12.cycleRadio == 1 || l12.cycleRadio == 0)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ l12.cycleRadio == 1 ? 60.f : 140.f, 785.f });
                dot.setFillColor(Color(80, 225, 145));
                window.draw(dot);
            }

            drawHoverHighlight(window, l12DropdownRect, l12DropdownRect.contains(mousePos), Color(130, 195, 225, 220));
            drawHoverHighlight(window, l12YesRadioRect, l12YesRadioRect.contains(mousePos), Color(130, 195, 225, 200));
            drawHoverHighlight(window, l12NoRadioRect, l12NoRadioRect.contains(mousePos), Color(130, 195, 225, 200));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l12BfsBtnRect, l12BfsBtnRect.contains(mousePos) || l12.algoMode == 0, Color(90, 210, 235, 255));
            drawHoverHighlight(window, l12DfsBtnRect, l12DfsBtnRect.contains(mousePos) || l12.algoMode == 1, Color(90, 210, 235, 255));
            drawHoverHighlight(window, l12RunBtnRect, l12RunBtnRect.contains(mousePos), Color(90, 210, 235, 255));
            drawHoverHighlight(window, l12StepBtnRect, l12StepBtnRect.contains(mousePos), Color(90, 210, 235, 255));
            drawHoverHighlight(window, l12CycleBtnRect, l12CycleBtnRect.contains(mousePos), Color(90, 210, 235, 255));

            if (l12.dropdownOpen)
                drawDropdownMenu(window, font, l12DropdownRect, mousePos, vertexLabels, l12.graph.vertexCount, Color(18, 28, 42, 245), Color(40, 80, 110, 245), Color(90, 160, 200, 180));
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
