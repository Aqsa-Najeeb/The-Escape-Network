#include "GameCore.hpp"

using namespace std;
using namespace sf;

static const char* ACT3_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act3.png";
static const char* L31_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\3_1.png";
static const char* L32_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\3_2.png";
static const char* PASS3_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass3.png";
static const char* FAIL3_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail3.png";

struct Act3L1State
{
    Graph graph;
    int sortedEdges[16];
    bool sortedFlag;
    int cursor;
    bool acceptedEdges[16];
    bool rejectedEdges[16];
    UnionFind uf;
    int totalCost;
    int selectedEdgeChoice;
    bool edgeDropdownOpen;
    int acceptRadio;
    char costInput[16];
    char edgesInput[16];
    int activeField;
    char statePanelText[768];

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "KRUSKAL + UNION-FIND\n\n");
        appendStrBuf(statePanelText, pos, 768, sortedFlag ? "Edges (sorted):\n" : "Edges (unsorted):\n");
        for (int i = 0; i < graph.edgeCount; ++i)
        {
            int eid = sortedEdges[i];
            const GraphEdge& e = graph.edges[eid];
            if (sortedFlag && i == cursor) appendStrBuf(statePanelText, pos, 768, "> ");
            else appendStrBuf(statePanelText, pos, 768, "  ");
            appendCharBuf(statePanelText, pos, 768, graph.vertices[e.from].label);
            appendCharBuf(statePanelText, pos, 768, '-');
            appendCharBuf(statePanelText, pos, 768, graph.vertices[e.to].label);
            appendStrBuf(statePanelText, pos, 768, " (w=");
            appendIntBuf(statePanelText, pos, 768, e.weight);
            appendCharBuf(statePanelText, pos, 768, ')');
            if (acceptedEdges[eid]) appendStrBuf(statePanelText, pos, 768, " [MST]");
            else if (rejectedEdges[eid]) appendStrBuf(statePanelText, pos, 768, " [REJ]");
            appendCharBuf(statePanelText, pos, 768, '\n');
        }
        appendStrBuf(statePanelText, pos, 768, "\nMST Weight: ");
        appendIntBuf(statePanelText, pos, 768, totalCost);
    }

    void reset()
    {
        setupLevel3_1Graph(graph);
        for (int i = 0; i < 16; ++i) { sortedEdges[i] = i; acceptedEdges[i] = false; rejectedEdges[i] = false; }
        sortedFlag = false;
        cursor = 0;
        uf.init(graph.vertexCount);
        totalCost = 0;
        selectedEdgeChoice = -1;
        edgeDropdownOpen = false;
        acceptRadio = -1;
        costInput[0] = '\0';
        edgesInput[0] = '\0';
        activeField = -1;
        updateStatePanel();
    }
};

struct Act3L2State
{
    Graph graph;
    int startVertex;
    int edgeChoice;
    bool startDropdownOpen;
    bool edgeDropdownOpen;
    char costInput[16];
    char edgesInput[16];
    int activeField;
    bool inMst[16];
    bool mstEdges[16];
    int mstCount;
    int totalCost;
    bool showCandidates;
    char statePanelText[768];

