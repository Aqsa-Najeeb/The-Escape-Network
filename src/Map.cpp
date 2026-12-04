#include <SFML/Graphics.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

using namespace std;
using namespace sf;

static const char* MAP_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\map.png";
static const char* ACT_IMAGE_PATHS[5] = {
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act1.png",
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act2.png",
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act3.png",
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act4.png",
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act5.png"
};
static const char* LEVEL_1_1_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\1_1.png";
static const char* LEVEL_1_2_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\1_2.png";
static const char* LEVEL_2_1_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\2_1.png";
static const char* LEVEL_2_2_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\2_2.png";
static const char* PASS_1_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass1.png";
static const char* FAIL_1_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail1.png";
static const char* PASS_2_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass2.png";
static const char* FAIL_2_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail2.png";
static const char* FONT_PATH =
    "C:\\Windows\\Fonts\\segoeui.ttf";

static const unsigned int WINDOW_WIDTH = 1920u;
static const unsigned int WINDOW_HEIGHT = 1080u;
static const int INF_DIST = 1000000000;

static const int SCREEN_CITY_MAP = 0;
static const int SCREEN_ACT1 = 1;
static const int SCREEN_ACT2 = 2;
static const int SCREEN_ACT3 = 3;
static const int SCREEN_ACT4 = 4;
static const int SCREEN_ACT5 = 5;
static const int SCREEN_LEVEL_1_1 = 6;
static const int SCREEN_LEVEL_1_2 = 7;
static const int SCREEN_LEVEL_2_1 = 8;
static const int SCREEN_LEVEL_2_2 = 9;
static const int SCREEN_PASS_1 = 10;
static const int SCREEN_FAIL_1 = 11;
static const int SCREEN_PASS_2 = 12;
static const int SCREEN_FAIL_2 = 13;

static const int HOTSPOT_ACT_BOX = 0;
static const int HOTSPOT_BACK_ARROW = 1;
static const int HOTSPOT_MISSION_1 = 2;
static const int HOTSPOT_MISSION_2 = 3;

static char toUpperAscii(char ch)
{
    if (ch >= 'a' && ch <= 'z')
        return static_cast<char>(ch - 'a' + 'A');
    return ch;
}

static void appendStrBuf(char* buf, int& pos, int maxLen, const char* s)
{
    while (*s != '\0' && pos + 1 < maxLen)
        buf[pos++] = *s++;
    buf[pos] = '\0';
}

static void appendCharBuf(char* buf, int& pos, int maxLen, char c)
{
    if (pos + 1 < maxLen)
        buf[pos++] = c;
    buf[pos] = '\0';
}

static void appendIntBuf(char* buf, int& pos, int maxLen, int val)
{
    if (val >= INF_DIST / 2)
    {
        appendStrBuf(buf, pos, maxLen, "INF");
        return;
    }
    if (val == 0)
    {
        appendCharBuf(buf, pos, maxLen, '0');
        return;
    }
    if (val < 0)
    {
        appendCharBuf(buf, pos, maxLen, '-');
        val = -val;
    }
    char digits[16];
    int count = 0;
    while (val > 0 && count < 16)
    {
        digits[count++] = static_cast<char>('0' + (val % 10));
        val /= 10;
    }
    for (int i = count - 1; i >= 0; --i)
        appendCharBuf(buf, pos, maxLen, digits[i]);
}

struct Hotspot
{
    FloatRect bounds;
    RectangleShape highlightBox;
    int kind;
    int targetAct;
    bool hovered;

    Hotspot()
        : bounds(),
          highlightBox(Vector2f(0.f, 0.f)),
          kind(HOTSPOT_ACT_BOX),
          targetAct(0),
          hovered(false)
    {
    }
};

class HotspotList
{
private:
    Hotspot* m_data;
    int m_size;
    int m_capacity;

    void grow()
    {
        int newCapacity = (m_capacity == 0) ? 8 : m_capacity * 2;
        Hotspot* next = new Hotspot[newCapacity];
        for (int i = 0; i < m_size; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = newCapacity;
    }

public:
    HotspotList() : m_data(nullptr), m_size(0), m_capacity(0) {}
    ~HotspotList() { delete[] m_data; }

    HotspotList(const HotspotList&) = delete;
    HotspotList& operator=(const HotspotList&) = delete;

    void clear() { m_size = 0; }

    void pushBack(const Hotspot& item)
    {
        if (m_size == m_capacity)
            grow();
        m_data[m_size++] = item;
    }

    int size() const { return m_size; }
    Hotspot& operator[](int index) { return m_data[index]; }
    const Hotspot& operator[](int index) const { return m_data[index]; }
};

class IntArray
{
private:
    int* m_data;
    int m_size;
    int m_capacity;

    void grow()
    {
        int newCapacity = (m_capacity == 0) ? 8 : m_capacity * 2;
        int* next = new int[newCapacity];
        for (int i = 0; i < m_size; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = newCapacity;
    }

public:
    IntArray() : m_data(nullptr), m_size(0), m_capacity(0) {}

    IntArray(const IntArray& other) : m_data(nullptr), m_size(0), m_capacity(0)
    {
        for (int i = 0; i < other.m_size; ++i)
            pushBack(other.m_data[i]);
    }

    IntArray& operator=(const IntArray& other)
    {
        if (this != &other)
        {
            clear();
            for (int i = 0; i < other.m_size; ++i)
                pushBack(other.m_data[i]);
        }
        return *this;
    }

    ~IntArray() { delete[] m_data; }

    void clear() { m_size = 0; }

    void pushBack(int val)
    {
        if (m_size == m_capacity)
            grow();
        m_data[m_size++] = val;
    }

    bool contains(int val) const
    {
        for (int i = 0; i < m_size; ++i)
        {
            if (m_data[i] == val)
                return true;
        }
        return false;
    }

    int size() const { return m_size; }
    int& operator[](int index) { return m_data[index]; }
    const int& operator[](int index) const { return m_data[index]; }
};

class IntQueue
{
private:
    int* m_data;
    int m_head;
    int m_tail;
    int m_count;
    int m_capacity;

    void grow()
    {
        int newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
        int* next = new int[newCap];
        for (int i = 0; i < m_count; ++i)
            next[i] = m_data[(m_head + i) % m_capacity];
        delete[] m_data;
        m_data = next;
        m_head = 0;
        m_tail = m_count;
        m_capacity = newCap;
    }

public:
    IntQueue() : m_data(nullptr), m_head(0), m_tail(0), m_count(0), m_capacity(0) {}
    ~IntQueue() { delete[] m_data; }

    void clear()
    {
        m_head = 0;
        m_tail = 0;
        m_count = 0;
    }

    bool empty() const { return m_count == 0; }

    void push(int val)
    {
        if (m_count == m_capacity)
            grow();
        m_data[m_tail] = val;
        m_tail = (m_tail + 1) % m_capacity;
        ++m_count;
    }

    int pop()
    {
        int val = m_data[m_head];
        m_head = (m_head + 1) % m_capacity;
        --m_count;
        return val;
    }

    int size() const { return m_count; }
    int at(int i) const { return m_data[(m_head + i) % m_capacity]; }
};

class IntStack
{
private:
    int* m_data;
    int m_size;
    int m_capacity;

    void grow()
    {
        int newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
        int* next = new int[newCap];
        for (int i = 0; i < m_size; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = newCap;
    }

public:
    IntStack() : m_data(nullptr), m_size(0), m_capacity(0) {}
    ~IntStack() { delete[] m_data; }

    void clear() { m_size = 0; }
    bool empty() const { return m_size == 0; }

    void push(int val)
    {
        if (m_size == m_capacity)
            grow();
        m_data[m_size++] = val;
    }

    int pop()
    {
        return m_data[--m_size];
    }

    int size() const { return m_size; }
    int at(int i) const { return m_data[i]; }
};

struct HeapNode
{
    int dist;
    int vertex;
};

class MinHeap
{
private:
    HeapNode* m_data;
    int m_size;
    int m_capacity;

