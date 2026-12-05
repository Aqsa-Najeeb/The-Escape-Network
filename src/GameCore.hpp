#ifndef GAME_CORE_HPP
#define GAME_CORE_HPP

#include <SFML/Graphics.hpp>
#include <cstdint>

using namespace std;
using namespace sf;

static const unsigned int WINDOW_WIDTH = 1920u;
static const unsigned int WINDOW_HEIGHT = 1080u;
static const int INF_DIST = 1000000000;

static const int ACT_RET_TO_MAP = 0;
static const int ACT_RET_NEXT_ACT = 1;
static const int ACT_RET_CLOSE = 2;

static const int RESULT_NONE = 0;
static const int RESULT_PASS = 1;
static const int RESULT_FAIL = 2;

struct HeapNode
{
    int dist;
    int vertex;
    int extra;
};

class IntArray
{
private:
    int* m_data;
    int m_size;
    int m_capacity;
    void grow();

public:
    IntArray();
    IntArray(const IntArray& other);
    IntArray& operator=(const IntArray& other);
    ~IntArray();
    void clear();
    void pushBack(int val);
    bool contains(int val) const;
    int size() const;
    int& operator[](int index);
    const int& operator[](int index) const;
};

class IntQueue
{
private:
    int* m_data;
    int m_head;
    int m_tail;
    int m_count;
    int m_capacity;
    void grow();

public:
    IntQueue();
    ~IntQueue();
    void clear();
    bool empty() const;
    void push(int val);
    int pop();
    int size() const;
    int at(int i) const;
};

class IntStack
{
private:
    int* m_data;
    int m_size;
    int m_capacity;
    void grow();

public:
    IntStack();
    ~IntStack();
    void clear();
    bool empty() const;
    void push(int val);
    int pop();
    int size() const;
    int at(int i) const;
};

class MinHeap
{
private:
    HeapNode* m_data;
    int m_size;
    int m_capacity;
    void grow();
    void siftUp(int idx);
    void siftDown(int idx);

public:
    MinHeap();
    ~MinHeap();
    bool empty() const;
    void push(int dist, int vertex, int extra = -1);
    HeapNode pop();
};

class UnionFind
{
private:
    int parent[16];
    int rankArr[16];

public:
    void init(int n);
    int find(int x);
    bool unite(int a, int b);
};

struct GraphVertex
{
    int id;
    char label;
    float x;
    float y;
};

struct GraphEdge
{
    int id;
    int from;
    int to;
    int weight;
    int capacity;
    bool directed;
};

struct Graph
{
    GraphVertex* vertices;
    int vertexCount;
    int vertexCapacity;
    GraphEdge* edges;
    int edgeCount;
    int edgeCapacity;
    IntArray* adj;
    IntArray* adjEdgeIdx;

    Graph();
    ~Graph();
    void clear();
    void init(int numVertices, int maxEdges);
    void addVertex(int id, char label, float x, float y);
    void addEdge(int from, int to, int weight, int capacity, bool directed);
};

struct TraversalStep
{
    int currentVertex;
    int vertexState[16];
    int frontier[16];
    int frontierSize;
    int order[16];
    int orderSize;
    char statusText[128];
};

class StepList
{
private:
    TraversalStep* m_data;
    int m_size;
    int m_capacity;
    void grow();

public:
    StepList();
    ~StepList();
    void clear();
    int size() const;
    void pushBack(const TraversalStep& s);
    const TraversalStep& operator[](int i) const;
};

struct RouteStep
{
    int currentVertex;
    int nextVertex;
    int vertexState[16];
    int dist[16];
    int parent[16];
    int passNumber;
    bool negCycleFound;
    int negEdgeIndex;
    char statusText[128];
};

class RouteStepList
{
private:
    RouteStep* m_data;
    int m_size;
    int m_capacity;
    void grow();

public:
    RouteStepList();
    ~RouteStepList();
    void clear();
    int size() const;
    void pushBack(const RouteStep& s);
    const RouteStep& operator[](int i) const;
};

struct ScoreManager
{
    bool levelCompleted[10];
    int levelStars[10];
    bool actUnlocked[5];
    bool allUnlocked;
    int currentHeat;
    int heatCapacity;
    int currentMistakes;

    void init();
    void resetAttempt(int optimalCost, bool isRouteLevel);
    void addMistake(int penalty);
    int computeEarnedStars(bool passed) const;
    void recordLevelResult(int levelIndex, bool passed, int stars);
    void unlockAll();
    void toggleUnlockAll();
    bool isActUnlocked(int actIndex) const;
    int getTotalStars() const;
    int getCompletedCount() const;
};

