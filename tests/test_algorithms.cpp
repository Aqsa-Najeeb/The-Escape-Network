#include "GameCore.hpp"
#include <iostream>
#include <cstring>

using namespace std;
using namespace sf;

static int totalTests = 0;
static int passedTests = 0;
static int failedTests = 0;

static void reportTest(const char* id, const char* feature, const char* inputDesc, const char* expectedDesc, const char* actualDesc, bool ok)
{
    ++totalTests;
    if (ok)
    {
        ++passedTests;
        cout << "[PASS] " << id << " | " << feature << " | Input: " << inputDesc
             << " | Expected: " << expectedDesc << " | Actual: " << actualDesc << "\n";
    }
    else
    {
        ++failedTests;
        cout << "[FAIL] " << id << " | " << feature << " | Input: " << inputDesc
             << " | Expected: " << expectedDesc << " | Actual: " << actualDesc << "\n";
    }
}

static bool hasEdge(const Graph& g, int u, int v)
{
    for (int i = 0; i < g.adj[u].size(); ++i)
    {
        if (g.adj[u][i] == v)
            return true;
    }
    return false;
}

static bool verifyTraversalUnique(const IntArray& order, int maxV)
{
    bool seen[16] = {};
    for (int i = 0; i < order.size(); ++i)
    {
        int v = order[i];
        if (v < 0 || v >= maxV || seen[v])
            return false;
        seen[v] = true;
    }
    return true;
}

static int runKruskalTotal(const Graph& g, int& outEdgeCount, bool& isAcyclic)
{
    int sorted[32];
    sortEdgeIndicesByWeight(g, sorted, g.edgeCount);
    UnionFind uf;
    uf.init(g.vertexCount);
    int total = 0;
    outEdgeCount = 0;
    isAcyclic = true;
    for (int i = 0; i < g.edgeCount; ++i)
    {
        const GraphEdge& e = g.edges[sorted[i]];
        if (uf.unite(e.from, e.to))
        {
            total += e.weight;
            ++outEdgeCount;
        }
    }
    return total;
}

