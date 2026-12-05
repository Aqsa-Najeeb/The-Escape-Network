#include "GameCore.hpp"

using namespace std;
using namespace sf;

static const char* ACT5_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act5.png";
static const char* L51_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\5_1.png";
static const char* L52_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\5_2.png";
static const char* PASS5_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass5.png";
static const char* FAIL5_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail5.png";

struct Act5L1State
{
    Graph graph;
    char pointsInput[32];
    char edgesInput[64];
    char numPointsInput[16];
    char numBridgesInput[16];
    int activeField;
    int disc[16];
    int low[16];
    bool isArticulation[16];
    bool isBridge[32];
    bool computed;
    int selectedVertex;
    char statusMsg[96];
    char statePanelText[768];

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "ARTICULATION & BRIDGES\n\n");
        if (statusMsg[0] != '\0')
        {
            appendStrBuf(statePanelText, pos, 768, statusMsg);
            appendStrBuf(statePanelText, pos, 768, "\n\n");
        }
        if (computed)
        {
            appendStrBuf(statePanelText, pos, 768, "V | Disc | Low | Cut\n");
            appendStrBuf(statePanelText, pos, 768, "--------------------\n");
            for (int i = 0; i < graph.vertexCount; ++i)
            {
                appendCharBuf(statePanelText, pos, 768, graph.vertices[i].label);
                appendStrBuf(statePanelText, pos, 768, " | ");
                appendIntBuf(statePanelText, pos, 768, disc[i]);
                appendStrBuf(statePanelText, pos, 768, " | ");
                appendIntBuf(statePanelText, pos, 768, low[i]);
                appendStrBuf(statePanelText, pos, 768, " | ");
                appendStrBuf(statePanelText, pos, 768, isArticulation[i] ? "YES\n" : "no\n");
            }
            appendStrBuf(statePanelText, pos, 768, "\nBridges:\n");
            for (int e = 0; e < graph.edgeCount; ++e)
            {
                if (isBridge[e])
                {
                    appendCharBuf(statePanelText, pos, 768, graph.vertices[graph.edges[e].from].label);
                    appendCharBuf(statePanelText, pos, 768, '-');
                    appendCharBuf(statePanelText, pos, 768, graph.vertices[graph.edges[e].to].label);
                    appendCharBuf(statePanelText, pos, 768, ' ');
                }
            }
        }
        else
        {
            appendStrBuf(statePanelText, pos, 768, "Click RUN, STEP, or\nselect a vertex and click\nTEST REMOVAL.");
        }
    }

    void reset()
    {
        setupLevel5_1Graph(graph);
        pointsInput[0] = '\0';
        edgesInput[0] = '\0';
        numPointsInput[0] = '\0';
        numBridgesInput[0] = '\0';
        activeField = -1;
        for (int i = 0; i < 16; ++i) { disc[i] = 0; low[i] = 0; isArticulation[i] = false; }
        for (int i = 0; i < 32; ++i) isBridge[i] = false;
        computed = false;
        selectedVertex = -1;
        statusMsg[0] = '\0';
        updateStatePanel();
    }
};

struct Act5L2State
{
    Graph graph;
    int sourceVertex;
    int sinkVertex;
    bool sourceDropdownOpen;
    bool sinkDropdownOpen;
    char maxFlowInput[16];
    int activeField;
    int residual[16][16];
    int flowOnEdge[16][16];
    int totalFlow;
    IntArray currentAugPath;
    int currentBottleneck;
    bool showMinCut;
    bool minCutReachable[16];
    char statusMsg[96];
    char statePanelText[768];