char toUpperAscii(char ch);
void appendStrBuf(char* buf, int& pos, int maxLen, const char* s);
void appendCharBuf(char* buf, int& pos, int maxLen, char c);
void appendIntBuf(char* buf, int& pos, int maxLen, int val);
void appendCharToBuffer(char* buf, int maxLen, char ch);
void popCharFromBuffer(char* buf);

void buildBFSSteps(const Graph& g, int startId, IntArray& outOrder, StepList& outSteps);
void buildDFSSteps(const Graph& g, int startId, IntArray& outOrder, StepList& outSteps);
int countConnectedComponents(const Graph& g, int skipVertex = -1, int skipEdge = -1);
bool detectUndirectedCycle(const Graph& g, int& cycleU, int& cycleV);
void buildDijkstraSteps(const Graph& g, int startId, RouteStepList& outSteps);
void buildBellmanFordSteps(const Graph& g, int startId, RouteStepList& outSteps);
void sortEdgeIndicesByWeight(const Graph& g, int* order, int count);
void computePrimMST(const Graph& g, int startId, IntArray& outEdgeIds, int& outTotalWeight);
void computeKahnTopologicalSort(const Graph& g, IntArray& outOrder, bool& hasCycle);
void checkBipartiteBFS(const Graph& g, int startId, int* outColor, bool& isBipartite, int& conflictEdge);
void computeArticulationAndBridges(const Graph& g, int* disc, int* low, bool* isArticulation, bool* isBridge);
bool findAugmentingPathBFS(const Graph& g, const int residual[16][16], int source, int sink, int* parent, int& bottleneck);
int computeEdmondsKarpMaxFlow(const Graph& g, int source, int sink);

void setupLevel1_1Graph(Graph& g);
void setupLevel1_2Graph(Graph& g);
void setupLevel2_1Graph(Graph& g);
void setupLevel2_2Graph(Graph& g);
void setupLevel3_1Graph(Graph& g);
void setupLevel3_2Graph(Graph& g);
void setupLevel4_1Graph(Graph& g);
void setupLevel4_2Graph(Graph& g);
void setupLevel5_1Graph(Graph& g);
void setupLevel5_2Graph(Graph& g);
void buildRepresentationText(const Graph& g, int mode, char* outBuf, int maxLen);

bool parseIntegerString(const char* s, int& outVal);
bool checkVertexSetAnswer(const Graph& g, const bool* expectedSet, const char* input);
bool checkNeighboursAnswer(const Graph& g, int vertexId, const char* input);
bool checkOrderAnswer(const Graph& g, const IntArray& expectedOrder, const char* input);
bool checkTopologicalOrderAnswer(const Graph& g, const char* input);
bool checkEdgeSetAnswer(const Graph& g, const bool* expectedEdges, const char* input);
void reconstructPath(const int* parent, int startId, int targetId, IntArray& outPath);

void fitSpriteToWindow(Sprite& sprite, const Texture& texture);
void drawRoundedBox(RenderWindow& window, FloatRect rect, float radius, Color fill, Color outline, float thickness);
void drawHoverHighlight(RenderWindow& window, FloatRect rect, bool hovered, Color accent);
void drawPrescribedStatePanel(RenderWindow& window, const Font& font, const char* textContent);
void drawHeatIndicator(RenderWindow& window, const Font& font, const ScoreManager& score);
void drawStarsOnPassScreen(RenderWindow& window, int stars);
void drawDropdownMenu(
    RenderWindow& window,
    const Font& font,
    FloatRect anchorRect,
    Vector2f mousePos,
    const char* const* labels,
    int count,
    Color bgIdle,
    Color bgHover,
    Color borderCol);
void drawLevelGraph(
    RenderWindow& window,
    const Font& font,
    const Graph& g,
    int selectedVertex,
    const TraversalStep* step,
    const RouteStep* routeStep,
    bool showWeights,
    const IntArray* highlightPath,
    bool highlightCycle,
    int cycleU,
    int cycleV,
    const bool* greenEdges = nullptr,
    const bool* redEdges = nullptr,
    const int* nodeColors = nullptr,
    const bool* redNodes = nullptr,
    const int flowMatrix[16][16] = nullptr);

int runAct1(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen);
int runAct2(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen);
int runAct3(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen);
int runAct4(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen);
int runAct5(RenderWindow& window, const Font& font, ScoreManager& score, int initialSubScreen);
void runMap(RenderWindow& window, ScoreManager& score);

#endif