    void grow()
    {
        int newCap = (m_capacity == 0) ? 32 : m_capacity * 2;
        HeapNode* next = new HeapNode[newCap];
        for (int i = 0; i < m_size; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = newCap;
    }

    void siftUp(int idx)
    {
        while (idx > 0)
        {
            int p = (idx - 1) / 2;
            if (m_data[idx].dist < m_data[p].dist ||
                (m_data[idx].dist == m_data[p].dist && m_data[idx].vertex < m_data[p].vertex))
            {
                HeapNode tmp = m_data[idx];
                m_data[idx] = m_data[p];
                m_data[p] = tmp;
                idx = p;
            }
            else
            {
                break;
            }
        }
    }

    void siftDown(int idx)
    {
        while (true)
        {
            int l = 2 * idx + 1;
            int r = 2 * idx + 2;
            int best = idx;
            if (l < m_size &&
                (m_data[l].dist < m_data[best].dist ||
                (m_data[l].dist == m_data[best].dist && m_data[l].vertex < m_data[best].vertex)))
                best = l;
            if (r < m_size &&
                (m_data[r].dist < m_data[best].dist ||
                (m_data[r].dist == m_data[best].dist && m_data[r].vertex < m_data[best].vertex)))
                best = r;
            if (best == idx)
                break;
            HeapNode tmp = m_data[idx];
            m_data[idx] = m_data[best];
            m_data[best] = tmp;
            idx = best;
        }
    }

public:
    MinHeap() : m_data(nullptr), m_size(0), m_capacity(0) {}
    ~MinHeap() { delete[] m_data; }

    bool empty() const { return m_size == 0; }

    void push(int dist, int vertex)
    {
        if (m_size == m_capacity)
            grow();
        m_data[m_size] = { dist, vertex };
        siftUp(m_size);
        ++m_size;
    }

    HeapNode pop()
    {
        HeapNode top = m_data[0];
        --m_size;
        if (m_size > 0)
        {
            m_data[0] = m_data[m_size];
            siftDown(0);
        }
        return top;
    }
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

    Graph()
        : vertices(nullptr),
          vertexCount(0),
          vertexCapacity(0),
          edges(nullptr),
          edgeCount(0),
          edgeCapacity(0),
          adj(nullptr),
          adjEdgeIdx(nullptr)
    {
    }

    ~Graph()
    {
        clear();
    }

    void clear()
    {
        delete[] vertices;
        delete[] edges;
        delete[] adj;
        delete[] adjEdgeIdx;
        vertices = nullptr;
        edges = nullptr;
        adj = nullptr;
        adjEdgeIdx = nullptr;
        vertexCount = 0;
        vertexCapacity = 0;
        edgeCount = 0;
        edgeCapacity = 0;
    }

    void init(int numVertices, int maxEdges)
    {
        clear();
        vertexCapacity = numVertices;
        edgeCapacity = maxEdges;
        vertices = new GraphVertex[vertexCapacity];
        edges = new GraphEdge[edgeCapacity];
        adj = new IntArray[vertexCapacity];
        adjEdgeIdx = new IntArray[vertexCapacity];
    }

    void addVertex(int id, char label, float x, float y)
    {
        if (vertexCount < vertexCapacity)
            vertices[vertexCount++] = { id, label, x, y };
    }

    void addEdge(int from, int to, int weight, int capacity, bool directed)
    {
        if (edgeCount < edgeCapacity)
        {
            int eid = edgeCount;
            edges[edgeCount] = { eid, from, to, weight, capacity, directed };
            ++edgeCount;
            adj[from].pushBack(to);
            adjEdgeIdx[from].pushBack(eid);
            if (!directed)
            {
                adj[to].pushBack(from);
                adjEdgeIdx[to].pushBack(eid);
            }
        }
    }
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

    void grow()
    {
        int newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
        TraversalStep* next = new TraversalStep[newCap];
        for (int i = 0; i < m_size; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = newCap;
    }

public:
    StepList() : m_data(nullptr), m_size(0), m_capacity(0) {}
    ~StepList() { delete[] m_data; }

    void clear() { m_size = 0; }
    int size() const { return m_size; }

    void pushBack(const TraversalStep& s)
    {
        if (m_size == m_capacity)
            grow();
        m_data[m_size++] = s;
    }

    const TraversalStep& operator[](int i) const { return m_data[i]; }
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

    void grow()
    {
        int newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
        RouteStep* next = new RouteStep[newCap];
        for (int i = 0; i < m_size; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = newCap;
    }

public:
    RouteStepList() : m_data(nullptr), m_size(0), m_capacity(0) {}
    ~RouteStepList() { delete[] m_data; }

    void clear() { m_size = 0; }
    int size() const { return m_size; }

    void pushBack(const RouteStep& s)
    {
        if (m_size == m_capacity)
            grow();
        m_data[m_size++] = s;
    }

    const RouteStep& operator[](int i) const { return m_data[i]; }
};

static void recordStep(
    StepList& steps,
    int currentV,
    const int* stateArr,
    int n,
    const int* frontierArr,
    int frontierCount,
    const IntArray& order,
    const char* msg)
{
    TraversalStep s{};
    s.currentVertex = currentV;
    for (int i = 0; i < n && i < 16; ++i)
        s.vertexState[i] = stateArr[i];
    s.frontierSize = (frontierCount < 16) ? frontierCount : 16;
    for (int i = 0; i < s.frontierSize; ++i)
        s.frontier[i] = frontierArr[i];
    s.orderSize = (order.size() < 16) ? order.size() : 16;
    for (int i = 0; i < s.orderSize; ++i)
        s.order[i] = order[i];
    int k = 0;
    while (msg[k] != '\0' && k < 127)
    {
        s.statusText[k] = msg[k];
        ++k;
    }
    s.statusText[k] = '\0';
    steps.pushBack(s);
}

static void buildBFSSteps(const Graph& g, int startId, IntArray& outOrder, StepList& outSteps)
{
    outOrder.clear();
    outSteps.clear();
    const int n = g.vertexCount;
    int state[16] = {};
    IntQueue q;

    state[startId] = 1;
    q.push(startId);

    int buf[16];
    for (int i = 0; i < q.size() && i < 16; ++i)
        buf[i] = q.at(i);
    recordStep(outSteps, startId, state, n, buf, q.size(), outOrder, "BFS initialized");

    while (!q.empty())
    {
        int u = q.pop();
        state[u] = 2;
        outOrder.pushBack(u);

        for (int i = 0; i < g.adj[u].size(); ++i)
        {
            int v = g.adj[u][i];
            if (state[v] == 0)
            {
                state[v] = 1;
                q.push(v);
            }
        }

        for (int i = 0; i < q.size() && i < 16; ++i)
            buf[i] = q.at(i);
        char msg[128] = "Visited ";
        msg[8] = g.vertices[u].label;
        msg[9] = '\0';
        recordStep(outSteps, u, state, n, buf, q.size(), outOrder, msg);
    }
}

static void buildDFSSteps(const Graph& g, int startId, IntArray& outOrder, StepList& outSteps)
{
    outOrder.clear();
    outSteps.clear();
    const int n = g.vertexCount;
    int state[16] = {};
    IntStack st;

    st.push(startId);
    state[startId] = 1;

    int buf[16];
    for (int i = 0; i < st.size() && i < 16; ++i)
        buf[i] = st.at(i);
    recordStep(outSteps, startId, state, n, buf, st.size(), outOrder, "DFS initialized");

    while (!st.empty())
    {
        int u = st.pop();
        if (state[u] == 2)
            continue;
        state[u] = 2;
        outOrder.pushBack(u);

        for (int i = g.adj[u].size() - 1; i >= 0; --i)
        {
            int v = g.adj[u][i];
            if (state[v] != 2)
            {
                if (state[v] == 0)
                    state[v] = 1;
                st.push(v);
            }
        }

        for (int i = 0; i < st.size() && i < 16; ++i)
            buf[i] = st.at(i);
        char msg[128] = "Visited ";
        msg[8] = g.vertices[u].label;
        msg[9] = '\0';
        recordStep(outSteps, u, state, n, buf, st.size(), outOrder, msg);
    }
}

static int countConnectedComponents(const Graph& g)
{
    bool visited[16] = {};
    int components = 0;
    IntQueue q;

    for (int s = 0; s < g.vertexCount; ++s)
    {
        if (!visited[s])
        {
            ++components;
            visited[s] = true;
            q.clear();
            q.push(s);
            while (!q.empty())
            {
                int u = q.pop();
                for (int i = 0; i < g.adj[u].size(); ++i)
                {
                    int v = g.adj[u][i];
                    if (!visited[v])
                    {
                        visited[v] = true;
                        q.push(v);
                    }
                }
            }
        }
    }
    return components;
}

static bool dfsCycleCheck(const Graph& g, int u, int parent, bool* visited, int& cycleU, int& cycleV)
{
    visited[u] = true;
    for (int i = 0; i < g.adj[u].size(); ++i)
    {
        int v = g.adj[u][i];
        if (!visited[v])
        {
            if (dfsCycleCheck(g, v, u, visited, cycleU, cycleV))
                return true;
        }
        else if (v != parent)
        {
            cycleU = u;
            cycleV = v;
            return true;
        }
    }
    return false;
}

static bool detectUndirectedCycle(const Graph& g, int& cycleU, int& cycleV)
{
    bool visited[16] = {};
    cycleU = -1;
    cycleV = -1;
    for (int i = 0; i < g.vertexCount; ++i)
    {
        if (!visited[i])
        {
            if (dfsCycleCheck(g, i, -1, visited, cycleU, cycleV))
                return true;
        }
    }
    return false;
}

static int findSmallestUnsettled(const int* dist, const int* state, int n)
{
    int best = -1;
    int bestDist = INF_DIST;
    for (int i = 0; i < n; ++i)
    {
        if (state[i] != 2 && dist[i] < bestDist)
        {
            bestDist = dist[i];
            best = i;
        }
    }
    return best;
}

static void recordRouteStep(
    RouteStepList& steps,
    int currentV,
    int nextV,
    const int* state,
    const int* dist,
    const int* parent,
    int n,
    int passNum,
    bool negCycle,
    int negEdge,
    const char* msg)
{
    RouteStep rs{};
    rs.currentVertex = currentV;
    rs.nextVertex = nextV;
    rs.passNumber = passNum;
    rs.negCycleFound = negCycle;
    rs.negEdgeIndex = negEdge;
    for (int i = 0; i < n && i < 16; ++i)
    {
        rs.vertexState[i] = state[i];
        rs.dist[i] = dist[i];
        rs.parent[i] = parent[i];
    }
    int k = 0;
    while (msg[k] != '\0' && k < 127)
    {
        rs.statusText[k] = msg[k];
        ++k;
    }
    rs.statusText[k] = '\0';
    steps.pushBack(rs);
}

static void buildDijkstraSteps(const Graph& g, int startId, RouteStepList& outSteps)
{
    outSteps.clear();
    const int n = g.vertexCount;
    int dist[16];
    int parent[16];
    int state[16];
    for (int i = 0; i < n; ++i)
    {
        dist[i] = INF_DIST;
        parent[i] = -1;
        state[i] = 0;
    }

    for (int i = 0; i < g.edgeCount; ++i)
    {
        if (g.edges[i].weight < 0)
        {
            recordRouteStep(outSteps, -1, -1, state, dist, parent, n, 0, false, -1, "Invalid: negative weight");
            return;
        }
    }

    dist[startId] = 0;
    state[startId] = 1;
    MinHeap pq;
    pq.push(0, startId);

    recordRouteStep(outSteps, startId, startId, state, dist, parent, n, 0, false, -1, "Initialized source");

    int stepNum = 0;
    while (!pq.empty())
    {
        HeapNode top = pq.pop();
        int u = top.vertex;
        if (state[u] == 2 || top.dist > dist[u])
            continue;

        state[u] = 2;
        ++stepNum;

        for (int i = 0; i < g.adj[u].size(); ++i)
        {
            int v = g.adj[u][i];
            int eid = g.adjEdgeIdx[u][i];
            int w = g.edges[eid].weight;
            if (state[v] != 2 && dist[u] + w < dist[v])
            {
                dist[v] = dist[u] + w;
                parent[v] = u;
                state[v] = 1;
                pq.push(dist[v], v);
            }
        }

        int nextV = findSmallestUnsettled(dist, state, n);
        char msg[128];
        int p = 0;
        appendStrBuf(msg, p, 128, "Settled ");
        appendCharBuf(msg, p, 128, g.vertices[u].label);
        if (nextV != -1)
        {
            appendStrBuf(msg, p, 128, ", next: ");
            appendCharBuf(msg, p, 128, g.vertices[nextV].label);
        }
        recordRouteStep(outSteps, u, nextV, state, dist, parent, n, stepNum, false, -1, msg);
    }
}

static void buildBellmanFordSteps(const Graph& g, int startId, RouteStepList& outSteps)
{
    outSteps.clear();
    const int n = g.vertexCount;
    int dist[16];
    int parent[16];
    int state[16];
    for (int i = 0; i < n; ++i)
    {
        dist[i] = INF_DIST;
        parent[i] = -1;
        state[i] = 0;
    }

    dist[startId] = 0;
    state[startId] = 1;
    recordRouteStep(outSteps, startId, -1, state, dist, parent, n, 0, false, -1, "Bellman-Ford initialized");

    for (int pass = 1; pass <= n - 1; ++pass)
    {
        bool anyRelaxed = false;
        for (int e = 0; e < g.edgeCount; ++e)
        {
            int u = g.edges[e].from;
            int v = g.edges[e].to;
            int w = g.edges[e].weight;
            if (dist[u] < INF_DIST && dist[u] + w < dist[v])
            {
                dist[v] = dist[u] + w;
                parent[v] = u;
                state[v] = 2;
                anyRelaxed = true;
            }
        }
        char msg[128];
        int p = 0;
        appendStrBuf(msg, p, 128, "Relaxation pass ");
        appendIntBuf(msg, p, 128, pass);
        appendStrBuf(msg, p, 128, anyRelaxed ? " (updated)" : " (no change)");
        recordRouteStep(outSteps, -1, -1, state, dist, parent, n, pass, false, -1, msg);
    }

    bool negCycle = false;
    int negEdge = -1;
    for (int e = 0; e < g.edgeCount; ++e)
    {
        int u = g.edges[e].from;
        int v = g.edges[e].to;
        int w = g.edges[e].weight;
        if (dist[u] < INF_DIST && dist[u] + w < dist[v])
        {
            negCycle = true;
            negEdge = e;
            break;
        }
    }
    recordRouteStep(
        outSteps,
        -1,
        -1,
        state,
        dist,
        parent,
        n,
        n,
        negCycle,
        negEdge,
        negCycle ? "Negative-weight cycle!" : "No reachable negative cycle"
    );
}

static void setupLevel1_1Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 470.f, 340.f);
    g.addVertex(1, 'B', 710.f, 270.f);
    g.addVertex(2, 'C', 970.f, 360.f);
    g.addVertex(3, 'D', 570.f, 640.f);
    g.addVertex(4, 'E', 850.f, 670.f);
    g.addVertex(5, 'F', 1150.f, 560.f);

    g.addEdge(0, 1, 1, 1, false);
    g.addEdge(0, 3, 1, 1, false);
    g.addEdge(1, 2, 1, 1, false);
    g.addEdge(1, 3, 1, 1, false);
    g.addEdge(2, 4, 1, 1, false);
    g.addEdge(2, 5, 1, 1, false);
    g.addEdge(3, 4, 1, 1, false);
    g.addEdge(4, 5, 1, 1, false);
}

static void setupLevel1_2Graph(Graph& g)
{
    g.init(7, 16);
    g.addVertex(0, 'A', 450.f, 330.f);
    g.addVertex(1, 'B', 680.f, 260.f);
    g.addVertex(2, 'C', 810.f, 470.f);
    g.addVertex(3, 'D', 530.f, 590.f);
    g.addVertex(4, 'E', 760.f, 740.f);
    g.addVertex(5, 'F', 1080.f, 340.f);
    g.addVertex(6, 'G', 1190.f, 610.f);

    g.addEdge(0, 1, 1, 1, false);
    g.addEdge(0, 3, 1, 1, false);
    g.addEdge(1, 2, 1, 1, false);
    g.addEdge(2, 3, 1, 1, false);
    g.addEdge(2, 4, 1, 1, false);
    g.addEdge(5, 6, 1, 1, false);
}

static void setupLevel2_1Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 460.f, 480.f);
    g.addVertex(1, 'B', 670.f, 300.f);
    g.addVertex(2, 'C', 710.f, 670.f);
    g.addVertex(3, 'D', 960.f, 310.f);
    g.addVertex(4, 'E', 980.f, 660.f);
    g.addVertex(5, 'F', 1220.f, 480.f);

