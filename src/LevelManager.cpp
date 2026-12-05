#include "GameCore.hpp"

using namespace std;
using namespace sf;

void setupLevel1_1Graph(Graph& g)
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

void setupLevel1_2Graph(Graph& g)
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

void setupLevel2_1Graph(Graph& g)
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

void setupLevel2_2Graph(Graph& g)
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

void setupLevel3_1Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 460.f, 350.f);
    g.addVertex(1, 'B', 710.f, 260.f);
    g.addVertex(2, 'C', 690.f, 640.f);
    g.addVertex(3, 'D', 960.f, 290.f);
    g.addVertex(4, 'E', 980.f, 660.f);
    g.addVertex(5, 'F', 1220.f, 470.f);

    g.addEdge(0, 1, 4, 1, false);
    g.addEdge(0, 2, 2, 1, false);
    g.addEdge(1, 2, 1, 1, false);
    g.addEdge(1, 3, 5, 1, false);
    g.addEdge(2, 3, 8, 1, false);
    g.addEdge(2, 4, 10, 1, false);
    g.addEdge(3, 4, 2, 1, false);
    g.addEdge(3, 5, 6, 1, false);
    g.addEdge(4, 5, 3, 1, false);
}

void setupLevel3_2Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 460.f, 480.f);
    g.addVertex(1, 'B', 690.f, 280.f);
    g.addVertex(2, 'C', 700.f, 660.f);
    g.addVertex(3, 'D', 960.f, 290.f);
    g.addVertex(4, 'E', 980.f, 660.f);
    g.addVertex(5, 'F', 1220.f, 470.f);

    g.addEdge(0, 1, 3, 1, false);
    g.addEdge(0, 2, 1, 1, false);
    g.addEdge(1, 2, 4, 1, false);
    g.addEdge(1, 3, 2, 1, false);
    g.addEdge(2, 4, 5, 1, false);
    g.addEdge(3, 4, 2, 1, false);
    g.addEdge(3, 5, 6, 1, false);
    g.addEdge(4, 5, 3, 1, false);
}

void setupLevel4_1Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 460.f, 480.f);
    g.addVertex(1, 'B', 690.f, 300.f);
    g.addVertex(2, 'C', 700.f, 660.f);
    g.addVertex(3, 'D', 960.f, 300.f);
    g.addVertex(4, 'E', 970.f, 660.f);
    g.addVertex(5, 'F', 1220.f, 480.f);

    g.addEdge(0, 1, 1, 1, true);
    g.addEdge(0, 2, 1, 1, true);
    g.addEdge(1, 3, 1, 1, true);
    g.addEdge(2, 3, 1, 1, true);
    g.addEdge(2, 4, 1, 1, true);
    g.addEdge(3, 5, 1, 1, true);
    g.addEdge(4, 5, 1, 1, true);
}

void setupLevel4_2Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 480.f, 310.f);
    g.addVertex(1, 'B', 820.f, 270.f);
    g.addVertex(2, 'C', 1160.f, 320.f);
    g.addVertex(3, 'D', 490.f, 650.f);
    g.addVertex(4, 'E', 830.f, 690.f);
    g.addVertex(5, 'F', 1170.f, 640.f);

    g.addEdge(0, 1, 1, 1, false);
    g.addEdge(0, 3, 1, 1, false);
    g.addEdge(1, 2, 1, 1, false);
    g.addEdge(2, 5, 1, 1, false);
    g.addEdge(3, 4, 1, 1, false);
    g.addEdge(4, 5, 1, 1, false);
}

void setupLevel5_1Graph(Graph& g)
{
    g.init(7, 16);
    g.addVertex(0, 'A', 450.f, 330.f);
    g.addVertex(1, 'B', 460.f, 640.f);
    g.addVertex(2, 'C', 690.f, 480.f);
    g.addVertex(3, 'D', 930.f, 480.f);
    g.addVertex(4, 'E', 1160.f, 310.f);
    g.addVertex(5, 'F', 1170.f, 650.f);
    g.addVertex(6, 'G', 930.f, 750.f);

    g.addEdge(0, 1, 1, 1, false);
    g.addEdge(0, 2, 1, 1, false);
    g.addEdge(1, 2, 1, 1, false);
    g.addEdge(2, 3, 1, 1, false);
    g.addEdge(3, 4, 1, 1, false);
    g.addEdge(3, 5, 1, 1, false);
    g.addEdge(4, 5, 1, 1, false);
    g.addEdge(3, 6, 1, 1, false);
}

void setupLevel5_2Graph(Graph& g)
{
    g.init(6, 16);
    g.addVertex(0, 'A', 450.f, 480.f);
    g.addVertex(1, 'B', 700.f, 290.f);
    g.addVertex(2, 'C', 700.f, 670.f);
    g.addVertex(3, 'D', 970.f, 290.f);
    g.addVertex(4, 'E', 970.f, 670.f);
    g.addVertex(5, 'F', 1220.f, 480.f);

    g.addEdge(0, 1, 10, 10, true);
    g.addEdge(0, 2, 10, 10, true);
    g.addEdge(1, 2, 2, 2, true);
    g.addEdge(1, 3, 4, 4, true);
    g.addEdge(1, 4, 8, 8, true);
    g.addEdge(2, 4, 9, 9, true);
    g.addEdge(4, 3, 6, 6, true);
    g.addEdge(3, 5, 10, 10, true);
    g.addEdge(4, 5, 10, 10, true);
}

void buildRepresentationText(const Graph& g, int mode, char* outBuf, int maxLen)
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
