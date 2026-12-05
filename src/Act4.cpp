#include "GameCore.hpp"

using namespace std;
using namespace sf;

static const char* ACT4_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act4.png";
static const char* L41_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\4_1.png";
static const char* L42_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\4_2.png";
static const char* PASS4_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass4.png";
static const char* FAIL4_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail4.png";

struct Act4L1State
{
    Graph graph;
    int zeroIndegreeChoice;
    bool dropdownOpen;
    char orderInput[64];
    int activeField;
    int cycleRadio;
    int indegree[16];
    bool processed[16];
    IntArray topoOrder;
    bool showIndegrees;
    char statusMsg[96];
    char statePanelText[768];

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "KAHN TOPOLOGICAL SORT\n\n");
        if (statusMsg[0] != '\0')
        {
            appendStrBuf(statePanelText, pos, 768, statusMsg);
            appendStrBuf(statePanelText, pos, 768, "\n\n");
        }
        if (showIndegrees)
        {
            appendStrBuf(statePanelText, pos, 768, "Indegrees:\n");
            for (int i = 0; i < graph.vertexCount; ++i)
            {
                appendCharBuf(statePanelText, pos, 768, graph.vertices[i].label);
                appendStrBuf(statePanelText, pos, 768, ": ");
                if (processed[i]) appendStrBuf(statePanelText, pos, 768, "Done\n");
                else { appendIntBuf(statePanelText, pos, 768, indegree[i]); appendCharBuf(statePanelText, pos, 768, '\n'); }
            }
            appendCharBuf(statePanelText, pos, 768, '\n');
        }
        appendStrBuf(statePanelText, pos, 768, "Order:\n");
        if (topoOrder.size() == 0) appendStrBuf(statePanelText, pos, 768, "(empty)");
        for (int i = 0; i < topoOrder.size(); ++i)
        {
            if (i > 0) appendStrBuf(statePanelText, pos, 768, " -> ");
            appendCharBuf(statePanelText, pos, 768, graph.vertices[topoOrder[i]].label);
        }
    }

    void stepOneTask()
    {
        int chosen = -1;
        for (int i = 0; i < graph.vertexCount; ++i)
        {
            if (!processed[i] && indegree[i] == 0) { chosen = i; break; }
        }
        if (chosen == -1) return;
        processed[chosen] = true;
        topoOrder.pushBack(chosen);
        for (int i = 0; i < graph.adj[chosen].size(); ++i)
            --indegree[graph.adj[chosen][i]];
        int p = 0;
        appendStrBuf(statusMsg, p, 96, "Processed task ");
        appendCharBuf(statusMsg, p, 96, graph.vertices[chosen].label);
        updateStatePanel();
    }

    void reset()
    {
        setupLevel4_1Graph(graph);
        for (int i = 0; i < 16; ++i) { indegree[i] = 0; processed[i] = false; }
        for (int e = 0; e < graph.edgeCount; ++e) ++indegree[graph.edges[e].to];
        topoOrder.clear();
        zeroIndegreeChoice = -1;
        dropdownOpen = false;
        orderInput[0] = '\0';
        activeField = -1;
        cycleRadio = -1;
        showIndegrees = true;
        statusMsg[0] = '\0';
        updateStatePanel();
    }
};

struct Act4L2State
{
    Graph graph;
    int startVertex;
    bool dropdownOpen;
    int bipartiteRadio;
    char teamAInput[16];
    char teamBInput[16];
    int activeField;
    int teamAssign[16];
    int selectedVertex;
    bool isBipartite;
    int conflictEdge;
    char statusMsg[96];
    char statePanelText[768];

