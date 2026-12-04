#include <SFML/Graphics.hpp>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>

using namespace std;
using namespace sf;

namespace
{
    const char* MAP_IMAGE_PATH =
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\map.png";
    const char* ACT_IMAGE_PATHS[5] = {
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act1.png",
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act2.png",
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act3.png",
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act4.png",
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\act5.png"
    };
    const char* LEVEL_1_1_IMAGE_PATH =
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\1_1.png";
    const char* LEVEL_1_2_IMAGE_PATH =
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\1_2.png";
    const char* PASS_1_IMAGE_PATH =
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\pass1.png";
    const char* FAIL_1_IMAGE_PATH =
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\fail1.png";
    const char* FONT_PATH =
        "C:\\Windows\\Fonts\\segoeui.ttf";

    constexpr unsigned int WINDOW_WIDTH = 1920u;
    constexpr unsigned int WINDOW_HEIGHT = 1080u;

    enum class MapScreen
    {
        CityMap = 0,
        Act1 = 1,
        Act2 = 2,
        Act3 = 3,
        Act4 = 4,
        Act5 = 5,
        Level1_1 = 6,
        Level1_2 = 7,
        Pass1 = 8,
        Fail1 = 9
    };

    enum class HotspotKind
    {
        ActBox,
        BackArrow,
        Mission1,
        Mission2
    };

    struct Hotspot
    {
        FloatRect bounds;
        RectangleShape highlightBox;
        HotspotKind kind;
        int targetAct;
        bool hovered;

        Hotspot()
            : bounds(),
              highlightBox(Vector2f(0.f, 0.f)),
              kind(HotspotKind::ActBox),
              targetAct(0),
              hovered(false)
        {
        }
    };

    class HotspotList
    {
    private:
        Hotspot* m_data;
        size_t m_size;
        size_t m_capacity;

        void grow()
        {
            size_t newCapacity = (m_capacity == 0) ? 8 : m_capacity * 2;
            Hotspot* next = new Hotspot[newCapacity];
            for (size_t i = 0; i < m_size; ++i)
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

        size_t size() const { return m_size; }
        Hotspot& operator[](size_t index) { return m_data[index]; }
        const Hotspot& operator[](size_t index) const { return m_data[index]; }
    };

    class IntArray
    {
    private:
        int* m_data;
        size_t m_size;
        size_t m_capacity;

        void grow()
        {
            size_t newCapacity = (m_capacity == 0) ? 8 : m_capacity * 2;
            int* next = new int[newCapacity];
            for (size_t i = 0; i < m_size; ++i)
                next[i] = m_data[i];
            delete[] m_data;
            m_data = next;
            m_capacity = newCapacity;
        }

    public:
        IntArray() : m_data(nullptr), m_size(0), m_capacity(0) {}

        IntArray(const IntArray& other) : m_data(nullptr), m_size(0), m_capacity(0)
        {
            for (size_t i = 0; i < other.m_size; ++i)
                pushBack(other.m_data[i]);
        }

        IntArray& operator=(const IntArray& other)
        {
            if (this != &other)
            {
                clear();
                for (size_t i = 0; i < other.m_size; ++i)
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
            for (size_t i = 0; i < m_size; ++i)
            {
                if (m_data[i] == val)
                    return true;
            }
            return false;
        }

        size_t size() const { return m_size; }
        int& operator[](size_t index) { return m_data[index]; }
        const int& operator[](size_t index) const { return m_data[index]; }
    };

    class IntQueue
    {
    private:
        int* m_data;
        size_t m_head;
        size_t m_tail;
        size_t m_count;
        size_t m_capacity;

        void grow()
        {
            size_t newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
            int* next = new int[newCap];
            for (size_t i = 0; i < m_count; ++i)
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

        size_t size() const { return m_count; }
        int at(size_t i) const { return m_data[(m_head + i) % m_capacity]; }
    };

    class IntStack
    {
    private:
        int* m_data;
        size_t m_size;
        size_t m_capacity;