int main()
{
    {
        Graph g;
        g.init(4, 8);
        for (int i = 0; i < 4; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(0, 2, 1, 1, false);
        g.addEdge(1, 3, 1, 1, false);
        IntArray bfsOrder, dfsOrder;
        StepList steps;
        buildBFSSteps(g, 0, bfsOrder, steps);
        buildDFSSteps(g, 0, dfsOrder, steps);
        bool ok = (bfsOrder.size() == 4 && dfsOrder.size() == 4 && verifyTraversalUnique(bfsOrder, 4) && verifyTraversalUnique(dfsOrder, 4));
        reportTest("T01", "BFS / DFS", "Connected 4-vertex graph from A", "4 unique vertices visited", ok ? "4 unique vertices visited" : "Invalid count", ok);
    }

    {
        Graph g;
        g.init(4, 4);
        for (int i = 0; i < 4; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(2, 3, 1, 1, false);
        IntArray bfsOrder;
        StepList steps;
        buildBFSSteps(g, 0, bfsOrder, steps);
        bool ok = (bfsOrder.size() == 2 && bfsOrder[0] == 0 && bfsOrder[1] == 1 && !bfsOrder.contains(2) && !bfsOrder.contains(3));
        reportTest("T02", "BFS / DFS", "Disconnected 4-vertex graph (A-B, C-D) from A", "Reachable = {A, B} (size 2)", ok ? "Reachable = {A, B} (size 2)" : "Wrong reachability", ok);
    }

    {
        Graph g;
        g.init(1, 1);
        g.addVertex(0, 'A', 0.f, 0.f);
        IntArray bfsOrder, dfsOrder;
        StepList steps;
        buildBFSSteps(g, 0, bfsOrder, steps);
        buildDFSSteps(g, 0, dfsOrder, steps);
        bool ok = (bfsOrder.size() == 1 && bfsOrder[0] == 0 && dfsOrder.size() == 1 && dfsOrder[0] == 0);
        reportTest("T03", "BFS / DFS", "Single vertex A", "Order = {A} (size 1)", ok ? "Order = {A} (size 1)" : "Wrong single-vertex order", ok);
    }

    {
        Graph g;
        g.init(5, 8);
        for (int i = 0; i < 5; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(1, 2, 1, 1, false);
        g.addEdge(3, 4, 1, 1, false);
        int comps = countConnectedComponents(g);
        int cu = -1, cv = -1;
        bool cyc = detectUndirectedCycle(g, cu, cv);
        bool ok = (comps == 2 && !cyc);
        reportTest("T04", "Components / Cycle", "2 components (A-B-C, D-E), no cycle", "2 components, cycle=false", ok ? "2 components, cycle=false" : "Mismatch", ok);
    }

    {
        Graph g;
        g.init(3, 4);
        for (int i = 0; i < 3; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(1, 2, 1, 1, false);
        g.addEdge(2, 0, 1, 1, false);
        int comps = countConnectedComponents(g);
        int cu = -1, cv = -1;
        bool cyc = detectUndirectedCycle(g, cu, cv);
        bool ok = (comps == 1 && cyc);
        reportTest("T05", "Components / Cycle", "Triangle A-B-C-A", "1 component, cycle=true", ok ? "1 component, cycle=true" : "Mismatch", ok);
    }

    {
        Graph g;
        g.init(5, 8);
        for (int i = 0; i < 5; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 0, 1, true);
        g.addEdge(0, 2, 5, 1, true);
        g.addEdge(1, 2, 2, 1, true);
        g.addEdge(2, 3, 1, 1, true);
        RouteStepList steps;
        buildDijkstraSteps(g, 0, steps);
        const RouteStep& last = steps[steps.size() - 1];
        IntArray path;
        reconstructPath(last.parent, 0, 3, path);
        bool ok = (last.dist[1] == 0 && last.dist[2] == 2 && last.dist[3] == 3 && last.dist[4] >= INF_DIST / 2 && path.size() == 4);
        reportTest("T06", "Dijkstra", "Zero-weight A->B(0), multi-path to D, unreachable E", "dist[B]=0, dist[D]=3, dist[E]=INF", ok ? "dist[B]=0, dist[D]=3, dist[E]=INF" : "Distance mismatch", ok);
    }

    {
        Graph g;
        g.init(3, 4);
        for (int i = 0; i < 3; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, -2, 1, true);
        g.addEdge(1, 2, 3, 1, true);
        RouteStepList steps;
        buildDijkstraSteps(g, 0, steps);
        bool ok = (steps.size() == 1 && strcmp(steps[0].statusText, "Invalid: negative weight") == 0);
        reportTest("T07", "Dijkstra", "Graph with negative edge A->B(-2)", "Reject negative weights", ok ? "Invalid: negative weight" : "Did not reject", ok);
    }

    {
        Graph g;
        setupLevel2_2Graph(g);
        RouteStepList steps;
        buildBellmanFordSteps(g, 0, steps);
        const RouteStep& last = steps[steps.size() - 1];
        bool ok = (!last.negCycleFound && last.dist[5] == 0);
        reportTest("T08", "Bellman-Ford", "Level 2.2 negative edges without negative cycle", "dist[F]=0, negCycle=false", ok ? "dist[F]=0, negCycle=false" : "Mismatch", ok);
    }

    {
        Graph g;
        g.init(4, 6);
        for (int i = 0; i < 4; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 2, 1, true);
        g.addEdge(1, 2, 1, 1, true);
        g.addEdge(2, 1, -3, 1, true);
        RouteStepList steps;
        buildBellmanFordSteps(g, 0, steps);
        const RouteStep& last = steps[steps.size() - 1];
        bool ok = last.negCycleFound;
        reportTest("T09", "Bellman-Ford", "Source-reachable negative cycle B->C(1), C->B(-3)", "negCycle=true", ok ? "negCycle=true" : "negCycle=false", ok);
    }

    {
        Graph g;
        g.init(4, 6);
        for (int i = 0; i < 4; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 4, 1, true);
        g.addEdge(2, 3, -2, 1, true);
        g.addEdge(3, 2, -2, 1, true);
        RouteStepList steps;
        buildBellmanFordSteps(g, 0, steps);
        const RouteStep& last = steps[steps.size() - 1];
        bool ok = (!last.negCycleFound && last.dist[1] == 4);
        reportTest("T10", "Bellman-Ford", "Unreachable negative cycle C<->D from source A", "negCycle=false, dist[B]=4", ok ? "negCycle=false, dist[B]=4" : "Mismatch", ok);
    }

    {
        Graph g;
        g.init(4, 6);
        for (int i = 0; i < 4; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 5, 1, false);
        g.addEdge(1, 2, 5, 1, false);
        g.addEdge(2, 3, 5, 1, false);
        g.addEdge(3, 0, 5, 1, false);
        g.addEdge(0, 2, 5, 1, false);
        int kEdges = 0;
        bool acyclic = false;
        int kWeight = runKruskalTotal(g, kEdges, acyclic);
        IntArray pEdges;
        int pWeight = 0;
        computePrimMST(g, 0, pEdges, pWeight);
        bool ok = (kEdges == 3 && pEdges.size() == 3 && kWeight == 15 && pWeight == 15);
        reportTest("T11", "MST (Kruskal & Prim)", "4-vertex equal-weight (5) connected graph", "3 edges, weight=15 (Kruskal==Prim)", ok ? "3 edges, weight=15 (Kruskal==Prim)" : "MST mismatch", ok);
    }

    {
        Graph g;
        setupLevel4_1Graph(g);
        IntArray order;
        bool hasCycle = false;
        computeKahnTopologicalSort(g, order, hasCycle);
        bool edgesOk = !hasCycle && order.size() == 6;
        int posOf[16] = {};
        for (int i = 0; i < order.size(); ++i) posOf[order[i]] = i;
        for (int e = 0; e < g.edgeCount; ++e)
        {
            if (posOf[g.edges[e].from] >= posOf[g.edges[e].to]) edgesOk = false;
        }
        reportTest("T12", "Topological Sort", "6-vertex DAG (Level 4.1)", "hasCycle=false, all u before v", edgesOk ? "hasCycle=false, all u before v" : "Invalid order", edgesOk);
    }

    {
        Graph g;
        g.init(3, 4);
        for (int i = 0; i < 3; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, true);
        g.addEdge(1, 2, 1, 1, true);
        g.addEdge(2, 0, 1, 1, true);
        IntArray order;
        bool hasCycle = false;
        computeKahnTopologicalSort(g, order, hasCycle);
        bool ok = hasCycle;
        reportTest("T13", "Topological Sort", "Directed 3-cycle A->B->C->A", "hasCycle=true", ok ? "hasCycle=true" : "hasCycle=false", ok);
    }

    {
        Graph g;
        setupLevel4_2Graph(g);
        int cols[16];
        bool isBip = false;
        int ce = -1;
        checkBipartiteBFS(g, 0, cols, isBip, ce);
        bool validColoring = isBip;
        for (int e = 0; e < g.edgeCount; ++e)
        {
            if (cols[g.edges[e].from] == cols[g.edges[e].to]) validColoring = false;
        }
        reportTest("T14", "Bipartite Check", "6-vertex even cycle (Level 4.2)", "isBipartite=true, valid 2-coloring", validColoring ? "isBipartite=true, valid 2-coloring" : "Color conflict", validColoring);
    }

    {
        Graph g;
        g.init(3, 4);
        for (int i = 0; i < 3; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(1, 2, 1, 1, false);
        g.addEdge(2, 0, 1, 1, false);
        int cols[16];
        bool isBip = true;
        int ce = -1;
        checkBipartiteBFS(g, 0, cols, isBip, ce);
        bool ok = (!isBip && ce != -1);
        reportTest("T15", "Bipartite Check", "Odd cycle A-B-C-A", "isBipartite=false", ok ? "isBipartite=false" : "Wrongly marked bipartite", ok);
    }

    {
        Graph g;
        g.init(4, 4);
        for (int i = 0; i < 4; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(1, 2, 1, 1, false);
        g.addEdge(2, 3, 1, 1, false);
        int disc[16], low[16];
        bool art[16], br[32];
        computeArticulationAndBridges(g, disc, low, art, br);
        bool ok = (!art[0] && art[1] && art[2] && !art[3] && br[0] && br[1] && br[2]);
        reportTest("T16", "Bridges / Articulation", "Path graph A-B-C-D", "Art={B,C}, Bridges={AB,BC,CD}", ok ? "Art={B,C}, Bridges={AB,BC,CD}" : "Mismatch", ok);
    }

    {
        Graph g;
        g.init(4, 5);
        for (int i = 0; i < 4; ++i) g.addVertex(i, static_cast<char>('A' + i), 0.f, 0.f);
        g.addEdge(0, 1, 1, 1, false);
        g.addEdge(1, 2, 1, 1, false);
        g.addEdge(2, 3, 1, 1, false);
        g.addEdge(3, 0, 1, 1, false);
        int disc[16], low[16];
        bool art[16], br[32];
        computeArticulationAndBridges(g, disc, low, art, br);
        bool anyArt = false, anyBr = false;
        for (int i = 0; i < 4; ++i) if (art[i]) anyArt = true;
        for (int e = 0; e < 4; ++e) if (br[e]) anyBr = true;
        bool ok = (!anyArt && !anyBr);
        reportTest("T17", "Bridges / Articulation", "Simple 4-cycle A-B-C-D-A", "0 articulation points, 0 bridges", ok ? "0 articulation points, 0 bridges" : "False positive", ok);
    }

    {
        Graph g;
        setupLevel5_2Graph(g);
        int maxFlow = computeEdmondsKarpMaxFlow(g, 0, 5);
        bool ok = (maxFlow == 19);
        reportTest("T18", "Maximum Flow", "6-vertex capacity network (Level 5.2, A->F)", "MaxFlow=19 (==MinCut)", ok ? "MaxFlow=19" : "Flow mismatch", ok);
    }

    {
        ScoreManager sm;
        sm.init();
        bool initLock = (sm.isActUnlocked(0) && !sm.isActUnlocked(1) && !sm.isActUnlocked(4));
        sm.toggleUnlockAll();
        bool unlockedAll = (sm.isActUnlocked(1) && sm.isActUnlocked(4));
        sm.toggleUnlockAll();
        bool relocked = (!sm.isActUnlocked(1) && !sm.isActUnlocked(4));
        sm.recordLevelResult(0, true, 3);
        bool progUnlock = (sm.isActUnlocked(1) && sm.getTotalStars() == 3);
        bool ok = (initLock && unlockedAll && relocked && progUnlock);
        reportTest("T19", "ScoreManager", "Lock/Unlock toggle + Act 1 pass (3 stars)", "Act2 unlocked, 3 stars, U toggles", ok ? "Act2 unlocked, 3 stars, U toggles" : "Progress mismatch", ok);
    }

    cout << "\nSummary: " << passedTests << "/" << totalTests << " passed, " << failedTests << " failed.\n";
    return (failedTests == 0) ? 0 : 1;
}
