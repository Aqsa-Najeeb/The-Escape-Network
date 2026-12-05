#include "GameCore.hpp"

using namespace std;
using namespace sf;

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

int countConnectedComponents(const Graph& g, int skipVertex, int skipEdge)
{
    bool visited[16] = {};
    int components = 0;
    IntQueue q;

    for (int s = 0; s < g.vertexCount; ++s)
    {
        if (s == skipVertex)
            continue;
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
                    int eid = g.adjEdgeIdx[u][i];
                    if (eid == skipEdge)
                        continue;
                    int v = g.adj[u][i];
                    if (v != skipVertex && !visited[v])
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

void buildDijkstraSteps(const Graph& g, int startId, RouteStepList& outSteps)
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

void buildBellmanFordSteps(const Graph& g, int startId, RouteStepList& outSteps)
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

void sortEdgeIndicesByWeight(const Graph& g, int* order, int count)
{
    for (int i = 0; i < count; ++i)
        order[i] = i;
    for (int i = 1; i < count; ++i)
    {
        int key = order[i];
        int j = i - 1;
        while (j >= 0 && g.edges[order[j]].weight > g.edges[key].weight)
        {
            order[j + 1] = order[j];
            --j;
        }
        order[j + 1] = key;
    }
}

void computePrimMST(const Graph& g, int startId, IntArray& outEdgeIds, int& outTotalWeight)
{
    outEdgeIds.clear();
    outTotalWeight = 0;
    bool inMst[16] = {};
    MinHeap pq;

    inMst[startId] = true;
    for (int i = 0; i < g.adj[startId].size(); ++i)
    {
        int eid = g.adjEdgeIdx[startId][i];
        int v = g.adj[startId][i];
        pq.push(g.edges[eid].weight, v, eid);
    }

    while (!pq.empty())
    {
        HeapNode top = pq.pop();
        int u = top.vertex;
        if (inMst[u])
            continue;
        inMst[u] = true;
        outEdgeIds.pushBack(top.extra);
        outTotalWeight += top.dist;

        for (int i = 0; i < g.adj[u].size(); ++i)
        {
            int v = g.adj[u][i];
            int eid = g.adjEdgeIdx[u][i];
            if (!inMst[v])
                pq.push(g.edges[eid].weight, v, eid);
        }
    }
}

void computeKahnTopologicalSort(const Graph& g, IntArray& outOrder, bool& hasCycle)
{
    outOrder.clear();
    int indeg[16] = {};
    for (int i = 0; i < g.edgeCount; ++i)
        ++indeg[g.edges[i].to];

    IntQueue q;
    for (int i = 0; i < g.vertexCount; ++i)
    {
        if (indeg[i] == 0)
            q.push(i);
    }

    while (!q.empty())
    {
        int u = q.pop();
        outOrder.pushBack(u);
        for (int i = 0; i < g.adj[u].size(); ++i)
        {
            int v = g.adj[u][i];
            --indeg[v];
            if (indeg[v] == 0)
                q.push(v);
        }
    }

    hasCycle = (outOrder.size() != g.vertexCount);
}

void checkBipartiteBFS(const Graph& g, int startId, int* outColor, bool& isBipartite, int& conflictEdge)
{
    for (int i = 0; i < g.vertexCount; ++i)
        outColor[i] = -1;
    isBipartite = true;
    conflictEdge = -1;

    IntQueue q;
    for (int s = 0; s < g.vertexCount; ++s)
    {
        int root = (s == 0) ? startId : s;
        if (outColor[root] != -1)
            continue;
        outColor[root] = 0;
        q.clear();
        q.push(root);
        while (!q.empty() && isBipartite)
        {
            int u = q.pop();
            for (int i = 0; i < g.adj[u].size(); ++i)
            {
                int v = g.adj[u][i];
                int eid = g.adjEdgeIdx[u][i];
                if (outColor[v] == -1)
                {
                    outColor[v] = 1 - outColor[u];
                    q.push(v);
                }
                else if (outColor[v] == outColor[u])
                {
                    isBipartite = false;
                    conflictEdge = eid;
                    break;
                }
            }
        }
    }
}

static void tarjanDFS(
    const Graph& g,
    int u,
    int parent,
    int& timer,
    int* disc,
    int* low,
    bool* visited,
    bool* isArticulation,
    bool* isBridge)
{
    visited[u] = true;
    disc[u] = low[u] = ++timer;
    int children = 0;

    for (int i = 0; i < g.adj[u].size(); ++i)
    {
        int v = g.adj[u][i];
        int eid = g.adjEdgeIdx[u][i];
        if (!visited[v])
        {
            ++children;
            tarjanDFS(g, v, u, timer, disc, low, visited, isArticulation, isBridge);
            if (low[v] < low[u])
                low[u] = low[v];
            if (parent != -1 && low[v] >= disc[u])
                isArticulation[u] = true;
            if (low[v] > disc[u])
                isBridge[eid] = true;
        }
        else if (v != parent)
        {
            if (disc[v] < low[u])
                low[u] = disc[v];
        }
    }

    if (parent == -1 && children > 1)
        isArticulation[u] = true;
}

void computeArticulationAndBridges(
    const Graph& g,
    int* disc,
    int* low,
    bool* isArticulation,
    bool* isBridge)
{
    bool visited[16] = {};
    for (int i = 0; i < 16; ++i)
    {
        disc[i] = 0;
        low[i] = 0;
        isArticulation[i] = false;
    }
    for (int i = 0; i < 32; ++i)
        isBridge[i] = false;

    int timer = 0;
    for (int i = 0; i < g.vertexCount; ++i)
    {
        if (!visited[i])
            tarjanDFS(g, i, -1, timer, disc, low, visited, isArticulation, isBridge);
    }
}

bool findAugmentingPathBFS(
    const Graph& g,
    const int residual[16][16],
    int source,
    int sink,
    int* parent,
    int& bottleneck)
{
    bool visited[16] = {};
    for (int i = 0; i < g.vertexCount; ++i)
        parent[i] = -1;

    IntQueue q;
    q.push(source);
    visited[source] = true;

    while (!q.empty())
    {
        int u = q.pop();
        for (int v = 0; v < g.vertexCount; ++v)
        {
            if (!visited[v] && residual[u][v] > 0)
            {
                parent[v] = u;
                visited[v] = true;
                if (v == sink)
                {
                    int b = INF_DIST;
                    int cur = sink;
                    while (cur != source)
                    {
                        int prev = parent[cur];
                        if (residual[prev][cur] < b)
                            b = residual[prev][cur];
                        cur = prev;
                    }
                    bottleneck = b;
                    return true;
                }
                q.push(v);
            }
        }
    }
    bottleneck = 0;
    return false;
}

int computeEdmondsKarpMaxFlow(const Graph& g, int source, int sink)
{
    int residual[16][16] = {};
    for (int i = 0; i < g.edgeCount; ++i)
        residual[g.edges[i].from][g.edges[i].to] += g.edges[i].capacity;

    int totalFlow = 0;
    int parent[16];
    int bottleneck = 0;
    while (findAugmentingPathBFS(g, residual, source, sink, parent, bottleneck))
    {
        int cur = sink;
        while (cur != source)
        {
            int prev = parent[cur];
            residual[prev][cur] -= bottleneck;
            residual[cur][prev] += bottleneck;
            cur = prev;
        }
        totalFlow += bottleneck;
    }
    return totalFlow;
}