    void computeMinCutSet()
    {
        for (int i = 0; i < 16; ++i) minCutReachable[i] = false;
        IntQueue q;
        q.push(sourceVertex);
        minCutReachable[sourceVertex] = true;
        while (!q.empty())
        {
            int u = q.pop();
            for (int v = 0; v < graph.vertexCount; ++v)
            {
                if (!minCutReachable[v] && residual[u][v] > 0)
                {
                    minCutReachable[v] = true;
                    q.push(v);
                }
            }
        }
    }

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "EDMONDS-KARP MAX FLOW\n\n");
        if (statusMsg[0] != '\0')
        {
            appendStrBuf(statePanelText, pos, 768, statusMsg);
            appendStrBuf(statePanelText, pos, 768, "\n\n");
        }
        appendStrBuf(statePanelText, pos, 768, "Total Flow: ");
        appendIntBuf(statePanelText, pos, 768, totalFlow);
        appendStrBuf(statePanelText, pos, 768, "\n\nEdge Flows:\n");
        for (int i = 0; i < graph.edgeCount; ++i)
        {
            const GraphEdge& e = graph.edges[i];
            appendCharBuf(statePanelText, pos, 768, graph.vertices[e.from].label);
            appendStrBuf(statePanelText, pos, 768, "->");
            appendCharBuf(statePanelText, pos, 768, graph.vertices[e.to].label);
            appendStrBuf(statePanelText, pos, 768, ": ");
            appendIntBuf(statePanelText, pos, 768, flowOnEdge[e.from][e.to]);
            appendCharBuf(statePanelText, pos, 768, '/');
            appendIntBuf(statePanelText, pos, 768, e.capacity);
            appendCharBuf(statePanelText, pos, 768, '\n');
        }
        if (currentAugPath.size() > 0)
        {
            appendStrBuf(statePanelText, pos, 768, "\nPath: ");
            for (int i = 0; i < currentAugPath.size(); ++i)
            {
                if (i > 0) appendStrBuf(statePanelText, pos, 768, "->");
                appendCharBuf(statePanelText, pos, 768, graph.vertices[currentAugPath[i]].label);
            }
        }
        if (showMinCut)
        {
            int cutCap = 0;
            for (int i = 0; i < graph.edgeCount; ++i)
            {
                const GraphEdge& e = graph.edges[i];
                if (minCutReachable[e.from] && !minCutReachable[e.to]) cutCap += e.capacity;
            }
            appendStrBuf(statePanelText, pos, 768, "\nMin-Cut Cap: ");
            appendIntBuf(statePanelText, pos, 768, cutCap);
        }
    }

    void resetResidual()
    {
        for (int i = 0; i < 16; ++i)
            for (int j = 0; j < 16; ++j) { residual[i][j] = 0; flowOnEdge[i][j] = 0; }
        for (int i = 0; i < graph.edgeCount; ++i)
            residual[graph.edges[i].from][graph.edges[i].to] += graph.edges[i].capacity;
        totalFlow = 0;
        currentAugPath.clear();
        currentBottleneck = 0;
        showMinCut = false;
        statusMsg[0] = '\0';
        updateStatePanel();
    }

    void reset()
    {
        setupLevel5_2Graph(graph);
        sourceVertex = 0;
        sinkVertex = graph.vertexCount - 1;
        sourceDropdownOpen = false;
        sinkDropdownOpen = false;
        maxFlowInput[0] = '\0';
        activeField = -1;
        resetResidual();
    }
};