    void updateStatePanel()
    {
        int pos = 0;
        appendStrBuf(statePanelText, pos, 768, "BIPARTITE 2-COLORING\n\n");
        if (statusMsg[0] != '\0')
        {
            appendStrBuf(statePanelText, pos, 768, statusMsg);
            appendStrBuf(statePanelText, pos, 768, "\n\n");
        }
        appendStrBuf(statePanelText, pos, 768, "Team A (Blue):\n");
        for (int i = 0; i < graph.vertexCount; ++i)
        {
            if (teamAssign[i] == 0) { appendCharBuf(statePanelText, pos, 768, graph.vertices[i].label); appendCharBuf(statePanelText, pos, 768, ' '); }
        }
        appendStrBuf(statePanelText, pos, 768, "\n\nTeam B (Teal):\n");
        for (int i = 0; i < graph.vertexCount; ++i)
        {
            if (teamAssign[i] == 1) { appendCharBuf(statePanelText, pos, 768, graph.vertices[i].label); appendCharBuf(statePanelText, pos, 768, ' '); }
        }
    }

    void reset()
    {
        setupLevel4_2Graph(graph);
        startVertex = 0;
        dropdownOpen = false;
        bipartiteRadio = -1;
        teamAInput[0] = '\0';
        teamBInput[0] = '\0';
        activeField = -1;
        selectedVertex = 0;
        for (int i = 0; i < 16; ++i) teamAssign[i] = -1;
        isBipartite = true;
        conflictEdge = -1;
        statusMsg[0] = '\0';
        updateStatePanel();
    }
};