    g.addEdge(0, 1, 2, 1, true);
    g.addEdge(0, 2, 5, 1, true);
    g.addEdge(1, 2, 1, 1, true);
    g.addEdge(1, 3, 7, 1, true);
    g.addEdge(2, 3, 2, 1, true);
    g.addEdge(2, 4, 6, 1, true);
    g.addEdge(3, 4, 1, 1, true);
    g.addEdge(3, 5, 5, 1, true);
    g.addEdge(4, 5, 2, 1, true);
}

static void setupLevel2_2Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 460.f, 480.f);
    g.addVertex(1, 'B', 690.f, 300.f);
    g.addVertex(2, 'C', 700.f, 670.f);
    g.addVertex(3, 'D', 960.f, 310.f);
    g.addVertex(4, 'E', 980.f, 660.f);
    g.addVertex(5, 'F', 1220.f, 480.f);

    g.addEdge(0, 1, 6, 1, true);
    g.addEdge(0, 2, 4, 1, true);
    g.addEdge(2, 1, -3, 1, true);
    g.addEdge(1, 3, -2, 1, true);
    g.addEdge(2, 4, 5, 1, true);
    g.addEdge(3, 4, 2, 1, true);
    g.addEdge(3, 5, 4, 1, true);
    g.addEdge(4, 5, -1, 1, true);
}

static void buildRepresentationText(const Graph& g, int mode, char* outBuf, int maxLen)
{
    int pos = 0;
    if (mode == 0)
    {
        appendStrBuf(outBuf, pos, maxLen, "ADJACENCY LIST\n\n");
        for (int i = 0; i < g.vertexCount; ++i)
        {
            appendCharBuf(outBuf, pos, maxLen, g.vertices[i].label);
            appendStrBuf(outBuf, pos, maxLen, " -> ");
            for (int j = 0; j < g.adj[i].size(); ++j)
            {
                if (j > 0)
                    appendStrBuf(outBuf, pos, maxLen, ", ");
                appendCharBuf(outBuf, pos, maxLen, g.vertices[g.adj[i][j]].label);
            }
            appendCharBuf(outBuf, pos, maxLen, '\n');
        }
    }
    else if (mode == 1)
    {
        appendStrBuf(outBuf, pos, maxLen, "ADJACENCY MATRIX\n\n  ");
        for (int i = 0; i < g.vertexCount; ++i)
        {
            appendCharBuf(outBuf, pos, maxLen, ' ');
            appendCharBuf(outBuf, pos, maxLen, g.vertices[i].label);
        }
        appendCharBuf(outBuf, pos, maxLen, '\n');
        for (int r = 0; r < g.vertexCount; ++r)
        {
            appendCharBuf(outBuf, pos, maxLen, g.vertices[r].label);
            appendCharBuf(outBuf, pos, maxLen, ' ');
            for (int c = 0; c < g.vertexCount; ++c)
            {
                appendCharBuf(outBuf, pos, maxLen, ' ');
                appendCharBuf(outBuf, pos, maxLen, g.adj[r].contains(c) ? '1' : '0');
            }
            appendCharBuf(outBuf, pos, maxLen, '\n');
        }
    }
    else if (mode == 2)
    {
        appendStrBuf(outBuf, pos, maxLen, "EDGE LIST\n\n");
        for (int i = 0; i < g.edgeCount; ++i)
        {
            appendCharBuf(outBuf, pos, maxLen, '(');
            appendCharBuf(outBuf, pos, maxLen, g.vertices[g.edges[i].from].label);
            appendStrBuf(outBuf, pos, maxLen, ", ");
            appendCharBuf(outBuf, pos, maxLen, g.vertices[g.edges[i].to].label);
            appendStrBuf(outBuf, pos, maxLen, ")\n");
        }
    }
}

static bool parseIntegerString(const char* s, int& outVal)
{
    int i = 0;
    while (s[i] == ' ')
        ++i;
    if (s[i] == '\0')
        return false;
    bool negative = false;
    if (s[i] == '-')
    {
        negative = true;
        ++i;
    }
    int val = 0;
    bool hasDigit = false;
    while (s[i] != '\0')
    {
        if (s[i] >= '0' && s[i] <= '9')
        {
            val = val * 10 + (s[i] - '0');
            hasDigit = true;
        }
        else if (s[i] != ' ')
        {
            return false;
        }
        ++i;
    }
    if (!hasDigit)
        return false;
    outVal = negative ? -val : val;
    return true;
}

static bool checkNeighboursAnswer(const Graph& g, int vertexId, const char* input)
{
    bool expected[16] = {};
    bool got[16] = {};
    for (int i = 0; i < g.adj[vertexId].size(); ++i)
        expected[g.adj[vertexId][i]] = true;

    int letterCount = 0;
    for (int i = 0; input[i] != '\0'; ++i)
    {
        char ch = toUpperAscii(input[i]);
        if (ch >= 'A' && ch <= 'Z')
        {
            int idx = -1;
            for (int v = 0; v < g.vertexCount; ++v)
            {
                if (g.vertices[v].label == ch)
                {
                    idx = v;
                    break;
                }
            }
            if (idx == -1)
                return false;
            got[idx] = true;
            ++letterCount;
        }
        else if (ch != ',' && ch != ' ')
        {
            return false;
        }
    }
    if (letterCount == 0)
        return false;

    for (int v = 0; v < g.vertexCount; ++v)
    {
        if (expected[v] != got[v])
            return false;
    }
    return true;
}

static bool checkOrderAnswer(const Graph& g, const IntArray& expectedOrder, const char* input)
{
    int parsed[16];
    int count = 0;
    for (int i = 0; input[i] != '\0'; ++i)
    {
        char ch = toUpperAscii(input[i]);
        if (ch >= 'A' && ch <= 'Z')
        {
            if (count >= 16)
                return false;
            int idx = -1;
            for (int v = 0; v < g.vertexCount; ++v)
            {
                if (g.vertices[v].label == ch)
                {
                    idx = v;
                    break;
                }
            }
            if (idx == -1)
                return false;
            parsed[count++] = idx;
        }
        else if (ch != ',' && ch != ' ' && ch != '-' && ch != '>')
        {
            return false;
        }
    }
    if (count != expectedOrder.size())
        return false;
    for (int i = 0; i < count; ++i)
    {
        if (parsed[i] != expectedOrder[i])
            return false;
    }
    return true;
}

static void reconstructPath(const int* parent, int startId, int targetId, IntArray& outPath)
{
    outPath.clear();
    int rev[16];
    int count = 0;
    int cur = targetId;
    while (cur != -1 && count < 16)
    {
        rev[count++] = cur;
        if (cur == startId)
            break;
        cur = parent[cur];
    }
    if (count == 0 || rev[count - 1] != startId)
        return;
    for (int i = count - 1; i >= 0; --i)
        outPath.pushBack(rev[i]);
}

static bool isEdgeOnPath(const IntArray& path, int u, int v)
{
    for (int i = 0; i + 1 < path.size(); ++i)
    {
        if (path[i] == u && path[i + 1] == v)
            return true;
    }
    return false;
}

static void drawThickLine(RenderWindow& window, Vector2f a, Vector2f b, float thickness, Color color)
{
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f)
        return;
    RectangleShape line(Vector2f(len, thickness));
    line.setOrigin({ 0.f, thickness * 0.5f });
    line.setPosition(a);
    line.setRotation(radians(atan2f(dy, dx)));
    line.setFillColor(color);
    window.draw(line);
}

static void drawArrowHead(RenderWindow& window, Vector2f from, Vector2f to, float radiusOffset, Color color)
{
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.f)
        return;
    const float ux = dx / len;
    const float uy = dy / len;
    Vector2f tip(to.x - ux * radiusOffset, to.y - uy * radiusOffset);
    Vector2f back(tip.x - ux * 16.f, tip.y - uy * 16.f);
    Vector2f perp(-uy * 8.f, ux * 8.f);

    ConvexShape tri;
    tri.setPointCount(3);
    tri.setPoint(0, tip);
    tri.setPoint(1, Vector2f(back.x + perp.x, back.y + perp.y));
    tri.setPoint(2, Vector2f(back.x - perp.x, back.y - perp.y));
    tri.setFillColor(color);
    window.draw(tri);
}

static Hotspot makeHotspot(float left, float top, float width, float height, int kind, int targetAct)
{
    Hotspot h;
    h.bounds = FloatRect({ left, top }, { width, height });
    h.kind = kind;
    h.targetAct = targetAct;
    h.hovered = false;
    h.highlightBox.setPosition({ left, top });
    h.highlightBox.setSize({ width, height });
    return h;
}