    int findCheapestCrossingEdge() const
    {
        int bestEid = -1;
        int bestW = INF_DIST;
        for (int i = 0; i < graph.edgeCount; ++i)
        {
            const GraphEdge& e = graph.edges[i];
            if (inMst[e.from] != inMst[e.to])
            {
                if (e.weight < bestW) { bestW = e.weight; bestEid = i; }
            }
        }
        return bestEid;
    }

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "PRIM'S ALGORITHM\n\nIn MST: ");
        for (int i = 0; i < graph.vertexCount; ++i)
        {
            if (inMst[i]) { appendCharBuf(statePanelText, pos, 768, graph.vertices[i].label); appendCharBuf(statePanelText, pos, 768, ' '); }
        }
        appendStrBuf(statePanelText, pos, 768, "\nEdges: ");
        appendIntBuf(statePanelText, pos, 768, mstCount);
        appendStrBuf(statePanelText, pos, 768, " / ");
        appendIntBuf(statePanelText, pos, 768, graph.vertexCount - 1);
        appendStrBuf(statePanelText, pos, 768, "\nTotal Cost: ");
        appendIntBuf(statePanelText, pos, 768, totalCost);

        if (showCandidates)
        {
            appendStrBuf(statePanelText, pos, 768, "\n\nCrossing Candidates:\n");
            for (int i = 0; i < graph.edgeCount; ++i)
            {
                const GraphEdge& e = graph.edges[i];
                if (inMst[e.from] != inMst[e.to])
                {
                    appendCharBuf(statePanelText, pos, 768, graph.vertices[e.from].label);
                    appendCharBuf(statePanelText, pos, 768, '-');
                    appendCharBuf(statePanelText, pos, 768, graph.vertices[e.to].label);
                    appendStrBuf(statePanelText, pos, 768, " (w=");
                    appendIntBuf(statePanelText, pos, 768, e.weight);
                    appendStrBuf(statePanelText, pos, 768, ")\n");
                }
            }
        }
    }

    void resetMstFromStart()
    {
        for (int i = 0; i < 16; ++i) { inMst[i] = false; mstEdges[i] = false; }
        inMst[startVertex] = true;
        mstCount = 0;
        totalCost = 0;
        updateStatePanel();
    }

    void reset()
    {
        setupLevel3_2Graph(graph);
        startVertex = 0;
        edgeChoice = -1;
        startDropdownOpen = false;
        edgeDropdownOpen = false;
        costInput[0] = '\0';
        edgesInput[0] = '\0';
        activeField = -1;
        showCandidates = false;
        resetMstFromStart();
    }
};