int runAct4(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen)
{
    Texture actTex, l41Tex, l42Tex, passTex, failTex;
    if (!actTex.loadFromFile(ACT4_IMAGE_PATH) ||
        !l41Tex.loadFromFile(L41_IMAGE_PATH) ||
        !l42Tex.loadFromFile(L42_IMAGE_PATH) ||
        !passTex.loadFromFile(PASS4_IMAGE_PATH) ||
        !failTex.loadFromFile(FAIL4_IMAGE_PATH))
        return ACT_RET_TO_MAP;

    Sprite bg(actTex);
    fitSpriteToWindow(bg, actTex);

    int subScreen = initialSubScreen;
    int lastLevel = 1;
    int earnedStars = 0;

    Act4L1State l41; l41.reset();
    Act4L2State l42; l42.reset();

    auto setSub = [&](int s)
    {
        subScreen = s;
        if (s == 0) { bg.setTexture(actTex, true); fitSpriteToWindow(bg, actTex); }
        else if (s == 1) { lastLevel = 1; l41.reset(); score.resetAttempt(0, false); bg.setTexture(l41Tex, true); fitSpriteToWindow(bg, l41Tex); }
        else if (s == 2) { lastLevel = 2; l42.reset(); score.resetAttempt(0, false); bg.setTexture(l42Tex, true); fitSpriteToWindow(bg, l42Tex); }
        else if (s == 3) { bg.setTexture(passTex, true); fitSpriteToWindow(bg, passTex); }
        else if (s == 4) { bg.setTexture(failTex, true); fitSpriteToWindow(bg, failTex); }
    };
    setSub(initialSubScreen);

    const FloatRect actBackRect({ 36.f, 18.f }, { 86.f, 68.f });
    const FloatRect actM1Rect({ 996.f, 304.f }, { 752.f, 122.f });
    const FloatRect actM2Rect({ 996.f, 629.f }, { 752.f, 125.f });

    const FloatRect submitRect({ 48.f, 814.f }, { 268.f, 54.f });
    const FloatRect backToMapBottomRect({ 36.f, 970.f }, { 244.f, 90.f });
    const FloatRect resetBottomRect({ 295.f, 970.f }, { 155.f, 90.f });

    const FloatRect l41DropdownRect({ 50.f, 289.f }, { 228.f, 30.f });
    const FloatRect l41OrderInputRect({ 50.f, 414.f }, { 228.f, 30.f });
    const FloatRect l41YesRadioRect({ 45.f, 548.f }, { 64.f, 28.f });
    const FloatRect l41NoRadioRect({ 115.f, 548.f }, { 64.f, 28.f });
    const FloatRect l41RunBtnRect({ 530.f, 970.f }, { 175.f, 90.f });
    const FloatRect l41StepBtnRect({ 725.f, 970.f }, { 175.f, 90.f });
    const FloatRect l41CheckOrderBtnRect({ 920.f, 970.f }, { 210.f, 90.f });
    const FloatRect l41CheckCycleBtnRect({ 1150.f, 970.f }, { 210.f, 90.f });
    const FloatRect l41IndegBtnRect({ 1380.f, 970.f }, { 245.f, 90.f });
    const FloatRect l41ProcessBtnRect({ 1645.f, 970.f }, { 230.f, 90.f });

    const FloatRect l42DropdownRect({ 50.f, 289.f }, { 228.f, 30.f });
    const FloatRect l42YesRadioRect({ 45.f, 410.f }, { 64.f, 28.f });
    const FloatRect l42NoRadioRect({ 115.f, 410.f }, { 64.f, 28.f });
    const FloatRect l42TeamAInputRect({ 50.f, 562.f }, { 228.f, 30.f });
    const FloatRect l42TeamBInputRect({ 50.f, 722.f }, { 228.f, 30.f });
    const FloatRect l42RunBtnRect({ 530.f, 970.f }, { 175.f, 90.f });
    const FloatRect l42StepBtnRect({ 725.f, 970.f }, { 175.f, 90.f });
    const FloatRect l42TeamABtnRect({ 920.f, 970.f }, { 175.f, 90.f });
    const FloatRect l42TeamBBtnRect({ 1115.f, 970.f }, { 175.f, 90.f });
    const FloatRect l42CheckTeamBtnRect({ 1310.f, 970.f }, { 250.f, 90.f });
    const FloatRect l42CheckBipBtnRect({ 1580.f, 970.f }, { 295.f, 90.f });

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
                        if (l41.dropdownOpen)
                        {
                            for (int v = 0; v < l41.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l41DropdownRect.position.x, l41DropdownRect.position.y + 30.f + v * 28.f }, { l41DropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l41.zeroIndegreeChoice = v; l41.dropdownOpen = false; handled = true; break; }
                            }
                        }
                        if (!handled)
                        {
                            if (l41DropdownRect.contains(clickPos)) l41.dropdownOpen = !l41.dropdownOpen;
                            else l41.dropdownOpen = false;

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l41.reset(); score.resetAttempt(0, false); }
                            else if (l41StepBtnRect.contains(clickPos) || l41ProcessBtnRect.contains(clickPos)) l41.stepOneTask();
                            else if (l41RunBtnRect.contains(clickPos))
                            {
                                bool hasCycle = false;
                                computeKahnTopologicalSort(l41.graph, l41.topoOrder, hasCycle);
                                for (int i = 0; i < l41.graph.vertexCount; ++i) { l41.processed[i] = true; l41.indegree[i] = 0; }
                                int p = 0;
                                appendStrBuf(l41.statusMsg, p, 96, hasCycle ? "Directed cycle found!" : "Valid DAG order complete.");
                                l41.updateStatePanel();
                            }
                            else if (l41CheckOrderBtnRect.contains(clickPos))
                            {
                                const bool ok = checkTopologicalOrderAnswer(l41.graph, l41.orderInput);
                                if (!ok) score.addMistake(1);
                                int p = 0;
                                appendStrBuf(l41.statusMsg, p, 96, ok ? "Order is valid!" : "Order invalid.");
                                l41.updateStatePanel();
                            }
                            else if (l41CheckCycleBtnRect.contains(clickPos))
                            {
                                IntArray tmp; bool hasCycle = false;
                                computeKahnTopologicalSort(l41.graph, tmp, hasCycle);
                                int p = 0;
                                appendStrBuf(l41.statusMsg, p, 96, hasCycle ? "Cycle exists!" : "No cycle (DAG).");
                                l41.updateStatePanel();
                            }
                            else if (l41IndegBtnRect.contains(clickPos)) { l41.showIndegrees = !l41.showIndegrees; l41.updateStatePanel(); }
                            else if (l41OrderInputRect.contains(clickPos)) l41.activeField = 0;
                            else if (l41YesRadioRect.contains(clickPos)) l41.cycleRadio = 1;
                            else if (l41NoRadioRect.contains(clickPos)) l41.cycleRadio = 0;
                            else if (submitRect.contains(clickPos))
                            {
                                IntArray tmp; bool hasCycle = false;
                                computeKahnTopologicalSort(l41.graph, tmp, hasCycle);
                                const bool zeroOk = (l41.zeroIndegreeChoice >= 0 && l41.indegree[l41.zeroIndegreeChoice] == 0);
                                const bool orderOk = checkTopologicalOrderAnswer(l41.graph, l41.orderInput);
                                const bool cycleOk = (l41.cycleRadio == (hasCycle ? 1 : 0));
                                const bool passed = (zeroOk && orderOk && cycleOk);
                                if (!passed) score.addMistake(2);
                                earnedStars = score.computeEarnedStars(passed);
                                score.recordLevelResult(6, passed, earnedStars);
                                setSub(passed ? 3 : 4);
                            }
                            else if (!l41DropdownRect.contains(clickPos)) l41.activeField = -1;
                        }
                    }
                    else if (subScreen == 2)
                    {
                        bool handled = false;
                        if (l42.dropdownOpen)
                        {
                            for (int v = 0; v < l42.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect({ l42DropdownRect.position.x, l42DropdownRect.position.y + 30.f + v * 28.f }, { l42DropdownRect.size.x, 28.f });
                                if (itemRect.contains(clickPos)) { l42.startVertex = v; l42.selectedVertex = v; l42.dropdownOpen = false; handled = true; break; }
                            }
                        }
                        if (!handled)
                        {
                            if (l42DropdownRect.contains(clickPos)) l42.dropdownOpen = !l42.dropdownOpen;
                            else l42.dropdownOpen = false;

                            if (backToMapBottomRect.contains(clickPos)) return ACT_RET_TO_MAP;
                            else if (resetBottomRect.contains(clickPos)) { l42.reset(); score.resetAttempt(0, false); }
                            else if (l42TeamABtnRect.contains(clickPos)) { l42.teamAssign[l42.selectedVertex] = 0; l42.updateStatePanel(); }
                            else if (l42TeamBBtnRect.contains(clickPos)) { l42.teamAssign[l42.selectedVertex] = 1; l42.updateStatePanel(); }
                            else if (l42CheckTeamBtnRect.contains(clickPos))
                            {
                                l42.conflictEdge = -1;
                                for (int e = 0; e < l42.graph.edgeCount; ++e)
                                {
                                    int u = l42.graph.edges[e].from, v = l42.graph.edges[e].to;
                                    if (l42.teamAssign[u] != -1 && l42.teamAssign[u] == l42.teamAssign[v]) { l42.conflictEdge = e; break; }
                                }
                                if (l42.conflictEdge != -1) score.addMistake(1);
                                int p = 0;
                                appendStrBuf(l42.statusMsg, p, 96, l42.conflictEdge == -1 ? "Teams valid so far!" : "Same-team edge conflict!");
                                l42.updateStatePanel();
                            }
                            else if (l42RunBtnRect.contains(clickPos) || l42StepBtnRect.contains(clickPos) || l42CheckBipBtnRect.contains(clickPos))
                            {
                                checkBipartiteBFS(l42.graph, l42.startVertex, l42.teamAssign, l42.isBipartite, l42.conflictEdge);
                                int p = 0;
                                appendStrBuf(l42.statusMsg, p, 96, l42.isBipartite ? "Graph is Bipartite!" : "Conflict: Not Bipartite!");
                                l42.updateStatePanel();
                            }
                            else if (l42YesRadioRect.contains(clickPos)) l42.bipartiteRadio = 1;
                            else if (l42NoRadioRect.contains(clickPos)) l42.bipartiteRadio = 0;
                            else if (l42TeamAInputRect.contains(clickPos)) l42.activeField = 0;
                            else if (l42TeamBInputRect.contains(clickPos)) l42.activeField = 1;
                            else if (submitRect.contains(clickPos))
                            {
                                int cols[16]; bool actualBip = true; int ce = -1;
                                checkBipartiteBFS(l42.graph, l42.startVertex, cols, actualBip, ce);
                                int countA = 0, countB = 0;
                                for (int i = 0; i < l42.graph.vertexCount; ++i) { if (cols[i] == 0) ++countA; else if (cols[i] == 1) ++countB; }
                                int valA = -1, valB = -1;
                                const bool bipOk = (l42.bipartiteRadio == (actualBip ? 1 : 0));
                                const bool aOk = parseIntegerString(l42.teamAInput, valA) && (valA == countA);
                                const bool bOk = parseIntegerString(l42.teamBInput, valB) && (valB == countB);
                                const bool passed = (bipOk && aOk && bOk);
                                if (!passed) score.addMistake(2);
                                earnedStars = score.computeEarnedStars(passed);
                                score.recordLevelResult(7, passed, earnedStars);
                                setSub(passed ? 3 : 4);
                            }
                            else if (!l42DropdownRect.contains(clickPos))
                            {
                                l42.activeField = -1;
                                for (int v = 0; v < l42.graph.vertexCount; ++v)
                                {
                                    float dx = clickPos.x - l42.graph.vertices[v].x;
                                    float dy = clickPos.y - l42.graph.vertices[v].y;
                                    if (dx * dx + dy * dy <= 34.f * 34.f) { l42.selectedVertex = v; break; }
                                }
                            }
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
                        if (!digitsOnly || (ch >= '0' && ch <= '9')) appendCharToBuffer(buf, maxLen, ch);
                    }
                };
                if (subScreen == 1 && l41.activeField == 0) handleChar(l41.orderInput, 64, false);
                else if (subScreen == 2 && l42.activeField != -1) handleChar(l42.activeField == 0 ? l42.teamAInput : l42.teamBInput, 16, true);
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
            drawHoverHighlight(window, actM1Rect, actM1Rect.contains(mousePos), Color(230, 130, 215, 255));
            drawHoverHighlight(window, actM2Rect, actM2Rect.contains(mousePos), Color(230, 130, 215, 255));
        }
        else if (subScreen == 1)
        {
            int nodeCols[16];
            for (int i = 0; i < l41.graph.vertexCount; ++i) nodeCols[i] = l41.processed[i] ? 1 : -1;
            drawLevelGraph(window, font, l41.graph, -1, nullptr, nullptr, false, nullptr, false, -1, -1, nullptr, nullptr, nodeCols);
            drawPrescribedStatePanel(window, font, l41.statePanelText);
            drawHeatIndicator(window, font, score);

            if (l41.zeroIndegreeChoice >= 0 && l41.zeroIndegreeChoice < l41.graph.vertexCount)
            {
                Text zTxt(font, vertexLabels[l41.zeroIndegreeChoice], 19u);
                zTxt.setFillColor(Color::White);
                zTxt.setPosition({ l41DropdownRect.position.x + 14.f, l41DropdownRect.position.y + 2.f });
                window.draw(zTxt);
            }

            Text oTxt(font, l41.orderInput, 19u);
            oTxt.setFillColor(Color::White);
            oTxt.setPosition({ l41OrderInputRect.position.x + 12.f, l41OrderInputRect.position.y + 2.f });
            window.draw(oTxt);

            if (l41.activeField == 0) drawHoverHighlight(window, l41OrderInputRect, true, Color(215, 130, 235, 255));
            if (l41.cycleRadio == 1 || l41.cycleRadio == 0)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ l41.cycleRadio == 1 ? 57.f : 127.f, 561.f });
                dot.setFillColor(Color(80, 225, 145));
                window.draw(dot);
            }

            drawHoverHighlight(window, l41DropdownRect, l41DropdownRect.contains(mousePos), Color(215, 130, 235, 220));
            drawHoverHighlight(window, l41YesRadioRect, l41YesRadioRect.contains(mousePos), Color(215, 130, 235, 200));
            drawHoverHighlight(window, l41NoRadioRect, l41NoRadioRect.contains(mousePos), Color(215, 130, 235, 200));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l41RunBtnRect, l41RunBtnRect.contains(mousePos), Color(215, 130, 235, 255));
            drawHoverHighlight(window, l41StepBtnRect, l41StepBtnRect.contains(mousePos), Color(215, 130, 235, 255));
            drawHoverHighlight(window, l41CheckOrderBtnRect, l41CheckOrderBtnRect.contains(mousePos), Color(215, 130, 235, 255));
            drawHoverHighlight(window, l41CheckCycleBtnRect, l41CheckCycleBtnRect.contains(mousePos), Color(215, 130, 235, 255));
            drawHoverHighlight(window, l41IndegBtnRect, l41IndegBtnRect.contains(mousePos) || l41.showIndegrees, Color(215, 130, 235, 255));
            drawHoverHighlight(window, l41ProcessBtnRect, l41ProcessBtnRect.contains(mousePos), Color(215, 130, 235, 255));

            if (l41.dropdownOpen)
                drawDropdownMenu(window, font, l41DropdownRect, mousePos, vertexLabels, l41.graph.vertexCount, Color(28, 16, 38, 245), Color(90, 45, 115, 245), Color(205, 120, 225, 180));
        }
        else if (subScreen == 2)
        {
            bool redEdges[32] = {};
            if (l42.conflictEdge != -1) redEdges[l42.conflictEdge] = true;
            drawLevelGraph(window, font, l42.graph, l42.selectedVertex, nullptr, nullptr, false, nullptr, false, -1, -1, nullptr, redEdges, l42.teamAssign);
            drawPrescribedStatePanel(window, font, l42.statePanelText);
            drawHeatIndicator(window, font, score);

            Text startTxt(font, vertexLabels[l42.startVertex], 19u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l42DropdownRect.position.x + 14.f, l42DropdownRect.position.y + 2.f });
            window.draw(startTxt);

            if (l42.bipartiteRadio == 1 || l42.bipartiteRadio == 0)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ l42.bipartiteRadio == 1 ? 57.f : 127.f, 423.f });
                dot.setFillColor(Color(80, 225, 145));
                window.draw(dot);
            }

            Text aTxt(font, l42.teamAInput, 19u);
            aTxt.setFillColor(Color::White);
            aTxt.setPosition({ l42TeamAInputRect.position.x + 12.f, l42TeamAInputRect.position.y + 2.f });
            window.draw(aTxt);

            Text bTxt(font, l42.teamBInput, 19u);
            bTxt.setFillColor(Color::White);
            bTxt.setPosition({ l42TeamBInputRect.position.x + 12.f, l42TeamBInputRect.position.y + 2.f });
            window.draw(bTxt);

            if (l42.activeField == 0) drawHoverHighlight(window, l42TeamAInputRect, true, Color(215, 130, 235, 255));
            else if (l42.activeField == 1) drawHoverHighlight(window, l42TeamBInputRect, true, Color(215, 130, 235, 255));

            drawHoverHighlight(window, l42DropdownRect, l42DropdownRect.contains(mousePos), Color(215, 130, 235, 220));
            drawHoverHighlight(window, l42YesRadioRect, l42YesRadioRect.contains(mousePos), Color(215, 130, 235, 200));
            drawHoverHighlight(window, l42NoRadioRect, l42NoRadioRect.contains(mousePos), Color(215, 130, 235, 200));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l42RunBtnRect, l42RunBtnRect.contains(mousePos), Color(215, 130, 235, 255));
            drawHoverHighlight(window, l42StepBtnRect, l42StepBtnRect.contains(mousePos), Color(215, 130, 235, 255));
            drawHoverHighlight(window, l42TeamABtnRect, l42TeamABtnRect.contains(mousePos), Color(110, 185, 255, 255));
            drawHoverHighlight(window, l42TeamBBtnRect, l42TeamBBtnRect.contains(mousePos), Color(80, 225, 200, 255));
            drawHoverHighlight(window, l42CheckTeamBtnRect, l42CheckTeamBtnRect.contains(mousePos), Color(215, 130, 235, 255));
            drawHoverHighlight(window, l42CheckBipBtnRect, l42CheckBipBtnRect.contains(mousePos), Color(215, 130, 235, 255));

            if (l42.dropdownOpen)
                drawDropdownMenu(window, font, l42DropdownRect, mousePos, vertexLabels, l42.graph.vertexCount, Color(28, 16, 38, 245), Color(90, 45, 115, 245), Color(205, 120, 225, 180));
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