int runAct5(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen)
{
    Texture actTex, l51Tex, l52Tex, passTex, failTex;
    if (!actTex.loadFromFile(ACT5_IMAGE_PATH) ||
        !l51Tex.loadFromFile(L51_IMAGE_PATH) ||
        !l52Tex.loadFromFile(L52_IMAGE_PATH) ||
        !passTex.loadFromFile(PASS5_IMAGE_PATH) ||
        !failTex.loadFromFile(FAIL5_IMAGE_PATH))
        return ACT_RET_TO_MAP;

    Sprite bg(actTex);
    fitSpriteToWindow(bg, actTex);

    int subScreen = initialSubScreen;
    int lastLevel = 1;
    int earnedStars = 0;

    Act5L1State l51; l51.reset();
    Act5L2State l52; l52.reset();

    auto setSub = [&](int s)
    {
        subScreen = s;
        if (s == 0) { bg.setTexture(actTex, true); fitSpriteToWindow(bg, actTex); }
        else if (s == 1) { lastLevel = 1; l51.reset(); score.resetAttempt(0, false); bg.setTexture(l51Tex, true); fitSpriteToWindow(bg, l51Tex); }
        else if (s == 2) { lastLevel = 2; l52.reset(); score.resetAttempt(0, false); bg.setTexture(l52Tex, true); fitSpriteToWindow(bg, l52Tex); }
        else if (s == 3) { bg.setTexture(passTex, true); fitSpriteToWindow(bg, passTex); }
        else if (s == 4) { bg.setTexture(failTex, true); fitSpriteToWindow(bg, failTex); }
    };
    setSub(initialSubScreen);

    const FloatRect actBackRect({ 36.f, 18.f }, { 86.f, 68.f });
    const FloatRect actM1Rect({ 996.f, 304.f }, { 752.f, 122.f });
    const FloatRect actM2Rect({ 996.f, 629.f }, { 752.f, 125.f });

    const FloatRect submitRect({ 48.f, 840.f }, { 268.f, 54.f });
    const FloatRect backToMapBottomRect({ 36.f, 970.f }, { 244.f, 90.f });
    const FloatRect resetBottomRect({ 295.f, 970.f }, { 155.f, 90.f });

    const FloatRect l51PointsInputRect({ 50.f, 289.f }, { 228.f, 30.f });
    const FloatRect l51EdgesInputRect({ 50.f, 424.f }, { 236.f, 30.f });
    const FloatRect l51NumPtsInputRect({ 50.f, 562.f }, { 236.f, 30.f });
    const FloatRect l51NumBrInputRect({ 50.f, 693.f }, { 236.f, 30.f });
    const FloatRect l51RunBtnRect({ 590.f, 970.f }, { 198.f, 90.f });
    const FloatRect l51StepBtnRect({ 840.f, 970.f }, { 198.f, 90.f });
    const FloatRect l51TestRemBtnRect({ 1090.f, 970.f }, { 336.f, 90.f });

    const FloatRect l52SourceDropdownRect({ 50.f, 289.f }, { 228.f, 30.f });
    const FloatRect l52SinkDropdownRect({ 50.f, 424.f }, { 228.f, 30.f });
    const FloatRect l52FlowInputRect({ 50.f, 562.f }, { 236.f, 30.f });
    const FloatRect l52RunBtnRect({ 562.f, 970.f }, { 198.f, 90.f });
    const FloatRect l52StepBtnRect({ 808.f, 970.f }, { 200.f, 90.f });
    const FloatRect l52FindPathBtnRect({ 1054.f, 970.f }, { 224.f, 90.f });
    const FloatRect l52ApplyFlowBtnRect({ 1320.f, 970.f }, { 228.f, 90.f });
    const FloatRect l52MinCutBtnRect({ 1594.f, 970.f }, { 254.f, 90.f });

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
            if (event->is<Event::Closed>()) { window.close(); return ACT_RET_CLOSE; }
            else if (const auto* mm = event->getIf<Event::MouseMoved>()) { mousePos = window.mapPixelToCoords(mm->position); }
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
                        else if (resetBottomRect.contains(clickPos)) { l51.reset(); score.resetAttempt(0, false); }
                        else if (l51RunBtnRect.contains(clickPos) || l51StepBtnRect.contains(clickPos))
                        {
                            computeArticulationAndBridges(l51.graph, l51.disc, l51.low, l51.isArticulation, l51.isBridge);
                            l51.computed = true;
                            int p = 0;
                            appendStrBuf(l51.statusMsg, p, 96, "Tarjan low-link complete.");
                            l51.updateStatePanel();
                        }
                        else if (l51TestRemBtnRect.contains(clickPos))
                        {
                            int baseComp = countConnectedComponents(l51.graph);
                            if (l51.selectedVertex != -1)
                            {
                                int newComp = countConnectedComponents(l51.graph, l51.selectedVertex, -1);
                                int p = 0;
                                appendStrBuf(l51.statusMsg, p, 96, "Removed ");
                                appendCharBuf(l51.statusMsg, p, 96, l51.graph.vertices[l51.selectedVertex].label);
                                appendStrBuf(l51.statusMsg, p, 96, ": comps ");
                                appendIntBuf(l51.statusMsg, p, 96, baseComp);
                                appendStrBuf(l51.statusMsg, p, 96, "->");
                                appendIntBuf(l51.statusMsg, p, 96, newComp);
                                l51.updateStatePanel();
                            }
                        }
                        else if (l51PointsInputRect.contains(clickPos)) l51.activeField = 0;
                        else if (l51EdgesInputRect.contains(clickPos)) l51.activeField = 1;
                        else if (l51NumPtsInputRect.contains(clickPos)) l51.activeField = 2;
                        else if (l51NumBrInputRect.contains(clickPos)) l51.activeField = 3;
                        else if (submitRect.contains(clickPos))
                        {
                            int discTmp[16], lowTmp[16];
                            bool artTmp[16], brTmp[32];
                            computeArticulationAndBridges(l51.graph, discTmp, lowTmp, artTmp, brTmp);
                            int artCount = 0, brCount = 0;
                            for (int i = 0; i < l51.graph.vertexCount; ++i) if (artTmp[i]) ++artCount;
                            for (int e = 0; e < l51.graph.edgeCount; ++e) if (brTmp[e]) ++brCount;
                            const bool ptsOk = checkVertexSetAnswer(l51.graph, artTmp, l51.pointsInput);
                            const bool edgOk = checkEdgeSetAnswer(l51.graph, brTmp, l51.edgesInput);
                            int nPts = -1, nBr = -1;
                            const bool nPtsOk = parseIntegerString(l51.numPointsInput, nPts) && (nPts == artCount);
                            const bool nBrOk = parseIntegerString(l51.numBridgesInput, nBr) && (nBr == brCount);
                            const bool passed = (ptsOk && edgOk && nPtsOk && nBrOk);
                            if (!passed) score.addMistake(2);
                            earnedStars = score.computeEarnedStars(passed);
                            score.recordLevelResult(8, passed, earnedStars);
                            setSub(passed ? 3 : 4);
                        }
                        else
                        {
                            l51.activeField = -1;
                            for (int v = 0; v < l51.graph.vertexCount; ++v)
                            {
                                float dx = clickPos.x - l51.graph.vertices[v].x;
                                float dy = clickPos.y - l51.graph.vertices[v].y;
                                if (dx * dx + dy * dy <= 34.f * 34.f) { l51.selectedVertex = v; break; }
                            }
                        }
                    }
                    else if (subScreen == 2)
                    {
                        bool handled = false;
                        if (l52.sourceDropdownOpen)
                        {
                            for (int v = 0; v < l52.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l52SourceDropdownRect.position.x, l52SourceDropdownRect.position.y + 30.f + v * 28.f }, { l52SourceDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l52.sourceVertex = v; l52.sourceDropdownOpen = false; l52.resetResidual(); handled = true; break; }
                            }
                        }
                        if (!handled && l52.sinkDropdownOpen)
                        {
                            for (int v = 0; v < l52.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l52SinkDropdownRect.position.x, l52SinkDropdownRect.position.y + 30.f + v * 28.f }, { l52SinkDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l52.sinkVertex = v; l52.sinkDropdownOpen = false; l52.resetResidual(); handled = true; break; }
                            }
                        }
                        if (!handled)
                        {
                            if (l52SourceDropdownRect.contains(clickPos)) { l52.sourceDropdownOpen = !l52.sourceDropdownOpen; l52.sinkDropdownOpen = false; }
                            else if (l52SinkDropdownRect.contains(clickPos)) { l52.sinkDropdownOpen = !l52.sinkDropdownOpen; l52.sourceDropdownOpen = false; }
                            else { l52.sourceDropdownOpen = false; l52.sinkDropdownOpen = false; }

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l52.reset(); score.resetAttempt(0, false); }
                            else if (l52FindPathBtnRect.contains(clickPos))
                            {
                                int parent[16], b = 0;
                                l52.currentAugPath.clear();
                                if (findAugmentingPathBFS(l52.graph, l52.residual, l52.sourceVertex, l52.sinkVertex, parent, b))
                                {
                                    reconstructPath(parent, l52.sourceVertex, l52.sinkVertex, l52.currentAugPath);
                                    l52.currentBottleneck = b;
                                    int p = 0;
                                    appendStrBuf(l52.statusMsg, p, 96, "Found path (cap=");
                                    appendIntBuf(l52.statusMsg, p, 96, b);
                                    appendStrBuf(l52.statusMsg, p, 96, ")");
                                }
                                else
                                {
                                    l52.currentBottleneck = 0;
                                    int p = 0;
                                    appendStrBuf(l52.statusMsg, p, 96, "No augmenting path left.");
                                }
                                l52.updateStatePanel();
                            }
                            else if (l52ApplyFlowBtnRect.contains(clickPos) || l52StepBtnRect.contains(clickPos))
                            {
                                if (l52.currentAugPath.size() < 2)
                                {
                                    int parent[16], b = 0;
                                    if (findAugmentingPathBFS(l52.graph, l52.residual, l52.sourceVertex, l52.sinkVertex, parent, b))
                                    {
                                        reconstructPath(parent, l52.sourceVertex, l52.sinkVertex, l52.currentAugPath);
                                        l52.currentBottleneck = b;
                                    }
                                }
                                if (l52.currentAugPath.size() >= 2 && l52.currentBottleneck > 0)
                                {
                                    int b = l52.currentBottleneck;
                                    for (int i = 0; i + 1 < l52.currentAugPath.size(); ++i)
                                    {
                                        int u = l52.currentAugPath[i], v = l52.currentAugPath[i + 1];
                                        l52.residual[u][v] -= b; l52.residual[v][u] += b; l52.flowOnEdge[u][v] += b;
                                    }
                                    l52.totalFlow += b;
                                    l52.currentAugPath.clear(); l52.currentBottleneck = 0;
                                    int p = 0;
                                    appendStrBuf(l52.statusMsg, p, 96, "Augmented flow by ");
                                    appendIntBuf(l52.statusMsg, p, 96, b);
                                    l52.updateStatePanel();
                                }
                            }
                            else if (l52RunBtnRect.contains(clickPos))
                            {
                                l52.resetResidual();
                                int parent[16], b = 0;
                                while (findAugmentingPathBFS(l52.graph, l52.residual, l52.sourceVertex, l52.sinkVertex, parent, b))
                                {
                                    int cur = l52.sinkVertex;
                                    while (cur != l52.sourceVertex)
                                    {
                                        int prev = parent[cur];
                                        l52.residual[prev][cur] -= b; l52.residual[cur][prev] += b; l52.flowOnEdge[prev][cur] += b;
                                        cur = prev;
                                    }
                                    l52.totalFlow += b;
                                }
                                int p = 0;
                                appendStrBuf(l52.statusMsg, p, 96, "Edmonds-Karp complete.");
                                l52.updateStatePanel();
                            }
                            else if (l52MinCutBtnRect.contains(clickPos)) { l52.computeMinCutSet(); l52.showMinCut = true; l52.updateStatePanel(); }
                            else if (l52FlowInputRect.contains(clickPos)) l52.activeField = 0;
                            else if (submitRect.contains(clickPos))
                            {
                                const int expectedMaxFlow = computeEdmondsKarpMaxFlow(l52.graph, l52.sourceVertex, l52.sinkVertex);
                                int flowVal = -1;
                                const bool flowOk = parseIntegerString(l52.maxFlowInput, flowVal) && (flowVal == expectedMaxFlow);
                                if (!flowOk) score.addMistake(2);
                                earnedStars = score.computeEarnedStars(flowOk);
                                score.recordLevelResult(9, flowOk, earnedStars);
                                setSub(flowOk ? 3 : 4);
                            }
                            else if (!l52SourceDropdownRect.contains(clickPos) && !l52SinkDropdownRect.contains(clickPos)) l52.activeField = -1;
                        }
                    }
                    else if (subScreen == 3)
                    {
                        if (passBackRect.contains(clickPos)) return ACT_RET_TO_MAP;
                        else if (passReplayRect.contains(clickPos)) setSub(lastLevel);
                        else if (passNextRect.contains(clickPos))
                        {
                            if (lastLevel == 1) setSub(2);
                            else return ACT_RET_TO_MAP;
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
                        if (!digitsOnly || (ch >= '0' && ch <= '9')) appendCharToBuffer(buf, maxLen, ch);
                    }
                };
                if (subScreen == 1 && l51.activeField != -1)
                {
                    if (l51.activeField == 0) handleChar(l51.pointsInput, 32, false);
                    else if (l51.activeField == 1) handleChar(l51.edgesInput, 64, false);
                    else if (l51.activeField == 2) handleChar(l51.numPointsInput, 16, true);
                    else handleChar(l51.numBridgesInput, 16, true);
                }
                else if (subScreen == 2 && l52.activeField == 0) handleChar(l52.maxFlowInput, 16, true);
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
            drawHoverHighlight(window, actM1Rect, actM1Rect.contains(mousePos), Color(220, 110, 105, 255));
            drawHoverHighlight(window, actM2Rect, actM2Rect.contains(mousePos), Color(220, 110, 105, 255));
        }
        else if (subScreen == 1)
        {
            drawLevelGraph(window, font, l51.graph, l51.selectedVertex, nullptr, nullptr, false, nullptr, false, -1, -1,
                nullptr, l51.computed ? l51.isBridge : nullptr, nullptr, l51.computed ? l51.isArticulation : nullptr);
            drawPrescribedStatePanel(window, font, l51.statePanelText);
            drawHeatIndicator(window, font, score);

            Text pTxt(font, l51.pointsInput, 19u);
            pTxt.setFillColor(Color::White);
            pTxt.setPosition({ l51PointsInputRect.position.x + 12.f, l51PointsInputRect.position.y + 2.f });
            window.draw(pTxt);

            Text eTxt(font, l51.edgesInput, 19u);
            eTxt.setFillColor(Color::White);
            eTxt.setPosition({ l51EdgesInputRect.position.x + 12.f, l51EdgesInputRect.position.y + 2.f });
            window.draw(eTxt);

            Text npTxt(font, l51.numPointsInput, 19u);
            npTxt.setFillColor(Color::White);
            npTxt.setPosition({ l51NumPtsInputRect.position.x + 12.f, l51NumPtsInputRect.position.y + 2.f });
            window.draw(npTxt);

            Text nbTxt(font, l51.numBridgesInput, 19u);
            nbTxt.setFillColor(Color::White);
            nbTxt.setPosition({ l51NumBrInputRect.position.x + 12.f, l51NumBrInputRect.position.y + 2.f });
            window.draw(nbTxt);

            if (l51.activeField == 0) drawHoverHighlight(window, l51PointsInputRect, true, Color(90, 200, 235, 255));
            else if (l51.activeField == 1) drawHoverHighlight(window, l51EdgesInputRect, true, Color(90, 200, 235, 255));
            else if (l51.activeField == 2) drawHoverHighlight(window, l51NumPtsInputRect, true, Color(90, 200, 235, 255));
            else if (l51.activeField == 3) drawHoverHighlight(window, l51NumBrInputRect, true, Color(90, 200, 235, 255));

            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l51RunBtnRect, l51RunBtnRect.contains(mousePos), Color(90, 200, 235, 255));
            drawHoverHighlight(window, l51StepBtnRect, l51StepBtnRect.contains(mousePos), Color(90, 200, 235, 255));
            drawHoverHighlight(window, l51TestRemBtnRect, l51TestRemBtnRect.contains(mousePos), Color(90, 200, 235, 255));
        }
        else if (subScreen == 2)
        {
            bool cutEdges[32] = {};
            if (l52.showMinCut)
            {
                for (int e = 0; e < l52.graph.edgeCount; ++e)
                {
                    if (l52.minCutReachable[l52.graph.edges[e].from] && !l52.minCutReachable[l52.graph.edges[e].to]) cutEdges[e] = true;
                }
            }
            drawLevelGraph(window, font, l52.graph, l52.sourceVertex, nullptr, nullptr, false,
                l52.currentAugPath.size() > 0 ? &l52.currentAugPath : nullptr, false, -1, -1,
                nullptr, l52.showMinCut ? cutEdges : nullptr, nullptr, nullptr, l52.flowOnEdge);
            drawPrescribedStatePanel(window, font, l52.statePanelText);
            drawHeatIndicator(window, font, score);

            Text srcTxt(font, vertexLabels[l52.sourceVertex], 19u);
            srcTxt.setFillColor(Color::White);
            srcTxt.setPosition({ l52SourceDropdownRect.position.x + 14.f, l52SourceDropdownRect.position.y + 2.f });
            window.draw(srcTxt);

            Text snkTxt(font, vertexLabels[l52.sinkVertex], 19u);
            snkTxt.setFillColor(Color::White);
            snkTxt.setPosition({ l52SinkDropdownRect.position.x + 14.f, l52SinkDropdownRect.position.y + 2.f });
            window.draw(snkTxt);

            Text flwTxt(font, l52.maxFlowInput, 19u);
            flwTxt.setFillColor(Color::White);
            flwTxt.setPosition({ l52FlowInputRect.position.x + 12.f, l52FlowInputRect.position.y + 2.f });
            window.draw(flwTxt);

            if (l52.activeField == 0) drawHoverHighlight(window, l52FlowInputRect, true, Color(90, 200, 235, 255));

            drawHoverHighlight(window, l52SourceDropdownRect, l52SourceDropdownRect.contains(mousePos), Color(90, 200, 235, 220));
            drawHoverHighlight(window, l52SinkDropdownRect, l52SinkDropdownRect.contains(mousePos), Color(90, 200, 235, 220));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l52RunBtnRect, l52RunBtnRect.contains(mousePos), Color(90, 200, 235, 255));
            drawHoverHighlight(window, l52StepBtnRect, l52StepBtnRect.contains(mousePos), Color(90, 200, 235, 255));
            drawHoverHighlight(window, l52FindPathBtnRect, l52FindPathBtnRect.contains(mousePos), Color(90, 200, 235, 255));
            drawHoverHighlight(window, l52ApplyFlowBtnRect, l52ApplyFlowBtnRect.contains(mousePos), Color(90, 200, 235, 255));
            drawHoverHighlight(window, l52MinCutBtnRect, l52MinCutBtnRect.contains(mousePos) || l52.showMinCut, Color(235, 105, 105, 255));

            if (l52.sourceDropdownOpen)
                drawDropdownMenu(window, font, l52SourceDropdownRect, mousePos, vertexLabels, l52.graph.vertexCount, Color(35, 22, 24, 245), Color(95, 50, 55, 245), Color(205, 115, 115, 180));
            if (l52.sinkDropdownOpen)
                drawDropdownMenu(window, font, l52SinkDropdownRect, mousePos, vertexLabels, l52.graph.vertexCount, Color(35, 22, 24, 245), Color(95, 50, 55, 245), Color(205, 115, 115, 180));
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
