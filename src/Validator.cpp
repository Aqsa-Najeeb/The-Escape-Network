#include "GameCore.hpp"

using namespace std;
using namespace sf;

bool parseIntegerString(const char* s, int& outVal)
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

bool checkVertexSetAnswer(const Graph& g, const bool* expectedSet, const char* input)
{
    bool got[16] = {};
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
        if (expectedSet[v] != got[v])
            return false;
    }
    return true;
}

bool checkNeighboursAnswer(const Graph& g, int vertexId, const char* input)
{
    bool expected[16] = {};
    for (int i = 0; i < g.adj[vertexId].size(); ++i)
        expected[g.adj[vertexId][i]] = true;
    return checkVertexSetAnswer(g, expected, input);
}

bool checkOrderAnswer(const Graph& g, const IntArray& expectedOrder, const char* input)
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

bool checkTopologicalOrderAnswer(const Graph& g, const char* input)
{
    int parsed[16];
    bool seen[16] = {};
    int posOf[16];
    for (int i = 0; i < 16; ++i)
        posOf[i] = -1;

    int count = 0;
    for (int i = 0; input[i] != '\0'; ++i)
    {
        char ch = toUpperAscii(input[i]);
        if (ch >= 'A' && ch <= 'Z')
        {
            if (count >= g.vertexCount)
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
            if (idx == -1 || seen[idx])
                return false;
            seen[idx] = true;
            posOf[idx] = count;
            parsed[count++] = idx;
        }
        else if (ch != ',' && ch != ' ' && ch != '-' && ch != '>')
        {
            return false;
        }
    }
    if (count != g.vertexCount)
        return false;

    for (int e = 0; e < g.edgeCount; ++e)
    {
        if (posOf[g.edges[e].from] >= posOf[g.edges[e].to])
            return false;
    }
    return true;
}

bool checkEdgeSetAnswer(const Graph& g, const bool* expectedEdges, const char* input)
{
    bool got[32] = {};
    char letters[32];
    int letterCount = 0;
    for (int i = 0; input[i] != '\0'; ++i)
    {
        char ch = toUpperAscii(input[i]);
        if (ch >= 'A' && ch <= 'Z')
        {
            if (letterCount >= 32)
                return false;
            letters[letterCount++] = ch;
        }
        else if (ch != ',' && ch != ' ' && ch != '-' && ch != '(' && ch != ')')
        {
            return false;
        }
    }
    if (letterCount == 0 || (letterCount % 2) != 0)
        return false;

    for (int p = 0; p < letterCount; p += 2)
    {
        int u = -1;
        int v = -1;
        for (int k = 0; k < g.vertexCount; ++k)
        {
            if (g.vertices[k].label == letters[p]) u = k;
            if (g.vertices[k].label == letters[p + 1]) v = k;
        }
        if (u == -1 || v == -1)
            return false;
        int foundEdge = -1;
        for (int e = 0; e < g.edgeCount; ++e)
        {
            if ((g.edges[e].from == u && g.edges[e].to == v) ||
                (!g.edges[e].directed && g.edges[e].from == v && g.edges[e].to == u))
            {
                foundEdge = e;
                break;
            }
        }
        if (foundEdge == -1)
            return false;
        got[foundEdge] = true;
    }

    for (int e = 0; e < g.edgeCount; ++e)
    {
        if (expectedEdges[e] != got[e])
            return false;
    }
    return true;
}

void reconstructPath(const int* parent, int startId, int targetId, IntArray& outPath)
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
