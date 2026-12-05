#include "GameCore.hpp"
#include <cstring>

using namespace std;
using namespace sf;

char toUpperAscii(char ch)
{
    if (ch >= 'a' && ch <= 'z')
        return static_cast<char>(ch - 'a' + 'A');
    return ch;
}

void appendStrBuf(char* buf, int& pos, int maxLen, const char* s)
{
    while (*s != '\0' && pos + 1 < maxLen)
        buf[pos++] = *s++;
    buf[pos] = '\0';
}

void appendCharBuf(char* buf, int& pos, int maxLen, char c)
{
    if (pos + 1 < maxLen)
        buf[pos++] = c;
    buf[pos] = '\0';
}

void appendIntBuf(char* buf, int& pos, int maxLen, int val)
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

void IntArray::grow()
{
    int newCapacity = (m_capacity == 0) ? 8 : m_capacity * 2;
    int* next = new int[newCapacity];
    for (int i = 0; i < m_size; ++i)
        next[i] = m_data[i];
    delete[] m_data;
    m_data = next;
    m_capacity = newCapacity;
}

IntArray::IntArray() : m_data(nullptr), m_size(0), m_capacity(0) {}

IntArray::IntArray(const IntArray& other) : m_data(nullptr), m_size(0), m_capacity(0)
{
    for (int i = 0; i < other.m_size; ++i)
        pushBack(other.m_data[i]);
}

IntArray& IntArray::operator=(const IntArray& other)
{
    if (this != &other)
    {
        clear();
        for (int i = 0; i < other.m_size; ++i)
            pushBack(other.m_data[i]);
    }
    return *this;
}

IntArray::~IntArray() { delete[] m_data; }
void IntArray::clear() { m_size = 0; }

void IntArray::pushBack(int val)
{
    if (m_size == m_capacity)
        grow();
    m_data[m_size++] = val;
}

bool IntArray::contains(int val) const
{
    for (int i = 0; i < m_size; ++i)
    {
        if (m_data[i] == val)
            return true;
    }
    return false;
}

int IntArray::size() const { return m_size; }
int& IntArray::operator[](int index) { return m_data[index]; }
const int& IntArray::operator[](int index) const { return m_data[index]; }

void IntQueue::grow()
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

IntQueue::IntQueue() : m_data(nullptr), m_head(0), m_tail(0), m_count(0), m_capacity(0) {}
IntQueue::~IntQueue() { delete[] m_data; }

void IntQueue::clear()
{
    m_head = 0;
    m_tail = 0;
    m_count = 0;
}

bool IntQueue::empty() const { return m_count == 0; }

void IntQueue::push(int val)
{
    if (m_count == m_capacity)
        grow();
    m_data[m_tail] = val;
    m_tail = (m_tail + 1) % m_capacity;
    ++m_count;
}

int IntQueue::pop()
{
    int val = m_data[m_head];
    m_head = (m_head + 1) % m_capacity;
    --m_count;
    return val;
}

int IntQueue::size() const { return m_count; }
int IntQueue::at(int i) const { return m_data[(m_head + i) % m_capacity]; }

void IntStack::grow()
{
    int newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
    int* next = new int[newCap];
    for (int i = 0; i < m_size; ++i)
        next[i] = m_data[i];
    delete[] m_data;
    m_data = next;
    m_capacity = newCap;
}

IntStack::IntStack() : m_data(nullptr), m_size(0), m_capacity(0) {}
IntStack::~IntStack() { delete[] m_data; }
void IntStack::clear() { m_size = 0; }
bool IntStack::empty() const { return m_size == 0; }

void IntStack::push(int val)
{
    if (m_size == m_capacity)
        grow();
    m_data[m_size++] = val;
}

int IntStack::pop() { return m_data[--m_size]; }
int IntStack::size() const { return m_size; }
int IntStack::at(int i) const { return m_data[i]; }