static Color getActAccentColor(int screen)
{
    if (screen == SCREEN_ACT1) return Color(145, 165, 255, 255);
    if (screen == SCREEN_ACT2) return Color(85, 210, 145, 255);
    if (screen == SCREEN_ACT3) return Color(175, 200, 230, 255);
    if (screen == SCREEN_ACT4) return Color(230, 130, 215, 255);
    if (screen == SCREEN_ACT5) return Color(220, 110, 105, 255);
    return Color(45, 230, 115, 255);
}

static void updateHotspotVisuals(HotspotList& hotspots, int screen, int selectedIndex)
{
    if (screen == SCREEN_CITY_MAP)
    {
        const Color idleOutline(30, 175, 85, 140);
        const Color activeOutline(55, 255, 130, 255);
        const Color idleFill(30, 175, 85, 0);
        const Color activeFill(45, 235, 115, 55);

        const Color backIdleOutline(255, 255, 255, 0);
        const Color backActiveOutline(255, 255, 255, 235);
        const Color backIdleFill(255, 255, 255, 0);
        const Color backActiveFill(255, 255, 255, 40);

        for (int i = 0; i < hotspots.size(); ++i)
        {
            const bool active = hotspots[i].hovered || (i == selectedIndex);
            if (hotspots[i].kind == HOTSPOT_BACK_ARROW)
            {
                hotspots[i].highlightBox.setOutlineColor(active ? backActiveOutline : backIdleOutline);
                hotspots[i].highlightBox.setOutlineThickness(active ? 3.f : 0.f);
                hotspots[i].highlightBox.setFillColor(active ? backActiveFill : backIdleFill);
            }
            else
            {
                hotspots[i].highlightBox.setOutlineColor(active ? activeOutline : idleOutline);
                hotspots[i].highlightBox.setOutlineThickness(active ? 5.f : 2.f);
                hotspots[i].highlightBox.setFillColor(active ? activeFill : idleFill);
            }
        }
        return;
    }

    const Color actAccent = getActAccentColor(screen);
    const Color idleOutline(actAccent.r, actAccent.g, actAccent.b, 120);
    const Color activeOutline(actAccent.r, actAccent.g, actAccent.b, 255);
    const Color idleFill(actAccent.r, actAccent.g, actAccent.b, 0);
    const Color activeFill(actAccent.r, actAccent.g, actAccent.b, 50);

    const Color backIdleOutline(255, 255, 255, 0);
    const Color backActiveOutline(255, 255, 255, 235);
    const Color backIdleFill(255, 255, 255, 0);
    const Color backActiveFill(255, 255, 255, 40);

    for (int i = 0; i < hotspots.size(); ++i)
    {
        const bool active = hotspots[i].hovered || (i == selectedIndex);
        if (hotspots[i].kind == HOTSPOT_BACK_ARROW)
        {
            hotspots[i].highlightBox.setOutlineColor(active ? backActiveOutline : backIdleOutline);
            hotspots[i].highlightBox.setOutlineThickness(active ? 3.f : 0.f);
            hotspots[i].highlightBox.setFillColor(active ? backActiveFill : backIdleFill);
        }
        else
        {
            hotspots[i].highlightBox.setOutlineColor(active ? activeOutline : idleOutline);
            hotspots[i].highlightBox.setOutlineThickness(active ? 4.f : 2.f);
            hotspots[i].highlightBox.setFillColor(active ? activeFill : idleFill);
        }
    }
}

static void populateHotspots(HotspotList& hotspots, int screen)
{
    hotspots.clear();
    if (screen == SCREEN_CITY_MAP)
    {
        hotspots.pushBack(makeHotspot(36.f, 18.f, 110.f, 92.f, HOTSPOT_BACK_ARROW, 0));
        hotspots.pushBack(makeHotspot(302.f, 98.f, 300.f, 432.f, HOTSPOT_ACT_BOX, 1));
        hotspots.pushBack(makeHotspot(166.f, 650.f, 453.f, 291.f, HOTSPOT_ACT_BOX, 2));
        hotspots.pushBack(makeHotspot(550.f, 611.f, 375.f, 258.f, HOTSPOT_ACT_BOX, 3));
        hotspots.pushBack(makeHotspot(1056.f, 616.f, 291.f, 249.f, HOTSPOT_ACT_BOX, 4));
        hotspots.pushBack(makeHotspot(966.f, 225.f, 495.f, 318.f, HOTSPOT_ACT_BOX, 5));
    }
    else if (screen >= SCREEN_ACT1 && screen <= SCREEN_ACT5)
    {
        hotspots.pushBack(makeHotspot(36.f, 18.f, 86.f, 68.f, HOTSPOT_BACK_ARROW, 0));
        hotspots.pushBack(makeHotspot(996.f, 304.f, 752.f, 122.f, HOTSPOT_MISSION_1, 0));
        hotspots.pushBack(makeHotspot(996.f, 629.f, 752.f, 125.f, HOTSPOT_MISSION_2, 0));
    }
}

static void fitSpriteToWindow(Sprite& sprite, const Texture& texture)
{
    const Vector2u texSize = texture.getSize();
    if (texSize.x > 0 && texSize.y > 0)
    {
        sprite.setScale({
            static_cast<float>(WINDOW_WIDTH) / static_cast<float>(texSize.x),
            static_cast<float>(WINDOW_HEIGHT) / static_cast<float>(texSize.y)
        });
    }
}

struct Level11State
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

