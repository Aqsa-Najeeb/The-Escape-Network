#include "GameCore.hpp"
#include <cmath>

using namespace std;
using namespace sf;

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

static void drawStarShape(RenderWindow& window, Vector2f center, float outerR, float innerR, Color fill, Color outline)
{
    ConvexShape star;
    star.setPointCount(10);
    const float pi = 3.14159265f;
    for (int i = 0; i < 10; ++i)
    {
        float r = (i % 2 == 0) ? outerR : innerR;
        float angle = -pi * 0.5f + static_cast<float>(i) * (pi / 5.f);
        star.setPoint(i, Vector2f(center.x + cosf(angle) * r, center.y + sinf(angle) * r));
    }
    star.setFillColor(fill);
    star.setOutlineColor(outline);
    star.setOutlineThickness(2.f);
    window.draw(star);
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

void drawRoundedBox(RenderWindow& window, FloatRect rect, float radius, Color fill, Color outline, float thickness)
{
    float r = radius;
    if (r > rect.size.x * 0.5f) r = rect.size.x * 0.5f;
    if (r > rect.size.y * 0.5f) r = rect.size.y * 0.5f;
    if (r < 0.f) r = 0.f;

    const int segs = 6;
    ConvexShape shape;
    shape.setPointCount(segs * 4);

    const float pi = 3.14159265f;
    const float cx[4] = {
        rect.position.x + rect.size.x - r,
        rect.position.x + rect.size.x - r,
        rect.position.x + r,
        rect.position.x + r
    };
    const float cy[4] = {
        rect.position.y + r,
        rect.position.y + rect.size.y - r,
        rect.position.y + rect.size.y - r,
        rect.position.y + r
    };
    const float startAngles[4] = { -pi * 0.5f, 0.f, pi * 0.5f, pi };

    int idx = 0;
    for (int c = 0; c < 4; ++c)
    {
        for (int s = 0; s < segs; ++s)
        {
            float a = startAngles[c] + (static_cast<float>(s) / static_cast<float>(segs - 1)) * (pi * 0.5f);
            shape.setPoint(idx++, Vector2f(cx[c] + cosf(a) * r, cy[c] + sinf(a) * r));
        }
    }

    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(thickness);
    window.draw(shape);
}

void drawHoverHighlight(RenderWindow& window, FloatRect rect, bool hovered, Color accent)
{
    float radius = (rect.size.y <= 42.f) ? 14.f : 12.f;
    drawRoundedBox(
        window,
        rect,
        radius,
        hovered ? Color(accent.r, accent.g, accent.b, 45) : Color(0, 0, 0, 0),
        hovered ? accent : Color(accent.r, accent.g, accent.b, 0),
        hovered ? 3.f : 0.f
    );
}

void drawPrescribedStatePanel(RenderWindow& window, const Font& font, const char* textContent)
{
    Text body(font, textContent, 19u);
    body.setFillColor(Color(225, 238, 248));
    body.setPosition({ 1462.f, 214.f });
    window.draw(body);
}

void drawHeatIndicator(RenderWindow& window, const Font& font, const ScoreManager& score)
{
    char buf[64];
    int p = 0;
    appendStrBuf(buf, p, 64, "Heat: ");
    appendIntBuf(buf, p, 64, score.currentHeat);
    appendCharBuf(buf, p, 64, '/');
    appendIntBuf(buf, p, 64, score.heatCapacity);
    appendStrBuf(buf, p, 64, "  |  Mistakes: ");
    appendIntBuf(buf, p, 64, score.currentMistakes);

    RectangleShape pill(Vector2f(270.f, 34.f));
    pill.setPosition({ 1135.f, 204.f });
    pill.setFillColor(Color(16, 26, 38, 215));
    pill.setOutlineColor(score.currentHeat > score.heatCapacity ? Color(235, 75, 75, 220) : Color(95, 175, 205, 190));
    pill.setOutlineThickness(1.5f);
    window.draw(pill);

    Text txt(font, buf, 16u);
    txt.setFillColor(score.currentHeat > score.heatCapacity ? Color(255, 140, 140) : Color(215, 235, 245));
    txt.setPosition({ 1148.f, 211.f });
    window.draw(txt);
}

void drawStarsOnPassScreen(RenderWindow& window, int stars)
{
    const float xs[3] = { 844.f, 959.f, 1074.f };
    const float y = 431.f;
    for (int i = 0; i < 3; ++i)
    {
        if (i < stars)
            drawStarShape(window, Vector2f(xs[i], y), 34.f, 15.f, Color(245, 200, 65), Color(255, 235, 140));
    }
}

void drawDropdownMenu(
    RenderWindow& window,
    const Font& font,
    FloatRect anchorRect,
    Vector2f mousePos,
    const char* const* labels,
    int count,
    Color bgIdle,
    Color bgHover,
    Color borderCol)
{
    for (int i = 0; i < count; ++i)
    {
        FloatRect itemRect(
            { anchorRect.position.x, anchorRect.position.y + anchorRect.size.y + i * 28.f },
            { anchorRect.size.x, 28.f }
        );
        RectangleShape row(itemRect.size);
        row.setPosition(itemRect.position);
        row.setFillColor(itemRect.contains(mousePos) ? bgHover : bgIdle);
        row.setOutlineColor(borderCol);
        row.setOutlineThickness(1.f);
        window.draw(row);

        Text optTxt(font, labels[i], 17u);
        optTxt.setFillColor(Color::White);
        optTxt.setPosition({ itemRect.position.x + 12.f, itemRect.position.y + 3.f });
        window.draw(optTxt);
    }
}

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
    const bool* greenEdges,
    const bool* redEdges,
    const int* nodeColors,
    const bool* redNodes,
    const int flowMatrix[16][16])
{
    for (int i = 0; i < g.edgeCount; ++i)
    {
        const GraphEdge& e = g.edges[i];
        Vector2f p1(g.vertices[e.from].x, g.vertices[e.from].y);
        Vector2f p2(g.vertices[e.to].x, g.vertices[e.to].y);
        Color edgeColor(125, 145, 165, 210);
        float thickness = 3.5f;
        int cueKind = 0;

        if (selectedVertex != -1 && !e.directed && (e.from == selectedVertex || e.to == selectedVertex))
        {
            edgeColor = Color(235, 195, 65, 255);
            thickness = 5.5f;
        }
        if (greenEdges != nullptr && greenEdges[i])
        {
            edgeColor = Color(65, 225, 130, 255);
            thickness = 6.f;
            cueKind = 1;
        }
        if (highlightPath != nullptr && isEdgeOnPath(*highlightPath, e.from, e.to))
        {
            edgeColor = Color(65, 225, 130, 255);
            thickness = 6.f;
            cueKind = 1;
        }
        if (redEdges != nullptr && redEdges[i])
        {
            edgeColor = Color(235, 75, 75, 255);
            thickness = 6.f;
            cueKind = 2;
        }
        if (highlightCycle &&
            ((e.from == cycleU && e.to == cycleV) || (e.from == cycleV && e.to == cycleU)))
        {
            edgeColor = Color(235, 75, 75, 255);
            thickness = 6.f;
            cueKind = 2;
        }
        if (routeStep != nullptr && routeStep->negCycleFound && routeStep->negEdgeIndex == i)
        {
            edgeColor = Color(235, 75, 75, 255);
            thickness = 6.f;
            cueKind = 2;
        }

        drawThickLine(window, p1, p2, thickness, edgeColor);
        if (e.directed)
            drawArrowHead(window, p1, p2, 34.f, edgeColor);

        if (showWeights || flowMatrix != nullptr || cueKind != 0)
        {
            char wBuf[24];
            int p = 0;
            if (flowMatrix != nullptr)
            {
                appendIntBuf(wBuf, p, 24, flowMatrix[e.from][e.to]);
                appendCharBuf(wBuf, p, 24, '/');
                appendIntBuf(wBuf, p, 24, e.capacity);
            }
            else if (showWeights)
            {
                appendIntBuf(wBuf, p, 24, e.weight);
            }
            if (cueKind == 1)
                appendStrBuf(wBuf, p, 24, showWeights || flowMatrix != nullptr ? " +" : "+");
            else if (cueKind == 2)
                appendStrBuf(wBuf, p, 24, showWeights || flowMatrix != nullptr ? " X" : "X");

            Vector2f mid((p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f);
            float bw = (flowMatrix != nullptr) ? 62.f : ((showWeights && cueKind != 0) ? 52.f : 36.f);
            RectangleShape badge(Vector2f(bw, 24.f));
            badge.setOrigin({ bw * 0.5f, 12.f });
            badge.setPosition(mid);
            badge.setFillColor(Color(14, 22, 34, 230));
            badge.setOutlineColor(cueKind == 1 ? Color(65, 225, 130, 230)
                : (cueKind == 2 || e.weight < 0 ? Color(235, 85, 85, 230) : Color(120, 175, 210, 200)));
            badge.setOutlineThickness(1.5f);
            window.draw(badge);

            Text wt(font, wBuf, 15u);
            wt.setFillColor(cueKind == 1 ? Color(140, 255, 180)
                : (cueKind == 2 || e.weight < 0 ? Color(255, 140, 140) : Color(235, 245, 255)));
            FloatRect tb = wt.getLocalBounds();
            wt.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
            wt.setPosition(mid);
            window.draw(wt);
        }
    }

    for (int i = 0; i < g.vertexCount; ++i)
    {
        const GraphVertex& v = g.vertices[i];
        Color fillColor(52, 60, 72, 245);
        Color outlineColor(150, 165, 180, 255);
        float ringThick = 3.5f;
        bool doubleRing = false;

        if (step != nullptr)
        {
            if (step->currentVertex == i)
            {
                fillColor = Color(185, 140, 30, 255);
                outlineColor = Color(255, 220, 90, 255);
                ringThick = 5.f;
                doubleRing = true;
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
                ringThick = 5.f;
                doubleRing = true;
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
        else if (nodeColors != nullptr)
        {
            if (nodeColors[i] == 0)
            {
                fillColor = Color(40, 105, 185, 255);
                outlineColor = Color(130, 200, 255, 255);
            }
            else if (nodeColors[i] == 1)
            {
                fillColor = Color(35, 145, 125, 255);
                outlineColor = Color(95, 235, 205, 255);
            }
        }

        if (highlightPath != nullptr && highlightPath->contains(i))
        {
            outlineColor = Color(65, 235, 130, 255);
            doubleRing = true;
        }

        if (i == selectedVertex)
        {
            outlineColor = Color(255, 215, 70, 255);
            ringThick = 5.f;
        }

        if (redNodes != nullptr && redNodes[i])
        {
            fillColor = Color(145, 40, 45, 255);
            outlineColor = Color(255, 110, 110, 255);
            doubleRing = true;
        }

        if (highlightCycle && (i == cycleU || i == cycleV))
        {
            outlineColor = Color(235, 75, 75, 255);
            doubleRing = true;
        }

        if (doubleRing)
        {
            CircleShape outer(38.f);
            outer.setOrigin({ 38.f, 38.f });
            outer.setPosition({ v.x, v.y });
            outer.setFillColor(Color(0, 0, 0, 0));
            outer.setOutlineColor(outlineColor);
            outer.setOutlineThickness(2.f);
            window.draw(outer);
        }

        CircleShape node(32.f);
        node.setOrigin({ 32.f, 32.f });
        node.setPosition({ v.x, v.y });
        node.setFillColor(fillColor);
        node.setOutlineColor(outlineColor);
        node.setOutlineThickness(ringThick);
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