void MinHeap::grow()
{
    int newCap = (m_capacity == 0) ? 32 : m_capacity * 2;
    HeapNode* next = new HeapNode[newCap];
    for (int i = 0; i < m_size; ++i)
        next[i] = m_data[i];
    delete[] m_data;
    m_data = next;
    m_capacity = newCap;
}

void MinHeap::siftUp(int idx)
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

void MinHeap::siftDown(int idx)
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

MinHeap::MinHeap() : m_data(nullptr), m_size(0), m_capacity(0) {}
MinHeap::~MinHeap() { delete[] m_data; }
bool MinHeap::empty() const { return m_size == 0; }

void MinHeap::push(int dist, int vertex, int extra)
{
    if (m_size == m_capacity)
        grow();
    m_data[m_size] = { dist, vertex, extra };
    siftUp(m_size);
    ++m_size;
}

HeapNode MinHeap::pop()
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

void UnionFind::init(int n)
{
    for (int i = 0; i < n && i < 16; ++i)
    {
        parent[i] = i;
        rankArr[i] = 0;
    }
}

int UnionFind::find(int x)
{
    if (parent[x] != x)
        parent[x] = find(parent[x]);
    return parent[x];
}

bool UnionFind::unite(int a, int b)
{
    int ra = find(a);
    int rb = find(b);
    if (ra == rb)
        return false;
    if (rankArr[ra] < rankArr[rb])
        parent[ra] = rb;
    else if (rankArr[ra] > rankArr[rb])
        parent[rb] = ra;
    else
    {
        parent[rb] = ra;
        ++rankArr[ra];
    }
    return true;
}

Graph::Graph()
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

Graph::~Graph() { clear(); }

void Graph::clear()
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

void Graph::init(int numVertices, int maxEdges)
{
    clear();
    vertexCapacity = numVertices;
    edgeCapacity = maxEdges;
    vertices = new GraphVertex[vertexCapacity];
    edges = new GraphEdge[edgeCapacity];
    adj = new IntArray[vertexCapacity];
    adjEdgeIdx = new IntArray[vertexCapacity];
}

void Graph::addVertex(int id, char label, float x, float y)
{
    if (vertexCount < vertexCapacity)
        vertices[vertexCount++] = { id, label, x, y };
}

void Graph::addEdge(int from, int to, int weight, int capacity, bool directed)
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

void StepList::grow()
{
    int newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
    TraversalStep* next = new TraversalStep[newCap];
    for (int i = 0; i < m_size; ++i)
        next[i] = m_data[i];
    delete[] m_data;
    m_data = next;
    m_capacity = newCap;
}

StepList::StepList() : m_data(nullptr), m_size(0), m_capacity(0) {}
StepList::~StepList() { delete[] m_data; }
void StepList::clear() { m_size = 0; }
int StepList::size() const { return m_size; }

void StepList::pushBack(const TraversalStep& s)
{
    if (m_size == m_capacity)
        grow();
    m_data[m_size++] = s;
}

const TraversalStep& StepList::operator[](int i) const { return m_data[i]; }

void RouteStepList::grow()
{
    int newCap = (m_capacity == 0) ? 16 : m_capacity * 2;
    RouteStep* next = new RouteStep[newCap];
    for (int i = 0; i < m_size; ++i)
        next[i] = m_data[i];
    delete[] m_data;
    m_data = next;
    m_capacity = newCap;
}

RouteStepList::RouteStepList() : m_data(nullptr), m_size(0), m_capacity(0) {}
RouteStepList::~RouteStepList() { delete[] m_data; }
void RouteStepList::clear() { m_size = 0; }
int RouteStepList::size() const { return m_size; }

void RouteStepList::pushBack(const RouteStep& s)
{
    if (m_size == m_capacity)
        grow();
    m_data[m_size++] = s;
}

const RouteStep& RouteStepList::operator[](int i) const { return m_data[i]; }