struct Level12State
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
                if (i > 0)
                    appendCharBuf(statePanelText, pos, 512, ' ');
                appendCharBuf(statePanelText, pos, 512, graph.vertices[s.frontier[i]].label);
            }
            appendStrBuf(statePanelText, pos, 512, "\n\nOrder: ");
            for (int i = 0; i < s.orderSize; ++i)
            {
                if (i > 0)
                    appendStrBuf(statePanelText, pos, 512, " -> ");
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

struct Level21State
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
                if (rs.vertexState[i] == 2)
                    appendStrBuf(statePanelText, pos, 768, "Done\n");
                else if (rs.vertexState[i] == 1)
                    appendStrBuf(statePanelText, pos, 768, "Open\n");
                else
                    appendStrBuf(statePanelText, pos, 768, "Unvis\n");
            }
            if (showShortestPath)
            {
                IntArray path;
                reconstructPath(rs.parent, startVertex, graph.vertexCount - 1, path);
                appendStrBuf(statePanelText, pos, 768, "\nShortest Path:\n");
                if (path.size() == 0)
                {
                    appendStrBuf(statePanelText, pos, 768, "Unreachable");
                }
                else
                {
                    for (int i = 0; i < path.size(); ++i)
                    {
                        if (i > 0)
                            appendStrBuf(statePanelText, pos, 768, " -> ");
                        appendCharBuf(statePanelText, pos, 768, graph.vertices[path[i]].label);
                    }
                    appendStrBuf(statePanelText, pos, 768, "\nTotal Cost: ");
                    appendIntBuf(statePanelText, pos, 768, rs.dist[graph.vertexCount - 1]);
                }
            }
        }
        else
        {
            appendStrBuf(statePanelText, pos, 768, "Select start vertex and\nclick RUN or STEP.");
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

struct Level22State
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

static void appendCharToBuffer(char* buf, int maxLen, char ch)
{
    int len = static_cast<int>(strlen(buf));
    if (len + 1 < maxLen)
    {
        buf[len] = ch;
        buf[len + 1] = '\0';
    }
}

static void popCharFromBuffer(char* buf)
{
    int len = static_cast<int>(strlen(buf));
    if (len > 0)
        buf[len - 1] = '\0';
}

static void drawHoverHighlight(RenderWindow& window, FloatRect rect, bool hovered, Color accent)
{
    RectangleShape box(Vector2f(rect.size.x, rect.size.y));
    box.setPosition(rect.position);
    box.setFillColor(hovered ? Color(accent.r, accent.g, accent.b, 45) : Color(0, 0, 0, 0));
    box.setOutlineColor(hovered ? accent : Color(accent.r, accent.g, accent.b, 0));
    box.setOutlineThickness(hovered ? 3.f : 0.f);
    window.draw(box);
}

static void drawLevelGraph(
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
    int cycleV)
{
    for (int i = 0; i < g.edgeCount; ++i)
    {
        const GraphEdge& e = g.edges[i];
        Vector2f p1(g.vertices[e.from].x, g.vertices[e.from].y);
        Vector2f p2(g.vertices[e.to].x, g.vertices[e.to].y);
        Color edgeColor(125, 145, 165, 210);
        float thickness = 3.5f;

        if (selectedVertex != -1 && !e.directed && (e.from == selectedVertex || e.to == selectedVertex))
        {
            edgeColor = Color(235, 195, 65, 255);
            thickness = 5.5f;
        }
        if (highlightPath != nullptr && isEdgeOnPath(*highlightPath, e.from, e.to))
        {
            edgeColor = Color(65, 225, 130, 255);
            thickness = 6.f;
        }
        if (highlightCycle &&
            ((e.from == cycleU && e.to == cycleV) || (e.from == cycleV && e.to == cycleU)))
        {
            edgeColor = Color(235, 75, 75, 255);
            thickness = 6.f;
        }
        if (routeStep != nullptr && routeStep->negCycleFound && routeStep->negEdgeIndex == i)
        {
            edgeColor = Color(235, 75, 75, 255);
            thickness = 6.f;
        }

        drawThickLine(window, p1, p2, thickness, edgeColor);
        if (e.directed)
            drawArrowHead(window, p1, p2, 34.f, edgeColor);

        if (showWeights)
        {
            char wBuf[16];
            int p = 0;
            appendIntBuf(wBuf, p, 16, e.weight);

            Vector2f mid((p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f);
            RectangleShape badge(Vector2f(36.f, 24.f));
            badge.setOrigin({ 18.f, 12.f });
            badge.setPosition(mid);
            badge.setFillColor(Color(14, 22, 34, 225));
            badge.setOutlineColor(e.weight < 0 ? Color(230, 95, 95, 220) : Color(120, 175, 210, 200));
            badge.setOutlineThickness(1.5f);
            window.draw(badge);

            Text wt(font, wBuf, 16u);
            wt.setFillColor(e.weight < 0 ? Color(255, 140, 140) : Color(235, 245, 255));
            FloatRect tb = wt.getLocalBounds();
            wt.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
            wt.setPosition(mid);
            window.draw(wt);
        }
    }

    for (int i = 0; i < g.vertexCount; ++i)
    {
        const GraphVertex& v = g.vertices[i];
        Color fillColor(28, 42, 58, 245);
        Color outlineColor(150, 175, 195, 255);

        if (step != nullptr)
        {
            if (step->currentVertex == i)
            {
                fillColor = Color(185, 140, 30, 255);
                outlineColor = Color(255, 220, 90, 255);
            }
            else if (step->vertexState[i] == 1)
            {
                fillColor = Color(35, 95, 165, 255);
                outlineColor = Color(110, 185, 255, 255);
            }
            else if (step->vertexState[i] == 2)
            {
                fillColor = Color(28, 125, 118, 255);
                outlineColor = Color(80, 220, 200, 255);
            }
        }
        else if (routeStep != nullptr)
        {
            if (routeStep->currentVertex == i)
            {
                fillColor = Color(185, 140, 30, 255);
                outlineColor = Color(255, 220, 90, 255);
            }
            else if (routeStep->vertexState[i] == 1)
            {
                fillColor = Color(35, 95, 165, 255);
                outlineColor = Color(110, 185, 255, 255);
            }
            else if (routeStep->vertexState[i] == 2)
            {
                fillColor = Color(28, 125, 118, 255);
                outlineColor = Color(80, 220, 200, 255);
            }
        }

        if (highlightPath != nullptr && highlightPath->contains(i))
            outlineColor = Color(65, 235, 130, 255);

        if (i == selectedVertex)
            outlineColor = Color(255, 215, 70, 255);

        if (highlightCycle && (i == cycleU || i == cycleV))
            outlineColor = Color(235, 75, 75, 255);

        CircleShape node(32.f);
        node.setOrigin({ 32.f, 32.f });
        node.setPosition({ v.x, v.y });
        node.setFillColor(fillColor);
        node.setOutlineColor(outlineColor);
        node.setOutlineThickness(3.5f);
        window.draw(node);

        char lbl[2] = { v.label, '\0' };
        Text txt(font, lbl, 24u);
        txt.setFillColor(Color::White);
        FloatRect tb = txt.getLocalBounds();
        txt.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
        txt.setPosition({ v.x, v.y });
        window.draw(txt);
    }
}

static void drawPrescribedStatePanel(RenderWindow& window, const Font& font, const char* textContent)
{
    Text body(font, textContent, 20u);
    body.setFillColor(Color(225, 238, 248));
    body.setPosition({ 1462.f, 216.f });
    window.draw(body);
}

void runMap(RenderWindow& window)
{
    Font uiFont;
    if (!uiFont.openFromFile(FONT_PATH))
        return;

    Texture mapTexture;
    if (!mapTexture.loadFromFile(MAP_IMAGE_PATH))
        return;

    Texture actTextures[5];
    for (int i = 0; i < 5; ++i)
    {
        if (!actTextures[i].loadFromFile(ACT_IMAGE_PATHS[i]))
            return;
    }

    Texture level11Texture;
    if (!level11Texture.loadFromFile(LEVEL_1_1_IMAGE_PATH))
        return;

    Texture level12Texture;
    if (!level12Texture.loadFromFile(LEVEL_1_2_IMAGE_PATH))
        return;

    Texture level21Texture;
    if (!level21Texture.loadFromFile(LEVEL_2_1_IMAGE_PATH))
        return;

    Texture level22Texture;
    if (!level22Texture.loadFromFile(LEVEL_2_2_IMAGE_PATH))
        return;

    Texture pass1Texture;
    if (!pass1Texture.loadFromFile(PASS_1_IMAGE_PATH))
        return;

    Texture fail1Texture;
    if (!fail1Texture.loadFromFile(FAIL_1_IMAGE_PATH))
        return;

    Texture pass2Texture;
    if (!pass2Texture.loadFromFile(PASS_2_IMAGE_PATH))
        return;

    Texture fail2Texture;
    if (!fail2Texture.loadFromFile(FAIL_2_IMAGE_PATH))
        return;

    Sprite backgroundSprite(mapTexture);
    fitSpriteToWindow(backgroundSprite, mapTexture);

    int currentScreen = SCREEN_CITY_MAP;
    int lastLevelScreen = SCREEN_LEVEL_1_1;
    HotspotList hotspots;
    populateHotspots(hotspots, currentScreen);

    Level11State l11;
    l11.reset();
    Level12State l12;
    l12.reset();
    Level21State l21;
    l21.reset();
    Level22State l22;
    l22.reset();

    int selectedIndex = -1;
    Vector2f mousePos(0.f, 0.f);
    updateHotspotVisuals(hotspots, currentScreen, selectedIndex);

    auto switchScreen = [&](int nextScreen)
    {
        currentScreen = nextScreen;
        if (currentScreen == SCREEN_CITY_MAP)
        {
            backgroundSprite.setTexture(mapTexture, true);
            fitSpriteToWindow(backgroundSprite, mapTexture);
        }
        else if (currentScreen >= SCREEN_ACT1 && currentScreen <= SCREEN_ACT5)
        {
            const int actIdx = currentScreen - 1;
            backgroundSprite.setTexture(actTextures[actIdx], true);
            fitSpriteToWindow(backgroundSprite, actTextures[actIdx]);
        }
        else if (currentScreen == SCREEN_LEVEL_1_1)
        {
            lastLevelScreen = SCREEN_LEVEL_1_1;
            l11.reset();
            backgroundSprite.setTexture(level11Texture, true);
            fitSpriteToWindow(backgroundSprite, level11Texture);
        }
        else if (currentScreen == SCREEN_LEVEL_1_2)
        {
            lastLevelScreen = SCREEN_LEVEL_1_2;
            l12.reset();
            backgroundSprite.setTexture(level12Texture, true);
            fitSpriteToWindow(backgroundSprite, level12Texture);
        }
        else if (currentScreen == SCREEN_LEVEL_2_1)
        {
            lastLevelScreen = SCREEN_LEVEL_2_1;
            l21.reset();
            backgroundSprite.setTexture(level21Texture, true);
            fitSpriteToWindow(backgroundSprite, level21Texture);
        }
        else if (currentScreen == SCREEN_LEVEL_2_2)
        {
            lastLevelScreen = SCREEN_LEVEL_2_2;
            l22.reset();
            backgroundSprite.setTexture(level22Texture, true);
            fitSpriteToWindow(backgroundSprite, level22Texture);
        }
        else if (currentScreen == SCREEN_PASS_1)
        {
            backgroundSprite.setTexture(pass1Texture, true);
            fitSpriteToWindow(backgroundSprite, pass1Texture);
        }
        else if (currentScreen == SCREEN_FAIL_1)
        {
            backgroundSprite.setTexture(fail1Texture, true);
            fitSpriteToWindow(backgroundSprite, fail1Texture);
        }
        else if (currentScreen == SCREEN_PASS_2)
        {
            backgroundSprite.setTexture(pass2Texture, true);
            fitSpriteToWindow(backgroundSprite, pass2Texture);
        }
        else if (currentScreen == SCREEN_FAIL_2)
        {
            backgroundSprite.setTexture(fail2Texture, true);
            fitSpriteToWindow(backgroundSprite, fail2Texture);
        }

        populateHotspots(hotspots, currentScreen);
        selectedIndex = -1;
        updateHotspotVisuals(hotspots, currentScreen, selectedIndex);
    };

    const FloatRect l11DegreeRect({ 50.f, 296.f }, { 218.f, 39.f });
    const FloatRect l11NeighRect({ 50.f, 485.f }, { 218.f, 39.f });
    const FloatRect l11RadioRects[3] = {
        FloatRect({ 50.f, 675.f }, { 220.f, 28.f }),
        FloatRect({ 50.f, 715.f }, { 220.f, 28.f }),
        FloatRect({ 50.f, 753.f }, { 220.f, 28.f })
    };
    const FloatRect submitRect({ 48.f, 864.f }, { 268.f, 56.f });
    const FloatRect backToMapBottomRect({ 36.f, 970.f }, { 244.f, 90.f });
    const FloatRect resetBottomRect({ 295.f, 970.f }, { 155.f, 90.f });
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

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<Event::Closed>())
            {
                window.close();
                return;
            }
            else if (const auto* mouseMoved = event->getIf<Event::MouseMoved>())
            {
                mousePos = window.mapPixelToCoords(mouseMoved->position);
                if (currentScreen == SCREEN_CITY_MAP ||
                    (currentScreen >= SCREEN_ACT1 && currentScreen <= SCREEN_ACT5))
                {
                    selectedIndex = -1;
                    for (int i = 0; i < hotspots.size(); ++i)
                    {
                        hotspots[i].hovered = hotspots[i].bounds.contains(mousePos);
                        if (hotspots[i].hovered)
                            selectedIndex = i;
                    }
                    updateHotspotVisuals(hotspots, currentScreen, selectedIndex);
                }
            }
            else if (const auto* mousePressed = event->getIf<Event::MouseButtonPressed>())
            {
                if (mousePressed->button == Mouse::Button::Left)
                {
                    const Vector2f clickPos = window.mapPixelToCoords(mousePressed->position);
                    mousePos = clickPos;

                    if (currentScreen == SCREEN_CITY_MAP ||
                        (currentScreen >= SCREEN_ACT1 && currentScreen <= SCREEN_ACT5))
                    {
                        for (int i = 0; i < hotspots.size(); ++i)
                        {
                            if (hotspots[i].bounds.contains(clickPos))
                            {
                                if (hotspots[i].kind == HOTSPOT_ACT_BOX)
                                {
                                    switchScreen(hotspots[i].targetAct);
                                    break;
                                }
                                else if (hotspots[i].kind == HOTSPOT_BACK_ARROW)
                                {
                                    if (currentScreen == SCREEN_CITY_MAP)
                                        return;
                                    switchScreen(SCREEN_CITY_MAP);
                                    break;
                                }
                                else if (hotspots[i].kind == HOTSPOT_MISSION_1 && currentScreen == SCREEN_ACT1)
                                {
                                    switchScreen(SCREEN_LEVEL_1_1);
                                    break;
                                }
                                else if (hotspots[i].kind == HOTSPOT_MISSION_2 && currentScreen == SCREEN_ACT1)
                                {
                                    switchScreen(SCREEN_LEVEL_1_2);
                                    break;
                                }
                                else if (hotspots[i].kind == HOTSPOT_MISSION_1 && currentScreen == SCREEN_ACT2)
                                {
                                    switchScreen(SCREEN_LEVEL_2_1);
                                    break;
                                }
                                else if (hotspots[i].kind == HOTSPOT_MISSION_2 && currentScreen == SCREEN_ACT2)
                                {
                                    switchScreen(SCREEN_LEVEL_2_2);
                                    break;
                                }
                            }
                        }
                    }
                    else if (currentScreen == SCREEN_LEVEL_1_1)
                    {
                        if (backToMapBottomRect.contains(clickPos))
                            switchScreen(SCREEN_CITY_MAP);
                        else if (resetBottomRect.contains(clickPos))
                            l11.reset();
                        else if (l11ListBtnRect.contains(clickPos))
                        {
                            l11.reprMode = 0;
                            buildRepresentationText(l11.graph, 0, l11.statePanelText, 512);
                        }
                        else if (l11MatrixBtnRect.contains(clickPos))
                        {
                            l11.reprMode = 1;
                            buildRepresentationText(l11.graph, 1, l11.statePanelText, 512);
                        }
                        else if (l11EdgeListBtnRect.contains(clickPos))
                        {
                            l11.reprMode = 2;
                            buildRepresentationText(l11.graph, 2, l11.statePanelText, 512);
                        }
                        else if (l11DegreeRect.contains(clickPos))
                            l11.activeField = 0;
                        else if (l11NeighRect.contains(clickPos))
                            l11.activeField = 1;
                        else if (l11RadioRects[0].contains(clickPos))
                            l11.selectedRadio = 0;
                        else if (l11RadioRects[1].contains(clickPos))
                            l11.selectedRadio = 1;
                        else if (l11RadioRects[2].contains(clickPos))
                            l11.selectedRadio = 2;
                        else if (submitRect.contains(clickPos))
                        {
                            int degVal = -1;
                            const bool degOk = parseIntegerString(l11.degreeInput, degVal) &&
                                (degVal == l11.graph.adj[1].size());
                            const bool neighOk = checkNeighboursAnswer(l11.graph, 2, l11.neighboursInput);
                            const bool radioOk = (l11.selectedRadio == 1);
                            switchScreen((degOk && neighOk && radioOk) ? SCREEN_PASS_1 : SCREEN_FAIL_1);
                        }
                        else
                        {
                            l11.activeField = -1;
                            for (int v = 0; v < l11.graph.vertexCount; ++v)
                            {
                                const float dx = clickPos.x - l11.graph.vertices[v].x;
                                const float dy = clickPos.y - l11.graph.vertices[v].y;
                                if (dx * dx + dy * dy <= 34.f * 34.f)
                                {
                                    l11.selectedVertex = v;
                                    break;
                                }
                            }
                        }
                    }
                    else if (currentScreen == SCREEN_LEVEL_1_2)
                    {
                        bool handledDropdown = false;
                        if (l12.dropdownOpen)
                        {
                            for (int v = 0; v < l12.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect(
                                    { l12DropdownRect.position.x, l12DropdownRect.position.y + 34.f + v * 30.f },
                                    { l12DropdownRect.size.x, 30.f }
                                );
                                if (itemRect.contains(clickPos))
                                {
                                    l12.startVertex = v;
                                    l12.dropdownOpen = false;
                                    l12.rebuildSteps();
                                    handledDropdown = true;
                                    break;
                                }
                            }
                        }

                        if (!handledDropdown)
                        {
                            if (l12DropdownRect.contains(clickPos))
                                l12.dropdownOpen = !l12.dropdownOpen;
                            else
                                l12.dropdownOpen = false;

                            if (backToMapBottomRect.contains(clickPos))
                                switchScreen(SCREEN_CITY_MAP);
                            else if (resetBottomRect.contains(clickPos))
                                l12.reset();
                            else if (l12BfsBtnRect.contains(clickPos))
                            {
                                l12.algoMode = 0;
                                l12.rebuildSteps();
                            }
                            else if (l12DfsBtnRect.contains(clickPos))
                            {
                                l12.algoMode = 1;
                                l12.rebuildSteps();
                            }
                            else if (l12RunBtnRect.contains(clickPos))
                            {
                                if (l12.steps.size() > 0)
                                    l12.currentStep = l12.steps.size() - 1;
                                l12.updateStatePanel();
                            }
                            else if (l12StepBtnRect.contains(clickPos))
                            {
                                if (l12.currentStep + 1 < l12.steps.size())
                                    ++l12.currentStep;
                                l12.updateStatePanel();
                            }
                            else if (l12CycleBtnRect.contains(clickPos))
                            {
                                l12.hasCycleResult = true;
                                l12.cycleFound = detectUndirectedCycle(l12.graph, l12.cycleU, l12.cycleV);
                                l12.updateStatePanel();
                            }
                            else if (l12BfsInputRect.contains(clickPos))
                                l12.activeField = 0;
                            else if (l12DfsInputRect.contains(clickPos))
                                l12.activeField = 1;
                            else if (l12CompInputRect.contains(clickPos))
                                l12.activeField = 2;
                            else if (l12YesRadioRect.contains(clickPos))
                                l12.cycleRadio = 1;
                            else if (l12NoRadioRect.contains(clickPos))
                                l12.cycleRadio = 0;
                            else if (submitRect.contains(clickPos))
                            {
                                IntArray expectedBfs;
                                StepList tmpSteps;
                                buildBFSSteps(l12.graph, l12.startVertex, expectedBfs, tmpSteps);
                                IntArray expectedDfs;
                                buildDFSSteps(l12.graph, l12.startVertex, expectedDfs, tmpSteps);

                                const bool bfsOk = checkOrderAnswer(l12.graph, expectedBfs, l12.bfsInput);
                                const bool dfsOk = checkOrderAnswer(l12.graph, expectedDfs, l12.dfsInput);

                                int compVal = -1;
                                const int expectedComp = countConnectedComponents(l12.graph);
                                const bool compOk = parseIntegerString(l12.compInput, compVal) && (compVal == expectedComp);

                                int cu = -1;
                                int cv = -1;
                                const bool actualCycle = detectUndirectedCycle(l12.graph, cu, cv);
                                const bool cycleOk = (l12.cycleRadio == (actualCycle ? 1 : 0));

                                switchScreen((bfsOk && dfsOk && compOk && cycleOk) ? SCREEN_PASS_1 : SCREEN_FAIL_1);
                            }
                            else if (!l12DropdownRect.contains(clickPos))
                            {
                                l12.activeField = -1;
                            }
                        }
                    }
                    else if (currentScreen == SCREEN_LEVEL_2_1)
                    {
                        bool handledDropdown = false;
                        if (l21.startDropdownOpen)
                        {
                            for (int v = 0; v < l21.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect(
                                    { l2StartDropdownRect.position.x, l2StartDropdownRect.position.y + 30.f + v * 28.f },
                                    { l2StartDropdownRect.size.x, 28.f }
                                );
                                if (itemRect.contains(clickPos))
                                {
                                    l21.startVertex = v;
                                    l21.startDropdownOpen = false;
                                    l21.rebuildSteps();
                                    handledDropdown = true;
                                    break;
                                }
                            }
                        }
                        if (!handledDropdown && l21.nextDropdownOpen)
                        {
                            for (int v = 0; v < l21.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect(
                                    { l21NextDropdownRect.position.x, l21NextDropdownRect.position.y + 30.f + v * 28.f },
                                    { l21NextDropdownRect.size.x, 28.f }
                                );
                                if (itemRect.contains(clickPos))
                                {
                                    l21.nextVertexChoice = v;
                                    l21.nextDropdownOpen = false;
                                    handledDropdown = true;
                                    break;
                                }
                            }
                        }

                        if (!handledDropdown)
                        {
                            if (l2StartDropdownRect.contains(clickPos))
                            {
                                l21.startDropdownOpen = !l21.startDropdownOpen;
                                l21.nextDropdownOpen = false;
                            }
                            else if (l21NextDropdownRect.contains(clickPos))
                            {
                                l21.nextDropdownOpen = !l21.nextDropdownOpen;
                                l21.startDropdownOpen = false;
                            }
                            else
                            {
                                l21.startDropdownOpen = false;
                                l21.nextDropdownOpen = false;
                            }

                            if (backToMapBottomRect.contains(clickPos))
                                switchScreen(SCREEN_CITY_MAP);
                            else if (resetBottomRect.contains(clickPos))
                                l21.reset();
                            else if (l21RunBtnRect.contains(clickPos))
                            {
                                if (l21.steps.size() > 0)
                                    l21.currentStep = l21.steps.size() - 1;
                                l21.updateStatePanel();
                            }
                            else if (l21StepBtnRect.contains(clickPos))
                            {
                                if (l21.currentStep + 1 < l21.steps.size())
                                    ++l21.currentStep;
                                l21.updateStatePanel();
                            }
                            else if (l21ShowPathBtnRect.contains(clickPos))
                            {
                                if (l21.steps.size() > 0)
                                    l21.currentStep = l21.steps.size() - 1;
                                l21.showShortestPath = true;
                                l21.updateStatePanel();
                            }
                            else if (l2DistInputRect.contains(clickPos))
                                l21.activeField = 0;
                            else if (l21PathInputRect.contains(clickPos))
                                l21.activeField = 1;
                            else if (submitRect.contains(clickPos))
                            {
                                const RouteStep& finalStep = l21.steps[l21.steps.size() - 1];
                                const int targetV = l21.graph.vertexCount - 1;
                                int distVal = -1;
                                const bool distOk = parseIntegerString(l21.distInput, distVal) &&
                                    (distVal == finalStep.dist[targetV]);

                                IntArray expectedPath;
                                reconstructPath(finalStep.parent, l21.startVertex, targetV, expectedPath);
                                const bool pathOk = checkOrderAnswer(l21.graph, expectedPath, l21.pathInput);

                                const int expectedNext = (l21.currentStep >= 0 && l21.currentStep < l21.steps.size() &&
                                    l21.steps[l21.currentStep].nextVertex != -1)
                                    ? l21.steps[l21.currentStep].nextVertex
                                    : l21.startVertex;
                                const bool nextOk = (l21.nextVertexChoice == expectedNext);

                                switchScreen((distOk && pathOk && nextOk) ? SCREEN_PASS_2 : SCREEN_FAIL_2);
                            }
                            else if (!l2StartDropdownRect.contains(clickPos) && !l21NextDropdownRect.contains(clickPos))
                            {
                                l21.activeField = -1;
                            }
                        }
                    }
                    else if (currentScreen == SCREEN_LEVEL_2_2)
                    {
                        bool handledDropdown = false;
                        if (l22.startDropdownOpen)
                        {
                            for (int v = 0; v < l22.graph.vertexCount; ++v)
                            {
                                FloatRect itemRect(
                                    { l2StartDropdownRect.position.x, l2StartDropdownRect.position.y + 30.f + v * 28.f },
                                    { l2StartDropdownRect.size.x, 28.f }
                                );
                                if (itemRect.contains(clickPos))
                                {
                                    l22.startVertex = v;
                                    l22.startDropdownOpen = false;
                                    l22.rebuildSteps();
                                    handledDropdown = true;
                                    break;
                                }
                            }
                        }
                        if (!handledDropdown && l22.passesDropdownOpen)
                        {
                            for (int p = 1; p <= l22.graph.vertexCount; ++p)
                            {
                                FloatRect itemRect(
                                    { l22PassesDropdownRect.position.x, l22PassesDropdownRect.position.y + 30.f + (p - 1) * 28.f },
                                    { l22PassesDropdownRect.size.x, 28.f }
                                );
                                if (itemRect.contains(clickPos))
                                {
                                    l22.passesChoice = p;
                                    l22.passesDropdownOpen = false;
                                    handledDropdown = true;
                                    break;
                                }
                            }
                        }

                        if (!handledDropdown)
                        {
                            if (l2StartDropdownRect.contains(clickPos))
                            {
                                l22.startDropdownOpen = !l22.startDropdownOpen;
                                l22.passesDropdownOpen = false;
                            }
                            else if (l22PassesDropdownRect.contains(clickPos))
                            {
                                l22.passesDropdownOpen = !l22.passesDropdownOpen;
                                l22.startDropdownOpen = false;
                            }
                            else
                            {
                                l22.startDropdownOpen = false;
                                l22.passesDropdownOpen = false;
                            }

                            if (backToMapBottomRect.contains(clickPos))
                                switchScreen(SCREEN_CITY_MAP);
                            else if (resetBottomRect.contains(clickPos))
                                l22.reset();
                            else if (l22RunBtnRect.contains(clickPos))
                            {
                                if (l22.steps.size() > 0)
                                    l22.currentStep = l22.steps.size() - 1;
                                l22.updateStatePanel();
                            }
                            else if (l22StartBtnRect.contains(clickPos))
                            {
                                l22.currentStep = 0;
                                l22.updateStatePanel();
                            }
                            else if (l22NextBtnRect.contains(clickPos))
                            {
                                if (l22.currentStep + 1 < l22.steps.size() - 1)
                                    ++l22.currentStep;
                                else if (l22.steps.size() >= 2 && l22.currentStep < 0)
                                    l22.currentStep = 1;
                                l22.updateStatePanel();
                            }
                            else if (l22CheckCycleBtnRect.contains(clickPos))
                            {
                                if (l22.steps.size() > 0)
                                    l22.currentStep = l22.steps.size() - 1;
                                l22.updateStatePanel();
                            }
                            else if (l2DistInputRect.contains(clickPos))
                                l22.activeField = 0;
                            else if (l22YesRadioRect.contains(clickPos))
                                l22.cycleRadio = 1;
                            else if (l22NoRadioRect.contains(clickPos))
                                l22.cycleRadio = 0;
                            else if (submitRect.contains(clickPos))
                            {
                                const RouteStep& finalStep = l22.steps[l22.steps.size() - 1];
                                const int targetV = l22.graph.vertexCount - 1;
                                int distVal = 0;
                                const bool distOk = parseIntegerString(l22.distInput, distVal) &&
                                    (distVal == finalStep.dist[targetV]);
                                const bool cycleOk = (l22.cycleRadio == (finalStep.negCycleFound ? 1 : 0));
                                const bool passesOk = (l22.passesChoice == l22.graph.vertexCount - 1);

                                switchScreen((distOk && cycleOk && passesOk) ? SCREEN_PASS_2 : SCREEN_FAIL_2);
                            }
                            else if (!l2StartDropdownRect.contains(clickPos) && !l22PassesDropdownRect.contains(clickPos))
                            {
                                l22.activeField = -1;
                            }
                        }
                    }
                    else if (currentScreen == SCREEN_PASS_1 || currentScreen == SCREEN_PASS_2)
                    {
                        if (passBackRect.contains(clickPos))
                            switchScreen(SCREEN_CITY_MAP);
                        else if (passReplayRect.contains(clickPos))
                            switchScreen(lastLevelScreen);
                        else if (passNextRect.contains(clickPos))
                        {
                            if (lastLevelScreen == SCREEN_LEVEL_1_1)
                                switchScreen(SCREEN_LEVEL_1_2);
                            else if (lastLevelScreen == SCREEN_LEVEL_1_2)
                                switchScreen(SCREEN_ACT2);
                            else if (lastLevelScreen == SCREEN_LEVEL_2_1)
                                switchScreen(SCREEN_LEVEL_2_2);
                            else
                                switchScreen(SCREEN_ACT3);
                        }
                    }
                    else if (currentScreen == SCREEN_FAIL_1 || currentScreen == SCREEN_FAIL_2)
                    {
                        if (failBackRect.contains(clickPos))
                            switchScreen(SCREEN_CITY_MAP);
                        else if (failTryAgainRect.contains(clickPos))
                            switchScreen(lastLevelScreen);
                    }
                }
            }
            else if (const auto* textEntered = event->getIf<Event::TextEntered>())
            {
                const uint32_t uc = textEntered->unicode;
                if (currentScreen == SCREEN_LEVEL_1_1 && l11.activeField != -1)
                {
                    if (uc == 8)
                    {
                        if (l11.activeField == 0)
                            popCharFromBuffer(l11.degreeInput);
                        else
                            popCharFromBuffer(l11.neighboursInput);
                    }
                    else if (uc >= 32 && uc < 127)
                    {
                        char ch = static_cast<char>(uc);
                        if (l11.activeField == 0 && ch >= '0' && ch <= '9')
                            appendCharToBuffer(l11.degreeInput, 16, ch);
                        else if (l11.activeField == 1)
                            appendCharToBuffer(l11.neighboursInput, 32, ch);
                    }
                }
                else if (currentScreen == SCREEN_LEVEL_1_2 && l12.activeField != -1)
                {
                    if (uc == 8)
                    {
                        if (l12.activeField == 0)
                            popCharFromBuffer(l12.bfsInput);
                        else if (l12.activeField == 1)
                            popCharFromBuffer(l12.dfsInput);
                        else if (l12.activeField == 2)
                            popCharFromBuffer(l12.compInput);
                    }
                    else if (uc >= 32 && uc < 127)
                    {
                        char ch = static_cast<char>(uc);
                        if (l12.activeField == 0)
                            appendCharToBuffer(l12.bfsInput, 64, ch);
                        else if (l12.activeField == 1)
                            appendCharToBuffer(l12.dfsInput, 64, ch);
                        else if (l12.activeField == 2 && ch >= '0' && ch <= '9')
                            appendCharToBuffer(l12.compInput, 16, ch);
                    }
                }
                else if (currentScreen == SCREEN_LEVEL_2_1 && l21.activeField != -1)
                {
                    if (uc == 8)
                    {
                        if (l21.activeField == 0)
                            popCharFromBuffer(l21.distInput);
                        else
                            popCharFromBuffer(l21.pathInput);
                    }
                    else if (uc >= 32 && uc < 127)
                    {
                        char ch = static_cast<char>(uc);
                        if (l21.activeField == 0 && ch >= '0' && ch <= '9')
                            appendCharToBuffer(l21.distInput, 16, ch);
                        else if (l21.activeField == 1)
                            appendCharToBuffer(l21.pathInput, 64, ch);
                    }
                }
                else if (currentScreen == SCREEN_LEVEL_2_2 && l22.activeField == 0)
                {
                    if (uc == 8)
                    {
                        popCharFromBuffer(l22.distInput);
                    }
                    else if (uc >= 32 && uc < 127)
                    {
                        char ch = static_cast<char>(uc);
                        if ((ch >= '0' && ch <= '9') || (ch == '-' && l22.distInput[0] == '\0'))
                            appendCharToBuffer(l22.distInput, 16, ch);
                    }
                }
            }
            else if (const auto* keyPressed = event->getIf<Event::KeyPressed>())
            {
                if (keyPressed->code == Keyboard::Key::Escape)
                {
                    if (currentScreen == SCREEN_CITY_MAP)
                        return;
                    else if (currentScreen >= SCREEN_ACT1 && currentScreen <= SCREEN_ACT5)
                        switchScreen(SCREEN_CITY_MAP);
                    else if (currentScreen == SCREEN_LEVEL_1_1 || currentScreen == SCREEN_LEVEL_1_2)
                        switchScreen(SCREEN_ACT1);
                    else if (currentScreen == SCREEN_LEVEL_2_1 || currentScreen == SCREEN_LEVEL_2_2)
                        switchScreen(SCREEN_ACT2);
                    else
                        switchScreen(SCREEN_CITY_MAP);
                }
            }
        }

        window.clear();
        window.draw(backgroundSprite);

        if (currentScreen == SCREEN_CITY_MAP ||
            (currentScreen >= SCREEN_ACT1 && currentScreen <= SCREEN_ACT5))
        {
            for (int i = 0; i < hotspots.size(); ++i)
                window.draw(hotspots[i].highlightBox);
        }
        else if (currentScreen == SCREEN_LEVEL_1_1)
        {
            drawLevelGraph(window, uiFont, l11.graph, l11.selectedVertex, nullptr, nullptr, false, nullptr, false, -1, -1);
            drawPrescribedStatePanel(window, uiFont, l11.statePanelText);

            Text degTxt(uiFont, l11.degreeInput, 20u);
            degTxt.setFillColor(Color::White);
            degTxt.setPosition({ l11DegreeRect.position.x + 12.f, l11DegreeRect.position.y + 6.f });
            window.draw(degTxt);

            Text neighTxt(uiFont, l11.neighboursInput, 20u);
            neighTxt.setFillColor(Color::White);
            neighTxt.setPosition({ l11NeighRect.position.x + 12.f, l11NeighRect.position.y + 6.f });
            window.draw(neighTxt);

            if (l11.activeField == 0)
                drawHoverHighlight(window, l11DegreeRect, true, Color(90, 200, 235, 255));
            else if (l11.activeField == 1)
                drawHoverHighlight(window, l11NeighRect, true, Color(90, 200, 235, 255));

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
        else if (currentScreen == SCREEN_LEVEL_1_2)
        {
            const TraversalStep* activeStep =
                (l12.currentStep >= 0 && l12.currentStep < l12.steps.size())
                    ? &l12.steps[l12.currentStep]
                    : nullptr;
            drawLevelGraph(
                window,
                uiFont,
                l12.graph,
                l12.startVertex,
                activeStep,
                nullptr,
                false,
                nullptr,
                l12.hasCycleResult && l12.cycleFound,
                l12.cycleU,
                l12.cycleV
            );
            drawPrescribedStatePanel(window, uiFont, l12.statePanelText);

            char startLbl[2] = { l12.graph.vertices[l12.startVertex].label, '\0' };
            Text startTxt(uiFont, startLbl, 20u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l12DropdownRect.position.x + 14.f, l12DropdownRect.position.y + 4.f });
            window.draw(startTxt);

            Text bfsTxt(uiFont, l12.bfsInput, 19u);
            bfsTxt.setFillColor(Color::White);
            bfsTxt.setPosition({ l12BfsInputRect.position.x + 12.f, l12BfsInputRect.position.y + 4.f });
            window.draw(bfsTxt);

            Text dfsTxt(uiFont, l12.dfsInput, 19u);
            dfsTxt.setFillColor(Color::White);
            dfsTxt.setPosition({ l12DfsInputRect.position.x + 12.f, l12DfsInputRect.position.y + 4.f });
            window.draw(dfsTxt);

            Text compTxt(uiFont, l12.compInput, 19u);
            compTxt.setFillColor(Color::White);
            compTxt.setPosition({ l12CompInputRect.position.x + 12.f, l12CompInputRect.position.y + 4.f });
            window.draw(compTxt);

            if (l12.activeField == 0)
                drawHoverHighlight(window, l12BfsInputRect, true, Color(90, 200, 235, 255));
            else if (l12.activeField == 1)
                drawHoverHighlight(window, l12DfsInputRect, true, Color(90, 200, 235, 255));
            else if (l12.activeField == 2)
                drawHoverHighlight(window, l12CompInputRect, true, Color(90, 200, 235, 255));

            if (l12.cycleRadio == 1)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ 60.f, 785.f });
                dot.setFillColor(Color(80, 225, 145));
                window.draw(dot);
            }
            else if (l12.cycleRadio == 0)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ 140.f, 785.f });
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
            {
                for (int v = 0; v < l12.graph.vertexCount; ++v)
                {
                    FloatRect itemRect(
                        { l12DropdownRect.position.x, l12DropdownRect.position.y + 34.f + v * 30.f },
                        { l12DropdownRect.size.x, 30.f }
                    );
                    RectangleShape row(itemRect.size);
                    row.setPosition(itemRect.position);
                    row.setFillColor(itemRect.contains(mousePos) ? Color(40, 80, 110, 245) : Color(18, 28, 42, 245));
                    row.setOutlineColor(Color(90, 160, 200, 180));
                    row.setOutlineThickness(1.f);
                    window.draw(row);

                    char optLbl[2] = { l12.graph.vertices[v].label, '\0' };
                    Text optTxt(uiFont, optLbl, 18u);
                    optTxt.setFillColor(Color::White);
                    optTxt.setPosition({ itemRect.position.x + 14.f, itemRect.position.y + 3.f });
                    window.draw(optTxt);
                }
            }
        }
        else if (currentScreen == SCREEN_LEVEL_2_1)
        {
            const RouteStep* activeStep =
                (l21.currentStep >= 0 && l21.currentStep < l21.steps.size())
                    ? &l21.steps[l21.currentStep]
                    : nullptr;
            IntArray shortestPath;
            if (l21.showShortestPath && activeStep != nullptr)
                reconstructPath(activeStep->parent, l21.startVertex, l21.graph.vertexCount - 1, shortestPath);

            drawLevelGraph(
                window,
                uiFont,
                l21.graph,
                l21.startVertex,
                nullptr,
                activeStep,
                true,
                l21.showShortestPath ? &shortestPath : nullptr,
                false,
                -1,
                -1
            );
            drawPrescribedStatePanel(window, uiFont, l21.statePanelText);

            char startLbl[2] = { l21.graph.vertices[l21.startVertex].label, '\0' };
            Text startTxt(uiFont, startLbl, 19u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l2StartDropdownRect.position.x + 14.f, l2StartDropdownRect.position.y + 2.f });
            window.draw(startTxt);

            Text distTxt(uiFont, l21.distInput, 19u);
            distTxt.setFillColor(Color::White);
            distTxt.setPosition({ l2DistInputRect.position.x + 12.f, l2DistInputRect.position.y + 2.f });
            window.draw(distTxt);

            Text pathTxt(uiFont, l21.pathInput, 19u);
            pathTxt.setFillColor(Color::White);
            pathTxt.setPosition({ l21PathInputRect.position.x + 12.f, l21PathInputRect.position.y + 2.f });
            window.draw(pathTxt);

            if (l21.nextVertexChoice >= 0 && l21.nextVertexChoice < l21.graph.vertexCount)
            {
                char nextLbl[2] = { l21.graph.vertices[l21.nextVertexChoice].label, '\0' };
                Text nextTxt(uiFont, nextLbl, 19u);
                nextTxt.setFillColor(Color::White);
                nextTxt.setPosition({ l21NextDropdownRect.position.x + 14.f, l21NextDropdownRect.position.y + 2.f });
                window.draw(nextTxt);
            }

            if (l21.activeField == 0)
                drawHoverHighlight(window, l2DistInputRect, true, Color(230, 175, 95, 255));
            else if (l21.activeField == 1)
                drawHoverHighlight(window, l21PathInputRect, true, Color(230, 175, 95, 255));

            drawHoverHighlight(window, l2StartDropdownRect, l2StartDropdownRect.contains(mousePos), Color(230, 175, 95, 220));
            drawHoverHighlight(window, l21NextDropdownRect, l21NextDropdownRect.contains(mousePos), Color(230, 175, 95, 220));
            drawHoverHighlight(window, submitRect, submitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l21RunBtnRect, l21RunBtnRect.contains(mousePos), Color(230, 175, 95, 255));
            drawHoverHighlight(window, l21StepBtnRect, l21StepBtnRect.contains(mousePos), Color(230, 175, 95, 255));
            drawHoverHighlight(window, l21ShowPathBtnRect, l21ShowPathBtnRect.contains(mousePos) || l21.showShortestPath, Color(230, 175, 95, 255));

            if (l21.startDropdownOpen)
            {
                for (int v = 0; v < l21.graph.vertexCount; ++v)
                {
                    FloatRect itemRect(
                        { l2StartDropdownRect.position.x, l2StartDropdownRect.position.y + 30.f + v * 28.f },
                        { l2StartDropdownRect.size.x, 28.f }
                    );
                    RectangleShape row(itemRect.size);
                    row.setPosition(itemRect.position);
                    row.setFillColor(itemRect.contains(mousePos) ? Color(95, 70, 40, 245) : Color(25, 22, 18, 245));
                    row.setOutlineColor(Color(210, 155, 85, 180));
                    row.setOutlineThickness(1.f);
                    window.draw(row);

                    char optLbl[2] = { l21.graph.vertices[v].label, '\0' };
                    Text optTxt(uiFont, optLbl, 18u);
                    optTxt.setFillColor(Color::White);
                    optTxt.setPosition({ itemRect.position.x + 14.f, itemRect.position.y + 2.f });
                    window.draw(optTxt);
                }
            }
            if (l21.nextDropdownOpen)
            {
                for (int v = 0; v < l21.graph.vertexCount; ++v)
                {
                    FloatRect itemRect(
                        { l21NextDropdownRect.position.x, l21NextDropdownRect.position.y + 30.f + v * 28.f },
                        { l21NextDropdownRect.size.x, 28.f }
                    );
                    RectangleShape row(itemRect.size);
                    row.setPosition(itemRect.position);
                    row.setFillColor(itemRect.contains(mousePos) ? Color(95, 70, 40, 245) : Color(25, 22, 18, 245));
                    row.setOutlineColor(Color(210, 155, 85, 180));
                    row.setOutlineThickness(1.f);
                    window.draw(row);

                    char optLbl[2] = { l21.graph.vertices[v].label, '\0' };
                    Text optTxt(uiFont, optLbl, 18u);
                    optTxt.setFillColor(Color::White);
                    optTxt.setPosition({ itemRect.position.x + 14.f, itemRect.position.y + 2.f });
                    window.draw(optTxt);
                }
            }
        }
        else if (currentScreen == SCREEN_LEVEL_2_2)
        {
            const RouteStep* activeStep =
                (l22.currentStep >= 0 && l22.currentStep < l22.steps.size())
                    ? &l22.steps[l22.currentStep]
                    : nullptr;
            drawLevelGraph(
                window,
                uiFont,
                l22.graph,
                l22.startVertex,
                nullptr,
                activeStep,
                true,
                nullptr,
                false,
                -1,
                -1
            );
            drawPrescribedStatePanel(window, uiFont, l22.statePanelText);

            char startLbl[2] = { l22.graph.vertices[l22.startVertex].label, '\0' };
            Text startTxt(uiFont, startLbl, 19u);
            startTxt.setFillColor(Color::White);
            startTxt.setPosition({ l2StartDropdownRect.position.x + 14.f, l2StartDropdownRect.position.y + 2.f });
            window.draw(startTxt);

            Text distTxt(uiFont, l22.distInput, 19u);
            distTxt.setFillColor(Color::White);
            distTxt.setPosition({ l2DistInputRect.position.x + 12.f, l2DistInputRect.position.y + 2.f });
            window.draw(distTxt);

            if (l22.passesChoice > 0)
            {
                char passBuf[8];
                int p = 0;
                appendIntBuf(passBuf, p, 8, l22.passesChoice);
                Text passTxt(uiFont, passBuf, 19u);
                passTxt.setFillColor(Color::White);
                passTxt.setPosition({ l22PassesDropdownRect.position.x + 14.f, l22PassesDropdownRect.position.y + 2.f });
                window.draw(passTxt);
            }

            if (l22.activeField == 0)
                drawHoverHighlight(window, l2DistInputRect, true, Color(230, 175, 95, 255));

            if (l22.cycleRadio == 1)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ 60.f, 587.f });
                dot.setFillColor(Color(80, 225, 145));
                window.draw(dot);
            }
            else if (l22.cycleRadio == 0)
            {
                CircleShape dot(5.f);
                dot.setOrigin({ 5.f, 5.f });
                dot.setPosition({ 143.f, 587.f });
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
            {
                for (int v = 0; v < l22.graph.vertexCount; ++v)
                {
                    FloatRect itemRect(
                        { l2StartDropdownRect.position.x, l2StartDropdownRect.position.y + 30.f + v * 28.f },
                        { l2StartDropdownRect.size.x, 28.f }
                    );
                    RectangleShape row(itemRect.size);
                    row.setPosition(itemRect.position);
                    row.setFillColor(itemRect.contains(mousePos) ? Color(95, 70, 40, 245) : Color(25, 22, 18, 245));
                    row.setOutlineColor(Color(210, 155, 85, 180));
                    row.setOutlineThickness(1.f);
                    window.draw(row);

                    char optLbl[2] = { l22.graph.vertices[v].label, '\0' };
                    Text optTxt(uiFont, optLbl, 18u);
                    optTxt.setFillColor(Color::White);
                    optTxt.setPosition({ itemRect.position.x + 14.f, itemRect.position.y + 2.f });
                    window.draw(optTxt);
                }
            }
            if (l22.passesDropdownOpen)
            {
                for (int p = 1; p <= l22.graph.vertexCount; ++p)
                {
                    FloatRect itemRect(
                        { l22PassesDropdownRect.position.x, l22PassesDropdownRect.position.y + 30.f + (p - 1) * 28.f },
                        { l22PassesDropdownRect.size.x, 28.f }
                    );
                    RectangleShape row(itemRect.size);
                    row.setPosition(itemRect.position);
                    row.setFillColor(itemRect.contains(mousePos) ? Color(95, 70, 40, 245) : Color(25, 22, 18, 245));
                    row.setOutlineColor(Color(210, 155, 85, 180));
                    row.setOutlineThickness(1.f);
                    window.draw(row);

                    char passBuf[8];
                    int pos = 0;
                    appendIntBuf(passBuf, pos, 8, p);
                    Text optTxt(uiFont, passBuf, 18u);
                    optTxt.setFillColor(Color::White);
                    optTxt.setPosition({ itemRect.position.x + 14.f, itemRect.position.y + 2.f });
                    window.draw(optTxt);
                }
            }
        }
        else if (currentScreen == SCREEN_PASS_1 || currentScreen == SCREEN_PASS_2)
        {
            drawHoverHighlight(window, passBackRect, passBackRect.contains(mousePos), Color(130, 235, 170, 255));
            drawHoverHighlight(window, passReplayRect, passReplayRect.contains(mousePos), Color(130, 235, 170, 255));
            drawHoverHighlight(window, passNextRect, passNextRect.contains(mousePos), Color(130, 235, 170, 255));
        }
        else if (currentScreen == SCREEN_FAIL_1 || currentScreen == SCREEN_FAIL_2)
        {
            drawHoverHighlight(window, failBackRect, failBackRect.contains(mousePos), Color(235, 105, 105, 255));
            drawHoverHighlight(window, failTryAgainRect, failTryAgainRect.contains(mousePos), Color(235, 105, 105, 255));
        }

        window.display();
    }
}
