#include <SFML/Graphics.hpp>

#include <cstdlib>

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

    constexpr unsigned int WINDOW_WIDTH = 1920u;
    constexpr unsigned int WINDOW_HEIGHT = 1080u;

    enum class MapScreen
    {
        CityMap = 0,
        Act1 = 1,
        Act2 = 2,
        Act3 = 3,
        Act4 = 4,
        Act5 = 5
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

    // Custom dynamic array implemented from scratch (no std::vector or std::algorithm).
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
            {
                next[i] = m_data[i];
            }
            delete[] m_data;
            m_data = next;
            m_capacity = newCapacity;
        }

    public:
        HotspotList() : m_data(nullptr), m_size(0), m_capacity(0) {}

        ~HotspotList()
        {
            delete[] m_data;
        }

        HotspotList(const HotspotList&) = delete;
        HotspotList& operator=(const HotspotList&) = delete;

        void clear()
        {
            m_size = 0;
        }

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

            for (size_t i = 0; i < hotspots.size(); ++i)
            {
                const bool active = hotspots[i].hovered || (static_cast<int>(i) == selectedIndex);
                hotspots[i].highlightBox.setOutlineColor(active ? activeOutline : idleOutline);
                hotspots[i].highlightBox.setOutlineThickness(active ? 5.f : 2.f);
                hotspots[i].highlightBox.setFillColor(active ? activeFill : idleFill);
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
            // Five green box regions on map.png (1920x1080).
            hotspots.pushBack(makeHotspot(302.f, 98.f, 300.f, 432.f, HotspotKind::ActBox, 1));
            hotspots.pushBack(makeHotspot(166.f, 650.f, 453.f, 291.f, HotspotKind::ActBox, 2));
            hotspots.pushBack(makeHotspot(550.f, 611.f, 375.f, 258.f, HotspotKind::ActBox, 3));
            hotspots.pushBack(makeHotspot(1056.f, 616.f, 291.f, 249.f, HotspotKind::ActBox, 4));
            hotspots.pushBack(makeHotspot(966.f, 225.f, 495.f, 318.f, HotspotKind::ActBox, 5));
        }
        else
        {
            // Back arrow in top-left and two mission panels on act1.png - act5.png (1920x1080).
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
}

void runMap(RenderWindow& window)
{
    Texture mapTexture;
    if (!mapTexture.loadFromFile(MAP_IMAGE_PATH))
        return;

    Texture actTextures[5];
    for (int i = 0; i < 5; ++i)
    {
        if (!actTextures[i].loadFromFile(ACT_IMAGE_PATHS[i]))
            return;
    }

    Sprite backgroundSprite(mapTexture);
    fitSpriteToWindow(backgroundSprite, mapTexture);

    MapScreen currentScreen = MapScreen::CityMap;
    HotspotList hotspots;
    populateHotspots(hotspots, currentScreen);

    int selectedIndex = -1;
    updateHotspotVisuals(hotspots, currentScreen, selectedIndex);

    auto switchScreen = [&](MapScreen nextScreen)
    {
        currentScreen = nextScreen;
        if (currentScreen == MapScreen::CityMap)
        {
            backgroundSprite.setTexture(mapTexture, true);
            fitSpriteToWindow(backgroundSprite, mapTexture);
        }
        else
        {
            const int actIdx = static_cast<int>(currentScreen) - 1;
            backgroundSprite.setTexture(actTextures[actIdx], true);
            fitSpriteToWindow(backgroundSprite, actTextures[actIdx]);
        }
        populateHotspots(hotspots, currentScreen);
        selectedIndex = -1;
        updateHotspotVisuals(hotspots, currentScreen, selectedIndex);
    };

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
                const Vector2f worldPos = window.mapPixelToCoords(mouseMoved->position);
                selectedIndex = -1;
                for (size_t i = 0; i < hotspots.size(); ++i)
                {
                    hotspots[i].hovered = hotspots[i].bounds.contains(worldPos);
                    if (hotspots[i].hovered)
                        selectedIndex = static_cast<int>(i);
                }
                updateHotspotVisuals(hotspots, currentScreen, selectedIndex);
            }
            else if (const auto* mousePressed = event->getIf<Event::MouseButtonPressed>())
            {
                if (mousePressed->button == Mouse::Button::Left)
                {
                    const Vector2f worldPos = window.mapPixelToCoords(mousePressed->position);
                    for (size_t i = 0; i < hotspots.size(); ++i)
                    {
                        if (hotspots[i].bounds.contains(worldPos))
                        {
                            if (hotspots[i].kind == HotspotKind::ActBox)
                            {
                                switchScreen(static_cast<MapScreen>(hotspots[i].targetAct));
                                break;
                            }
                            else if (hotspots[i].kind == HotspotKind::BackArrow)
                            {
                                switchScreen(MapScreen::CityMap);
                                break;
                            }
                        }
                    }
                }
            }
            else if (const auto* keyPressed = event->getIf<Event::KeyPressed>())
            {
                if (keyPressed->code == Keyboard::Key::Escape || keyPressed->code == Keyboard::Key::Backspace)
                {
                    if (currentScreen == MapScreen::CityMap)
                    {
                        return;
                    }
                    else
                    {
                        switchScreen(MapScreen::CityMap);
                    }
                }
                else if (keyPressed->code == Keyboard::Key::Up || keyPressed->code == Keyboard::Key::Left)
                {
                    const int count = static_cast<int>(hotspots.size());
                    if (count > 0)
                    {
                        selectedIndex = (selectedIndex <= 0) ? (count - 1) : (selectedIndex - 1);
                        updateHotspotVisuals(hotspots, currentScreen, selectedIndex);
                    }
                }
                else if (keyPressed->code == Keyboard::Key::Down || keyPressed->code == Keyboard::Key::Right)
                {
                    const int count = static_cast<int>(hotspots.size());
                    if (count > 0)
                    {
                        selectedIndex = (selectedIndex + 1) % count;
                        updateHotspotVisuals(hotspots, currentScreen, selectedIndex);
                    }
                }
                else if (keyPressed->code == Keyboard::Key::Enter)
                {
                    if (selectedIndex >= 0 && static_cast<size_t>(selectedIndex) < hotspots.size())
                    {
                        const Hotspot& chosen = hotspots[static_cast<size_t>(selectedIndex)];
                        if (chosen.kind == HotspotKind::ActBox)
                            switchScreen(static_cast<MapScreen>(chosen.targetAct));
                        else if (chosen.kind == HotspotKind::BackArrow)
                            switchScreen(MapScreen::CityMap);
                    }
                }
            }
        }

        window.clear();
        window.draw(backgroundSprite);
        for (size_t i = 0; i < hotspots.size(); ++i)
            window.draw(hotspots[i].highlightBox);
        window.display();
    }
}