        void grow()
        {
            size_t newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
            int* next = new int[newCap];
            for (size_t i = 0; i < m_size; ++i)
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

        size_t size() const { return m_size; }
        int at(size_t i) const { return m_data[i]; }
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

        Graph()
            : vertices(nullptr),
              vertexCount(0),
              vertexCapacity(0),
              edges(nullptr),
              edgeCount(0),
              edgeCapacity(0),
              adj(nullptr)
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
            vertices = nullptr;
            edges = nullptr;
            adj = nullptr;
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
        }

        void addVertex(int id, char label, float x, float y)
        {
            if (vertexCount < vertexCapacity)
            {
                vertices[vertexCount++] = { id, label, x, y };
            }
        }

        void addEdge(int from, int to, int weight, int capacity, bool directed)
        {
            if (edgeCount < edgeCapacity)
            {
                edges[edgeCount] = { edgeCount, from, to, weight, capacity, directed };
                ++edgeCount;
                adj[from].pushBack(to);
                if (!directed)
                    adj[to].pushBack(from);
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
        size_t m_size;
        size_t m_capacity;

        void grow()
        {
            size_t newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
            TraversalStep* next = new TraversalStep[newCap];
            for (size_t i = 0; i < m_size; ++i)
                next[i] = m_data[i];
            delete[] m_data;
            m_data = next;
            m_capacity = newCap;
        }

    public:
        StepList() : m_data(nullptr), m_size(0), m_capacity(0) {}
        ~StepList() { delete[] m_data; }

        void clear() { m_size = 0; }
        size_t size() const { return m_size; }

        void pushBack(const TraversalStep& s)
        {
            if (m_size == m_capacity)
                grow();
            m_data[m_size++] = s;
        }

        const TraversalStep& operator[](size_t i) const { return m_data[i]; }
    };

    void recordStep(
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
        s.orderSize = (static_cast<int>(order.size()) < 16) ? static_cast<int>(order.size()) : 16;
        for (int i = 0; i < s.orderSize; ++i)
            s.order[i] = order[static_cast<size_t>(i)];
        int k = 0;
        while (msg[k] != '\0' && k < 127)
        {
            s.statusText[k] = msg[k];
            ++k;
        }
        s.statusText[k] = '\0';
        steps.pushBack(s);
    }

    void buildBFSSteps(const Graph& g, int startId, IntArray& outOrder, StepList& outSteps)
    {
        outOrder.clear();
        outSteps.clear();
        const int n = g.vertexCount;
        int state[16] = {};
        IntQueue q;

        state[startId] = 1;
        q.push(startId);

        int buf[16];
        for (size_t i = 0; i < q.size() && i < 16; ++i)
            buf[i] = q.at(i);
        recordStep(outSteps, startId, state, n, buf, static_cast<int>(q.size()), outOrder, "BFS initialized");

        while (!q.empty())
        {
            int u = q.pop();
            state[u] = 2;
            outOrder.pushBack(u);

            for (size_t i = 0; i < g.adj[u].size(); ++i)
            {
                int v = g.adj[u][i];
                if (state[v] == 0)
                {
                    state[v] = 1;
                    q.push(v);
                }
            }

            for (size_t i = 0; i < q.size() && i < 16; ++i)
                buf[i] = q.at(i);
            char msg[128] = "Visited ";
            msg[8] = g.vertices[u].label;
            msg[9] = '\0';
            recordStep(outSteps, u, state, n, buf, static_cast<int>(q.size()), outOrder, msg);
        }
    }

    void buildDFSSteps(const Graph& g, int startId, IntArray& outOrder, StepList& outSteps)
    {
        outOrder.clear();
        outSteps.clear();
        const int n = g.vertexCount;
        int state[16] = {};
        IntStack st;

        st.push(startId);
        state[startId] = 1;

        int buf[16];
        for (size_t i = 0; i < st.size() && i < 16; ++i)
            buf[i] = st.at(i);
        recordStep(outSteps, startId, state, n, buf, static_cast<int>(st.size()), outOrder, "DFS initialized");

        while (!st.empty())
        {
            int u = st.pop();
            if (state[u] == 2)
                continue;
            state[u] = 2;
            outOrder.pushBack(u);

            for (int i = static_cast<int>(g.adj[u].size()) - 1; i >= 0; --i)
            {
                int v = g.adj[u][static_cast<size_t>(i)];
                if (state[v] != 2)
                {
                    if (state[v] == 0)
                        state[v] = 1;
                    st.push(v);
                }
            }

            for (size_t i = 0; i < st.size() && i < 16; ++i)
                buf[i] = st.at(i);
            char msg[128] = "Visited ";
            msg[8] = g.vertices[u].label;
            msg[9] = '\0';
            recordStep(outSteps, u, state, n, buf, static_cast<int>(st.size()), outOrder, msg);
        }
    }

    int countConnectedComponents(const Graph& g)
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
                    for (size_t i = 0; i < g.adj[u].size(); ++i)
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

    bool dfsCycleCheck(const Graph& g, int u, int parent, bool* visited, int& cycleU, int& cycleV)
    {
        visited[u] = true;
        for (size_t i = 0; i < g.adj[u].size(); ++i)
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

    bool detectUndirectedCycle(const Graph& g, int& cycleU, int& cycleV)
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

    void setupLevel1_1Graph(Graph& g)
    {
        g.init(6, 16);
        g.addVertex(0, 'A', 520.f, 340.f);
        g.addVertex(1, 'B', 760.f, 270.f);
        g.addVertex(2, 'C', 1020.f, 360.f);
        g.addVertex(3, 'D', 620.f, 640.f);
        g.addVertex(4, 'E', 900.f, 670.f);
        g.addVertex(5, 'F', 1200.f, 560.f);

        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(0, 3, 1, 1, false);
        g.addEdge(1, 2, 1, 1, false);
        g.addEdge(1, 3, 1, 1, false);
        g.addEdge(2, 4, 1, 1, false);
        g.addEdge(2, 5, 1, 1, false);
        g.addEdge(3, 4, 1, 1, false);
        g.addEdge(4, 5, 1, 1, false);
    }

    void setupLevel1_2Graph(Graph& g)
    {
        g.init(7, 16);
        g.addVertex(0, 'A', 500.f, 330.f);
        g.addVertex(1, 'B', 730.f, 260.f);
        g.addVertex(2, 'C', 860.f, 470.f);
        g.addVertex(3, 'D', 580.f, 590.f);
        g.addVertex(4, 'E', 810.f, 740.f);
        g.addVertex(5, 'F', 1120.f, 340.f);
        g.addVertex(6, 'G', 1230.f, 610.f);

        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(0, 3, 1, 1, false);
        g.addEdge(1, 2, 1, 1, false);
        g.addEdge(2, 3, 1, 1, false);
        g.addEdge(2, 4, 1, 1, false);
        g.addEdge(5, 6, 1, 1, false);
    }

    void buildRepresentationText(const Graph& g, int mode, char* outBuf, size_t maxLen)
    {
        size_t pos = 0;
        auto appendStr = [&](const char* s)
        {
            while (*s != '\0' && pos + 1 < maxLen)
                outBuf[pos++] = *s++;
        };
        auto appendChar = [&](char c)
        {
            if (pos + 1 < maxLen)
                outBuf[pos++] = c;
        };

        if (mode == 0)
        {
            appendStr("ADJACENCY LIST\n\n");
            for (int i = 0; i < g.vertexCount; ++i)
            {
                appendChar(g.vertices[i].label);
                appendStr(" -> ");
                for (size_t j = 0; j < g.adj[i].size(); ++j)
                {
                    if (j > 0)
                        appendStr(", ");
                    appendChar(g.vertices[g.adj[i][j]].label);
                }
                appendChar('\n');
            }
        }
        else if (mode == 1)
        {
            appendStr("ADJACENCY MATRIX\n\n  ");
            for (int i = 0; i < g.vertexCount; ++i)
            {
                appendChar(' ');
                appendChar(g.vertices[i].label);
            }
            appendChar('\n');
            for (int r = 0; r < g.vertexCount; ++r)
            {
                appendChar(g.vertices[r].label);
                appendChar(' ');
                for (int c = 0; c < g.vertexCount; ++c)
                {
                    appendChar(' ');
                    appendChar(g.adj[r].contains(c) ? '1' : '0');
                }
                appendChar('\n');
            }
        }
        else if (mode == 2)
        {
            appendStr("EDGE LIST\n\n");
            for (int i = 0; i < g.edgeCount; ++i)
            {
                appendChar('(');
                appendChar(g.vertices[g.edges[i].from].label);
                appendStr(", ");
                appendChar(g.vertices[g.edges[i].to].label);
                appendStr(")\n");
            }
        }
        outBuf[pos] = '\0';
    }

    bool parseIntegerString(const char* s, int& outVal)
    {
        int i = 0;
        while (s[i] == ' ')
            ++i;
        if (s[i] == '\0')
            return false;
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
        outVal = val;
        return true;
    }

    bool checkNeighboursAnswer(const Graph& g, int vertexId, const char* input)
    {
        bool expected[16] = {};
        bool got[16] = {};
        for (size_t i = 0; i < g.adj[vertexId].size(); ++i)
            expected[g.adj[vertexId][i]] = true;

        int letterCount = 0;
        for (int i = 0; input[i] != '\0'; ++i)
        {
            char ch = static_cast<char>(toupper(static_cast<unsigned char>(input[i])));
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

    bool checkOrderAnswer(const Graph& g, const IntArray& expectedOrder, const char* input)
    {
        int parsed[16];
        int count = 0;
        for (int i = 0; input[i] != '\0'; ++i)
        {
            char ch = static_cast<char>(toupper(static_cast<unsigned char>(input[i])));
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
        if (count != static_cast<int>(expectedOrder.size()))
            return false;
        for (int i = 0; i < count; ++i)
        {
            if (parsed[i] != expectedOrder[static_cast<size_t>(i)])
                return false;
        }
        return true;
    }

    void drawThickLine(RenderWindow& window, Vector2f a, Vector2f b, float thickness, Color color)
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

    Hotspot makeHotspot(float left, float top, float width, float height, HotspotKind kind, int targetAct)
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

    Color getActAccentColor(MapScreen screen)
    {
        switch (screen)
        {
        case MapScreen::Act1: return Color(145, 165, 255, 255);
        case MapScreen::Act2: return Color(85, 210, 145, 255);
        case MapScreen::Act3: return Color(175, 200, 230, 255);
        case MapScreen::Act4: return Color(230, 130, 215, 255);
        case MapScreen::Act5: return Color(220, 110, 105, 255);
        default:              return Color(45, 230, 115, 255);
        }
    }

    void updateHotspotVisuals(HotspotList& hotspots, MapScreen screen, int selectedIndex)
    {
        if (screen == MapScreen::CityMap)
        {
            const Color idleOutline(30, 175, 85, 140);
            const Color activeOutline(55, 255, 130, 255);
            const Color idleFill(30, 175, 85, 0);
            const Color activeFill(45, 235, 115, 55);

            const Color backIdleOutline(255, 255, 255, 0);
            const Color backActiveOutline(255, 255, 255, 235);
            const Color backIdleFill(255, 255, 255, 0);
            const Color backActiveFill(255, 255, 255, 40);

            for (size_t i = 0; i < hotspots.size(); ++i)
            {
                const bool active = hotspots[i].hovered || (static_cast<int>(i) == selectedIndex);
                if (hotspots[i].kind == HotspotKind::BackArrow)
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

        for (size_t i = 0; i < hotspots.size(); ++i)
        {
            const bool active = hotspots[i].hovered || (static_cast<int>(i) == selectedIndex);
            if (hotspots[i].kind == HotspotKind::BackArrow)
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

    void populateHotspots(HotspotList& hotspots, MapScreen screen)
    {
        hotspots.clear();
        if (screen == MapScreen::CityMap)
        {
            hotspots.pushBack(makeHotspot(36.f, 18.f, 110.f, 92.f, HotspotKind::BackArrow, 0));
            hotspots.pushBack(makeHotspot(302.f, 98.f, 300.f, 432.f, HotspotKind::ActBox, 1));
            hotspots.pushBack(makeHotspot(166.f, 650.f, 453.f, 291.f, HotspotKind::ActBox, 2));
            hotspots.pushBack(makeHotspot(550.f, 611.f, 375.f, 258.f, HotspotKind::ActBox, 3));
            hotspots.pushBack(makeHotspot(1056.f, 616.f, 291.f, 249.f, HotspotKind::ActBox, 4));
            hotspots.pushBack(makeHotspot(966.f, 225.f, 495.f, 318.f, HotspotKind::ActBox, 5));
        }
        else if (screen >= MapScreen::Act1 && screen <= MapScreen::Act5)
        {
            hotspots.pushBack(makeHotspot(36.f, 18.f, 86.f, 68.f, HotspotKind::BackArrow, 0));
            hotspots.pushBack(makeHotspot(996.f, 304.f, 752.f, 122.f, HotspotKind::Mission1, 0));
            hotspots.pushBack(makeHotspot(996.f, 629.f, 752.f, 125.f, HotspotKind::Mission2, 0));
        }
    }

    void fitSpriteToWindow(Sprite& sprite, const Texture& texture)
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
            auto appendStr = [&](const char* s)
            {
                while (*s != '\0' && pos < 511)
                    statePanelText[pos++] = *s++;
            };
            auto appendChar = [&](char c)
            {
                if (pos < 511)
                    statePanelText[pos++] = c;
            };

            appendStr(algoMode == 0 ? "BFS STATE\n\n" : "DFS STATE\n\n");
            if (currentStep >= 0 && static_cast<size_t>(currentStep) < steps.size())
            {
                const TraversalStep& s = steps[static_cast<size_t>(currentStep)];
                appendStr(s.statusText);
                appendStr("\n\n");
                appendStr(algoMode == 0 ? "Queue: " : "Stack: ");
                if (s.frontierSize == 0)
                    appendStr("empty");
                for (int i = 0; i < s.frontierSize; ++i)
                {
                    if (i > 0)
                        appendChar(' ');
                    appendChar(graph.vertices[s.frontier[i]].label);
                }
                appendStr("\n\nOrder: ");
                for (int i = 0; i < s.orderSize; ++i)
                {
                    if (i > 0)
                        appendStr(" -> ");
                    appendChar(graph.vertices[s.order[i]].label);
                }
            }
            else
            {
                appendStr("Select start vertex and\nclick RUN or STEP.");
            }
            if (hasCycleResult)
            {
                appendStr("\n\nCycle Detection:\n");
                appendStr(cycleFound ? "Cycle detected!" : "No cycle.");
            }
            statePanelText[pos] = '\0';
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

    void appendCharToBuffer(char* buf, int maxLen, char ch)
    {
        int len = static_cast<int>(strlen(buf));
        if (len + 1 < maxLen)
        {
            buf[len] = ch;
            buf[len + 1] = '\0';
        }
    }

    void popCharFromBuffer(char* buf)
    {
        int len = static_cast<int>(strlen(buf));
        if (len > 0)
            buf[len - 1] = '\0';
    }

    void drawHoverHighlight(RenderWindow& window, FloatRect rect, bool hovered, Color accent)
    {
        RectangleShape box(Vector2f(rect.size.x, rect.size.y));
        box.setPosition(rect.position);
        box.setFillColor(hovered ? Color(accent.r, accent.g, accent.b, 45) : Color(0, 0, 0, 0));
        box.setOutlineColor(hovered ? accent : Color(accent.r, accent.g, accent.b, 0));
        box.setOutlineThickness(hovered ? 3.f : 0.f);
        window.draw(box);
    }

    void drawLevelGraph(
        RenderWindow& window,
        const Font& font,
        const Graph& g,
        int selectedVertex,
        const TraversalStep* step,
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

            if (selectedVertex != -1 && (e.from == selectedVertex || e.to == selectedVertex))
            {
                edgeColor = Color(235, 195, 65, 255);
                thickness = 5.5f;
            }
            if (highlightCycle &&
                ((e.from == cycleU && e.to == cycleV) || (e.from == cycleV && e.to == cycleU)))
            {
                edgeColor = Color(235, 75, 75, 255);
                thickness = 6.f;
            }
            drawThickLine(window, p1, p2, thickness, edgeColor);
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

    void drawStatePanelBox(RenderWindow& window, const Font& font, const char* textContent)
    {
        RectangleShape panel(Vector2f(420.f, 660.f));
        panel.setPosition({ 1430.f, 220.f });
        panel.setFillColor(Color(14, 24, 38, 215));
        panel.setOutlineColor(Color(75, 165, 195, 200));
        panel.setOutlineThickness(2.f);
        window.draw(panel);

        Text body(font, textContent, 20u);
        body.setFillColor(Color(215, 235, 245));
        body.setPosition({ 1455.f, 245.f });
        window.draw(body);
    }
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

    Texture pass1Texture;
    if (!pass1Texture.loadFromFile(PASS_1_IMAGE_PATH))
        return;

    Texture fail1Texture;
    if (!fail1Texture.loadFromFile(FAIL_1_IMAGE_PATH))
        return;

    Sprite backgroundSprite(mapTexture);
    fitSpriteToWindow(backgroundSprite, mapTexture);

    MapScreen currentScreen = MapScreen::CityMap;
    MapScreen lastLevelScreen = MapScreen::Level1_1;
    HotspotList hotspots;
    populateHotspots(hotspots, currentScreen);

    Level11State l11;
    l11.reset();
    Level12State l12;
    l12.reset();

    int selectedIndex = -1;
    Vector2f mousePos(0.f, 0.f);
    updateHotspotVisuals(hotspots, currentScreen, selectedIndex);

    auto switchScreen = [&](MapScreen nextScreen)
    {
        currentScreen = nextScreen;
        if (currentScreen == MapScreen::CityMap)
        {
            backgroundSprite.setTexture(mapTexture, true);
            fitSpriteToWindow(backgroundSprite, mapTexture);
        }
        else if (currentScreen >= MapScreen::Act1 && currentScreen <= MapScreen::Act5)
        {
            const int actIdx = static_cast<int>(currentScreen) - 1;
            backgroundSprite.setTexture(actTextures[actIdx], true);
            fitSpriteToWindow(backgroundSprite, actTextures[actIdx]);
        }
        else if (currentScreen == MapScreen::Level1_1)
        {
            lastLevelScreen = MapScreen::Level1_1;
            l11.reset();
            backgroundSprite.setTexture(level11Texture, true);
            fitSpriteToWindow(backgroundSprite, level11Texture);
        }
        else if (currentScreen == MapScreen::Level1_2)
        {
            lastLevelScreen = MapScreen::Level1_2;
            l12.reset();
            backgroundSprite.setTexture(level12Texture, true);
            fitSpriteToWindow(backgroundSprite, level12Texture);
        }
        else if (currentScreen == MapScreen::Pass1)
        {
            backgroundSprite.setTexture(pass1Texture, true);
            fitSpriteToWindow(backgroundSprite, pass1Texture);
        }
        else if (currentScreen == MapScreen::Fail1)
        {
            backgroundSprite.setTexture(fail1Texture, true);
            fitSpriteToWindow(backgroundSprite, fail1Texture);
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
    const FloatRect l11SubmitRect({ 48.f, 864.f }, { 268.f, 56.f });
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
    const FloatRect l12SubmitRect({ 48.f, 864.f }, { 268.f, 56.f });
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
                if (currentScreen == MapScreen::CityMap ||
                    (currentScreen >= MapScreen::Act1 && currentScreen <= MapScreen::Act5))
                {
                    selectedIndex = -1;
                    for (size_t i = 0; i < hotspots.size(); ++i)
                    {
                        hotspots[i].hovered = hotspots[i].bounds.contains(mousePos);
                        if (hotspots[i].hovered)
                            selectedIndex = static_cast<int>(i);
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

                    if (currentScreen == MapScreen::CityMap ||
                        (currentScreen >= MapScreen::Act1 && currentScreen <= MapScreen::Act5))
                    {
                        for (size_t i = 0; i < hotspots.size(); ++i)
                        {
                            if (hotspots[i].bounds.contains(clickPos))
                            {
                                if (hotspots[i].kind == HotspotKind::ActBox)
                                {
                                    switchScreen(static_cast<MapScreen>(hotspots[i].targetAct));
                                    break;
                                }
                                else if (hotspots[i].kind == HotspotKind::BackArrow)
                                {
                                    if (currentScreen == MapScreen::CityMap)
                                        return;
                                    switchScreen(MapScreen::CityMap);
                                    break;
                                }
                                else if (hotspots[i].kind == HotspotKind::Mission1 && currentScreen == MapScreen::Act1)
                                {
                                    switchScreen(MapScreen::Level1_1);
                                    break;
                                }
                                else if (hotspots[i].kind == HotspotKind::Mission2 && currentScreen == MapScreen::Act1)
                                {
                                    switchScreen(MapScreen::Level1_2);
                                    break;
                                }
                            }
                        }
                    }
                    else if (currentScreen == MapScreen::Level1_1)
                    {
                        if (backToMapBottomRect.contains(clickPos))
                            switchScreen(MapScreen::CityMap);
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
                        else if (l11SubmitRect.contains(clickPos))
                        {
                            int degVal = -1;
                            const bool degOk = parseIntegerString(l11.degreeInput, degVal) &&
                                (degVal == static_cast<int>(l11.graph.adj[1].size()));
                            const bool neighOk = checkNeighboursAnswer(l11.graph, 2, l11.neighboursInput);
                            const bool radioOk = (l11.selectedRadio == 1);
                            switchScreen((degOk && neighOk && radioOk) ? MapScreen::Pass1 : MapScreen::Fail1);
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
                    else if (currentScreen == MapScreen::Level1_2)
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
                                switchScreen(MapScreen::CityMap);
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
                                    l12.currentStep = static_cast<int>(l12.steps.size()) - 1;
                                l12.updateStatePanel();
                            }
                            else if (l12StepBtnRect.contains(clickPos))
                            {
                                if (l12.currentStep + 1 < static_cast<int>(l12.steps.size()))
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
                            else if (l12SubmitRect.contains(clickPos))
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

                                switchScreen((bfsOk && dfsOk && compOk && cycleOk) ? MapScreen::Pass1 : MapScreen::Fail1);
                            }
                            else if (!l12DropdownRect.contains(clickPos))
                            {
                                l12.activeField = -1;
                            }
                        }
                    }
                    else if (currentScreen == MapScreen::Pass1)
                    {
                        if (passBackRect.contains(clickPos))
                            switchScreen(MapScreen::CityMap);
                        else if (passReplayRect.contains(clickPos))
                            switchScreen(lastLevelScreen);
                        else if (passNextRect.contains(clickPos))
                        {
                            if (lastLevelScreen == MapScreen::Level1_1)
                                switchScreen(MapScreen::Level1_2);
                            else
                                switchScreen(MapScreen::Act2);
                        }
                    }
                    else if (currentScreen == MapScreen::Fail1)
                    {
                        if (failBackRect.contains(clickPos))
                            switchScreen(MapScreen::CityMap);
                        else if (failTryAgainRect.contains(clickPos))
                            switchScreen(lastLevelScreen);
                    }
                }
            }
            else if (const auto* textEntered = event->getIf<Event::TextEntered>())
            {
                const uint32_t uc = textEntered->unicode;
                if (currentScreen == MapScreen::Level1_1 && l11.activeField != -1)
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
                else if (currentScreen == MapScreen::Level1_2 && l12.activeField != -1)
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
            }
            else if (const auto* keyPressed = event->getIf<Event::KeyPressed>())
            {
                if (keyPressed->code == Keyboard::Key::Escape)
                {
                    if (currentScreen == MapScreen::CityMap)
                        return;
                    else if (currentScreen >= MapScreen::Act1 && currentScreen <= MapScreen::Act5)
                        switchScreen(MapScreen::CityMap);
                    else if (currentScreen == MapScreen::Level1_1 || currentScreen == MapScreen::Level1_2)
                        switchScreen(MapScreen::Act1);
                    else
                        switchScreen(MapScreen::CityMap);
                }
            }
        }

        window.clear();
        window.draw(backgroundSprite);

        if (currentScreen == MapScreen::CityMap ||
            (currentScreen >= MapScreen::Act1 && currentScreen <= MapScreen::Act5))
        {
            for (size_t i = 0; i < hotspots.size(); ++i)
                window.draw(hotspots[i].highlightBox);
        }
        else if (currentScreen == MapScreen::Level1_1)
        {
            drawLevelGraph(window, uiFont, l11.graph, l11.selectedVertex, nullptr, false, -1, -1);
            drawStatePanelBox(window, uiFont, l11.statePanelText);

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

            drawHoverHighlight(window, l11SubmitRect, l11SubmitRect.contains(mousePos), Color(115, 245, 165, 255));
            drawHoverHighlight(window, backToMapBottomRect, backToMapBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, resetBottomRect, resetBottomRect.contains(mousePos), Color(220, 235, 250, 220));
            drawHoverHighlight(window, l11ListBtnRect, l11ListBtnRect.contains(mousePos) || l11.reprMode == 0, Color(90, 210, 235, 255));
            drawHoverHighlight(window, l11MatrixBtnRect, l11MatrixBtnRect.contains(mousePos) || l11.reprMode == 1, Color(90, 210, 235, 255));
            drawHoverHighlight(window, l11EdgeListBtnRect, l11EdgeListBtnRect.contains(mousePos) || l11.reprMode == 2, Color(90, 210, 235, 255));
        }
        else if (currentScreen == MapScreen::Level1_2)
        {
            const TraversalStep* activeStep =
                (l12.currentStep >= 0 && static_cast<size_t>(l12.currentStep) < l12.steps.size())
                    ? &l12.steps[static_cast<size_t>(l12.currentStep)]
                    : nullptr;
            drawLevelGraph(
                window,
                uiFont,
                l12.graph,
                l12.startVertex,
                activeStep,
                l12.hasCycleResult && l12.cycleFound,
                l12.cycleU,
                l12.cycleV
            );
            drawStatePanelBox(window, uiFont, l12.statePanelText);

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
            drawHoverHighlight(window, l12SubmitRect, l12SubmitRect.contains(mousePos), Color(115, 245, 165, 255));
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
        else if (currentScreen == MapScreen::Pass1)
        {
            drawHoverHighlight(window, passBackRect, passBackRect.contains(mousePos), Color(130, 235, 170, 255));
            drawHoverHighlight(window, passReplayRect, passReplayRect.contains(mousePos), Color(130, 235, 170, 255));
            drawHoverHighlight(window, passNextRect, passNextRect.contains(mousePos), Color(130, 235, 170, 255));
        }
        else if (currentScreen == MapScreen::Fail1)
        {
            drawHoverHighlight(window, failBackRect, failBackRect.contains(mousePos), Color(235, 105, 105, 255));
            drawHoverHighlight(window, failTryAgainRect, failTryAgainRect.contains(mousePos), Color(235, 105, 105, 255));
        }

        window.display();
    }
}