int runAct3(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen)
{
    Texture actTex, l31Tex, l32Tex, passTex, failTex;
    if (!actTex.loadFromFile(ACT3_IMAGE_PATH) ||
        !l31Tex.loadFromFile(L31_IMAGE_PATH) ||
        !l32Tex.loadFromFile(L32_IMAGE_PATH) ||
        !passTex.loadFromFile(PASS3_IMAGE_PATH) ||
        !failTex.loadFromFile(FAIL3_IMAGE_PATH))
        return ACT_RET_TO_MAP;

    Sprite bg(actTex);
    fitSpriteToWindow(bg, actTex);

    int subScreen = initialSubScreen;
    int lastLevel = 1;
    int earnedStars = 0;

    Act3L1State l31; l31.reset();
    Act3L2State l32; l32.reset();

    auto setSub = [&](int s)
    {
        subScreen = s;
        if (s == 0) { bg.setTexture(actTex, true); fitSpriteToWindow(bg, actTex); }
        else if (s == 1) { lastLevel = 1; l31.reset(); score.resetAttempt(0, false); bg.setTexture(l31Tex, true); fitSpriteToWindow(bg, l31Tex); }
        else if (s == 2) { lastLevel = 2; l32.reset(); score.resetAttempt(0, false); bg.setTexture(l32Tex, true); fitSpriteToWindow(bg, l32Tex); }
        else if (s == 3) { bg.setTexture(passTex, true); fitSpriteToWindow(bg, passTex); }
        else if (s == 4) { bg.setTexture(failTex, true); fitSpriteToWindow(bg, failTex); }
    };
    setSub(initialSubScreen);

    const FloatRect actBackRect({ 36.f, 18.f }, { 86.f, 68.f });
    const FloatRect actM1Rect({ 996.f, 304.f }, { 752.f, 122.f });
    const FloatRect actM2Rect({ 996.f, 629.f }, { 752.f, 125.f });

    const FloatRect submitRect({ 48.f, 850.f }, { 268.f, 56.f });
    const FloatRect backToMapBottomRect({ 36.f, 970.f }, { 244.f, 90.f });
    const FloatRect resetBottomRect({ 295.f, 970.f }, { 155.f, 90.f });

    const FloatRect l31EdgeDropdownRect({ 50.f, 289.f }, { 228.f, 30.f });
    const FloatRect l31AcceptRadioRect({ 45.f, 418.f }, { 85.f, 26.f });
    const FloatRect l31RejectRadioRect({ 135.f, 418.f }, { 85.f, 26.f });
    const FloatRect l31CostInputRect({ 50.f, 562.f }, { 236.f, 30.f });
    const FloatRect l31EdgesInputRect({ 50.f, 713.f }, { 236.f, 30.f });
    const FloatRect l31RunBtnRect({ 570.f, 970.f }, { 230.f, 90.f });
    const FloatRect l31SortBtnRect({ 825.f, 970.f }, { 230.f, 90.f });
    const FloatRect l31AcceptBtnRect({ 1080.f, 970.f }, { 365.f, 90.f });
    const FloatRect l31RejectBtnRect({ 1470.f, 970.f }, { 385.f, 90.f });

    const FloatRect l32StartDropdownRect({ 50.f, 289.f }, { 228.f, 30.f });
    const FloatRect l32EdgeDropdownRect({ 50.f, 429.f }, { 228.f, 30.f });
    const FloatRect l32CostInputRect({ 50.f, 562.f }, { 236.f, 30.f });
    const FloatRect l32EdgesInputRect({ 50.f, 721.f }, { 236.f, 30.f });
    const FloatRect l32RunBtnRect({ 570.f, 970.f }, { 230.f, 90.f });
    const FloatRect l32StepBtnRect({ 825.f, 970.f }, { 230.f, 90.f });
    const FloatRect l32AddBtnRect({ 1080.f, 970.f }, { 365.f, 90.f });
    const FloatRect l32CandBtnRect({ 1470.f, 970.f }, { 385.f, 90.f });

    const FloatRect passBackRect({ 290.f, 755.f }, { 355.f, 77.f });
    const FloatRect passReplayRect({ 740.f, 755.f }, { 355.f, 77.f });
    const FloatRect passNextRect({ 1188.f, 755.f }, { 442.f, 77.f });
    const FloatRect failBackRect({ 528.f, 755.f }, { 357.f, 77.f });
    const FloatRect failTryAgainRect({ 978.f, 755.f }, { 436.f, 77.f });

    const char* vertexLabels[6] = { "A", "B", "C", "D", "E", "F" };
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
                        bool handled = false;
                        if (l31.edgeDropdownOpen)
                        {
                            for (int e = 0; e < l31.graph.edgeCount; ++e)
                            {
                                FloatRect itemRect({ l31EdgeDropdownRect.position.x, l31EdgeDropdownRect.position.y + 30.f + e * 28.f }, { l31EdgeDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l31.selectedEdgeChoice = e; l31.edgeDropdownOpen = false; handled = true; break; }
                            }
                        }
                        if (!handled)
                        {
                            if (l31EdgeDropdownRect.contains(clickPos)) l31.edgeDropdownOpen = !l31.edgeDropdownOpen;
                            else l31.edgeDropdownOpen = false;

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l31.reset(); score.resetAttempt(0, false); }
                            else if (l31SortBtnRect.contains(clickPos))
                            {
                                sortEdgeIndicesByWeight(l31.graph, l31.sortedEdges, l31.graph.edgeCount);
                                l31.sortedFlag = true; l31.cursor = 0; l31.updateStatePanel();
                            }
                            else if (l31AcceptBtnRect.contains(clickPos))
                            {
                                if (!l31.sortedFlag) { sortEdgeIndicesByWeight(l31.graph, l31.sortedEdges, l31.graph.edgeCount); l31.sortedFlag = true; }
                                if (l31.cursor < l31.graph.edgeCount)
                                {
                                    int eid = l31.sortedEdges[l31.cursor];
                                    const GraphEdge& e = l31.graph.edges[eid];
                                    if (l31.uf.unite(e.from, e.to)) { l31.acceptedEdges[eid] = true; l31.totalCost += e.weight; }
                                    else { l31.rejectedEdges[eid] = true; score.addMistake(1); }
                                    ++l31.cursor;
                                    l31.updateStatePanel();
                                }
                            }
                            else if (l31RejectBtnRect.contains(clickPos))
                            {
                                if (!l31.sortedFlag) { sortEdgeIndicesByWeight(l31.graph, l31.sortedEdges, l31.graph.edgeCount); l31.sortedFlag = true; }
                                if (l31.cursor < l31.graph.edgeCount)
                                {
                                    int eid = l31.sortedEdges[l31.cursor];
                                    l31.rejectedEdges[eid] = true;
                                    ++l31.cursor;
                                    l31.updateStatePanel();
                                }
                            }
                            else if (l31RunBtnRect.contains(clickPos))
                            {
                                sortEdgeIndicesByWeight(l31.graph, l31.sortedEdges, l31.graph.edgeCount);
                                l31.sortedFlag = true;
                                l31.uf.init(l31.graph.vertexCount);
                                l31.totalCost = 0;
                                for (int i = 0; i < l31.graph.edgeCount; ++i)
                                {
                                    int eid = l31.sortedEdges[i];
                                    l31.acceptedEdges[eid] = false; l31.rejectedEdges[eid] = false;
                                    const GraphEdge& e = l31.graph.edges[eid];
                                    if (l31.uf.unite(e.from, e.to)) { l31.acceptedEdges[eid] = true; l31.totalCost += e.weight; }
                                    else l31.rejectedEdges[eid] = true;
                                }
                                l31.cursor = l31.graph.edgeCount;
                                l31.updateStatePanel();
                            }
                            else if (l31AcceptRadioRect.contains(clickPos)) l31.acceptRadio = 1;
                            else if (l31RejectRadioRect.contains(clickPos)) l31.acceptRadio = 0;
                            else if (l31CostInputRect.contains(clickPos)) l31.activeField = 0;
                            else if (l31EdgesInputRect.contains(clickPos)) l31.activeField = 1;
                            else if (submitRect.contains(clickPos))
                            {
                                int sortedTmp[16];
                                sortEdgeIndicesByWeight(l31.graph, sortedTmp, l31.graph.edgeCount);
                                UnionFind ufTmp; ufTmp.init(l31.graph.vertexCount);
                                int expectedCost = 0, expectedEdges = 0;
                                for (int i = 0; i < l31.graph.edgeCount; ++i)
                                {
                                    const GraphEdge& e = l31.graph.edges[sortedTmp[i]];
                                    if (ufTmp.unite(e.from, e.to)) { expectedCost += e.weight; ++expectedEdges; }
                                }
                                const bool minEdgeOk = (l31.selectedEdgeChoice >= 0 && l31.graph.edges[l31.selectedEdgeChoice].weight == l31.graph.edges[sortedTmp[0]].weight);
                                const bool acceptOk = (l31.acceptRadio == 1);
                                int costVal = -1, edgesVal = -1;
                                const bool costOk = parseIntegerString(l31.costInput, costVal) && (costVal == expectedCost);
                                const bool edgesOk = parseIntegerString(l31.edgesInput, edgesVal) && (edgesVal == expectedEdges);
                                const bool passed = (minEdgeOk && acceptOk && costOk && edgesOk);
                                if (!passed) score.addMistake(2);
                                earnedStars = score.computeEarnedStars(passed);
                                score.recordLevelResult(4, passed, earnedStars);
                                setSub(passed ? 3 : 4);
                            }
                            else if (!l31EdgeDropdownRect.contains(clickPos)) l31.activeField = -1;
                        }
                    }
                    else if (subScreen == 2)
                    {
                        bool handled = false;
                        if (l32.startDropdownOpen)
                        {
                            for (int v = 0; v < l32.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l32StartDropdownRect.position.x, l32StartDropdownRect.position.y + 30.f + v * 28.f }, { l32StartDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l32.startVertex = v; l32.startDropdownOpen = false; l32.resetMstFromStart(); handled = true; break; }
                            }
                        }
                        if (!handled && l32.edgeDropdownOpen)
                        {
                            for (int e = 0; e < l32.graph.edgeCount; ++e)
                            {
                                FloatRect itemRect({ l32EdgeDropdownRect.position.x, l32EdgeDropdownRect.position.y + 30.f + e * 28.f }, { l32EdgeDropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l32.edgeChoice = e; l32.edgeDropdownOpen = false; handled = true; break; }
                            }
                        }
                        if (!handled)
                        {
                            if (l32StartDropdownRect.contains(clickPos)) { l32.startDropdownOpen = !l32.startDropdownOpen; l32.edgeDropdownOpen = false; }
                            else if (l32EdgeDropdownRect.contains(clickPos)) { l32.edgeDropdownOpen = !l32.edgeDropdownOpen; l32.startDropdownOpen = false; }
                            else { l32.startDropdownOpen = false; l32.edgeDropdownOpen = false; }

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l32.reset(); score.resetAttempt(0, false); }
                            else if (l32CandBtnRect.contains(clickPos)) { l32.showCandidates = !l32.showCandidates; l32.updateStatePanel(); }
                            else if (l32StepBtnRect.contains(clickPos) || l32AddBtnRect.contains(clickPos))
                            {
                                int bestEid = l32.findCheapestCrossingEdge();
                                if (bestEid != -1)
                                {
                                    const GraphEdge& e = l32.graph.edges[bestEid];
                                    l32.mstEdges[bestEid] = true; l32.inMst[e.from] = true; l32.inMst[e.to] = true;
                                    ++l32.mstCount; l32.totalCost += e.weight; l32.updateStatePanel();
                                }
                            }
                            else if (l32RunBtnRect.contains(clickPos))
                            {
                                l32.resetMstFromStart();
                                IntArray primEdges; int primCost = 0;
                                computePrimMST(l32.graph, l32.startVertex, primEdges, primCost);
                                for (int i = 0; i < primEdges.size(); ++i)
                                {
                                    int eid = primEdges[i];
                                    l32.mstEdges[eid] = true;
                                    l32.inMst[l32.graph.edges[eid].from] = true;
                                    l32.inMst[l32.graph.edges[eid].to] = true;
                                }
                                l32.mstCount = primEdges.size(); l32.totalCost = primCost; l32.updateStatePanel();
                            }
                            else if (l32CostInputRect.contains(clickPos)) l32.activeField = 0;
                            else if (l32EdgesInputRect.contains(clickPos)) l32.activeField = 1;
                            else if (submitRect.contains(clickPos))
                            {
                                IntArray primEdges; int expectedCost = 0;
                                computePrimMST(l32.graph, l32.startVertex, primEdges, expectedCost);
                                const int expectedEdge = l32.findCheapestCrossingEdge();
                                const bool nextEdgeOk = (expectedEdge == -1 && l32.edgeChoice >= 0) ||
                                    (l32.edgeChoice >= 0 && expectedEdge >= 0 &&
                                    l32.graph.edges[l32.edgeChoice].weight == l32.graph.edges[expectedEdge].weight &&
                                    (l32.inMst[l32.graph.edges[l32.edgeChoice].from] != l32.inMst[l32.graph.edges[l32.edgeChoice].to]));
                                int costVal = -1, edgesVal = -1;
                                const bool costOk = parseIntegerString(l32.costInput, costVal) && (costVal == expectedCost);
                                const bool edgesOk = parseIntegerString(l32.edgesInput, edgesVal) && (edgesVal == primEdges.size());
                                const bool passed = (nextEdgeOk && costOk && edgesOk);
                                if (!passed) score.addMistake(2);
                                earnedStars = score.computeEarnedStars(passed);
                                score.recordLevelResult(5, passed, earnedStars);
                                setSub(passed ? 3 : 4);
                            }
                            else if (!l32StartDropdownRect.contains(clickPos) && !l32EdgeDropdownRect.contains(clickPos)) l32.activeField = -1;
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
                auto handleDigits = [&](char* buf)
                {
                    if (uc == 8) popCharFromBuffer(buf);
                    else if (uc >= '0' && uc <= '9') appendCharToBuffer(buf, 16, static_cast<char>(uc));
                };
                if (subScreen == 1 && l31.activeField != -1)
                    handleDigits(l31.activeField == 0 ? l31.costInput : l31.edgesInput);
                else if (subScreen == 2 && l32.activeField != -1)
                    handleDigits(l32.activeField == 0 ? l32.costInput : l32.edgesInput);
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
            drawHoverHighlight(window, actM1Rect, actM1Rect.contains(mousePos), Color(175, 200, 230, 255));
            drawHoverHighlight(window, actM2Rect, actM2Rect.contains(mousePos), Color(175, 200, 230, 255));
        }
        else if (subScreen == 1)
        {
            drawLevelGraph(window, font, l31.graph, -1, nullptr, nullptr, true, nullptr, false, -1, -1, l31.acceptedEdges, l31.rejectedEdges);
            drawPrescribedStatePanel(window, font, l31.statePanelText);
            drawHeatIndicator(window, font, score);

            char edgeStrings[16][16];
            const char* edgePtrs[16];
            for (int e = 0; e < l31.graph.edgeCount; ++e)
            {
                int p = 0;
                appendCharBuf(edgeStrings[e], p, 16, l31.graph.vertices[l31.graph.edges[e].from].label);
                appendCharBuf(edgeStrings[e], p, 16, '-');
                appendCharBuf(edgeStrings[e], p, 16, l31.graph.vertices[l31.graph.edges[e].to].label);
                appendStrBuf(edgeStrings[e], p, 16, " (");
                appendIntBuf(edgeStrings[e], p, 16, l31.graph.edges[e].weight);
                appendCharBuf(edgeStrings[e], p, 16, ')');
                edgePtrs[e] = edgeStrings[e];
            }
            if (l31.selectedEdgeChoice >= 0 && l31.selectedEdgeChoice < l31.graph.edgeCount)
            {
                Text edTxt(font, edgePtrs[l31.selectedEdgeChoice], 18u);
                edTxt.setFillColor(Color::White);
                edTxt.setPosition({ l31EdgeDropdownRect.position.x + 12.f, l31EdgeDropdownRect.position.y + 3.f });
                window.draw(edTxt);
            }

            if (l31.acceptRadio == 1 || l31.acceptRadio == 0)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ l31.acceptRadio == 1 ? 57.f : 144.f, 431.f });
                dot.setFillColor(Color(80, 225, 145));
                window.draw(dot);
            }

            Text cTxt(font, l31.costInput, 19u);
            cTxt.setFillColor(Color::White);
            cTxt.setPosition({ l31CostInputRect.position.x + 12.f, l31CostInputRect.position.y + 2.f });
            window.draw(cTxt);

            Text eTxt(font, l31.edgesInput, 19u);
            eTxt.setFillColor(Color::White);
            eTxt.setPosition({ l31EdgesInputRect.position.x + 12.f, l31EdgesInputRect.position.y + 2.f });
            window.draw(eTxt);

            if (l31.activeField == 0) drawHoverHighlight(window, l31CostInputRect, true, Color(230, 120, 140, 255));
            else if (l31.activeField == 1) drawHoverHighlight(window, l31EdgesInputRect, true, Color(230, 120, 140, 255));

            drawHoverHighlight(window, l31EdgeDropdownRect, l31EdgeDropdownRect.contains(mousePos), Color(230, 120, 140, 220));
            drawHoverHighlight(window, l31AcceptRadioRect, l31AcceptRadioRect.contains(mousePos), Color(230, 120, 140, 200));
            drawHoverHighlight(window, l31RejectRadioRect, l31RejectRadioRect.contains(mousePos), Color(230, 120, 140, 200));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l31RunBtnRect, l31RunBtnRect.contains(mousePos), Color(230, 120, 140, 255));
            drawHoverHighlight(window, l31SortBtnRect, l31SortBtnRect.contains(mousePos), Color(230, 120, 140, 255));
            drawHoverHighlight(window, l31AcceptBtnRect, l31AcceptBtnRect.contains(mousePos), Color(230, 120, 140, 255));
            drawHoverHighlight(window, l31RejectBtnRect, l31RejectBtnRect.contains(mousePos), Color(120, 235, 130, 255));

            if (l31.edgeDropdownOpen)
                drawDropdownMenu(window, font, l31EdgeDropdownRect, mousePos, edgePtrs, l31.graph.edgeCount, Color(26, 18, 28, 245), Color(85, 45, 65, 245), Color(210, 120, 145, 180));
        }
        else if (subScreen == 2)
        {
            drawLevelGraph(window, font, l32.graph, l32.startVertex, nullptr, nullptr, true, nullptr, false, -1, -1, l32.mstEdges, nullptr);
            drawPrescribedStatePanel(window, font, l32.statePanelText);
            drawHeatIndicator(window, font, score);

            Text startTxt(font, vertexLabels[l32.startVertex], 19u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l32StartDropdownRect.position.x + 14.f, l32StartDropdownRect.position.y + 2.f });
            window.draw(startTxt);

            char edgeStrings[16][16];
            const char* edgePtrs[16];
            for (int e = 0; e < l32.graph.edgeCount; ++e)
            {
                int p = 0;
                appendCharBuf(edgeStrings[e], p, 16, l32.graph.vertices[l32.graph.edges[e].from].label);
                appendCharBuf(edgeStrings[e], p, 16, '-');
                appendCharBuf(edgeStrings[e], p, 16, l32.graph.vertices[l32.graph.edges[e].to].label);
                appendStrBuf(edgeStrings[e], p, 16, " (");
                appendIntBuf(edgeStrings[e], p, 16, l32.graph.edges[e].weight);
                appendCharBuf(edgeStrings[e], p, 16, ')');
                edgePtrs[e] = edgeStrings[e];
            }
            if (l32.edgeChoice >= 0 && l32.edgeChoice < l32.graph.edgeCount)
            {
                Text edTxt(font, edgePtrs[l32.edgeChoice], 18u);
                edTxt.setFillColor(Color::White);
                edTxt.setPosition({ l32EdgeDropdownRect.position.x + 12.f, l32EdgeDropdownRect.position.y + 3.f });
                window.draw(edTxt);
            }

            Text cTxt(font, l32.costInput, 19u);
            cTxt.setFillColor(Color::White);
            cTxt.setPosition({ l32CostInputRect.position.x + 12.f, l32CostInputRect.position.y + 2.f });
            window.draw(cTxt);

            Text eTxt(font, l32.edgesInput, 19u);
            eTxt.setFillColor(Color::White);
            eTxt.setPosition({ l32EdgesInputRect.position.x + 12.f, l32EdgesInputRect.position.y + 2.f });
            window.draw(eTxt);

            if (l32.activeField == 0) drawHoverHighlight(window, l32CostInputRect, true, Color(230, 120, 140, 255));
            else if (l32.activeField == 1) drawHoverHighlight(window, l32EdgesInputRect, true, Color(230, 120, 140, 255));

            drawHoverHighlight(window, l32StartDropdownRect, l32StartDropdownRect.contains(mousePos), Color(230, 120, 140, 220));
            drawHoverHighlight(window, l32EdgeDropdownRect, l32EdgeDropdownRect.contains(mousePos), Color(230, 120, 140, 220));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l32RunBtnRect, l32RunBtnRect.contains(mousePos), Color(230, 120, 140, 255));
            drawHoverHighlight(window, l32StepBtnRect, l32StepBtnRect.contains(mousePos), Color(230, 120, 140, 255));
            drawHoverHighlight(window, l32AddBtnRect, l32AddBtnRect.contains(mousePos), Color(230, 120, 140, 255));
            drawHoverHighlight(window, l32CandBtnRect, l32CandBtnRect.contains(mousePos) || l32.showCandidates, Color(230, 120, 140, 255));

            if (l32.startDropdownOpen)
                drawDropdownMenu(window, font, l32StartDropdownRect, mousePos, vertexLabels, l32.graph.vertexCount, Color(26, 18, 28, 245), Color(85, 45, 65, 245), Color(210, 120, 145, 180));
            if (l32.edgeDropdownOpen)
                drawDropdownMenu(window, font, l32EdgeDropdownRect, mousePos, edgePtrs, l32.graph.edgeCount, Color(26, 18, 28, 245), Color(85, 45, 65, 245), Color(210, 120, 145, 180));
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
