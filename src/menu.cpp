#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include "GameCore.hpp"

#include <cstdint>
#include <cstdlib>

using namespace std;
using namespace sf;

static const wchar_t* MENU_VIDEO_PATH =
    L"C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\menu.mp4";
static const char* MENU_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\menu.png";
static const char* SETTINGS_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\settings.png";
static const char* BG_MUSIC_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\bg.mp3";
static const char* MENU_FONT_PATH =
    "C:\\Windows\\Fonts\\segoeui.ttf";

static const unsigned int MENU_WINDOW_WIDTH = 1920u;
static const unsigned int MENU_WINDOW_HEIGHT = 1080u;

static const int ACTION_CITY_MAP = 0;
static const int ACTION_SETTINGS = 1;
static const int ACTION_EXIT = 2;

struct MenuButton
{
    FloatRect bounds;
    int action;
    bool hovered;

    MenuButton()
        : bounds(),
          action(ACTION_CITY_MAP),
          hovered(false)
    {
    }
};

class ButtonList
{
private:
    MenuButton* m_data;
    int m_size;
    int m_capacity;

    void grow()
    {
        int newCapacity = (m_capacity == 0) ? 4 : m_capacity * 2;
        MenuButton* next = new MenuButton[newCapacity];
        for (int i = 0; i < m_size; ++i)
            next[i] = m_data[i];
        delete[] m_data;
        m_data = next;
        m_capacity = newCapacity;
    }

public:
    ButtonList() : m_data(nullptr), m_size(0), m_capacity(0) {}
    ~ButtonList() { delete[] m_data; }

    ButtonList(const ButtonList&) = delete;
    ButtonList& operator=(const ButtonList&) = delete;

    void pushBack(const MenuButton& button)
    {
        if (m_size == m_capacity)
            grow();
        m_data[m_size++] = button;
    }

    int size() const { return m_size; }
    MenuButton& operator[](int index) { return m_data[index]; }
    const MenuButton& operator[](int index) const { return m_data[index]; }
};

struct VideoPlayer
{
    IMFSourceReader* reader = nullptr;
    uint8_t* rgbaBuffer = nullptr;
    unsigned int width = 0;
    unsigned int height = 0;
    double nextFrameTimeSec = 0.0;
    bool initialized = false;
    bool finished = false;
    bool comInitialized = false;
    bool mfInitialized = false;

    bool open(const wchar_t* path)
    {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (SUCCEEDED(hr) || hr == S_FALSE)
            comInitialized = true;

        if (FAILED(MFStartup(MF_VERSION)))
            return false;
        mfInitialized = true;

        IMFAttributes* attrs = nullptr;
        if (FAILED(MFCreateAttributes(&attrs, 1)))
            return false;

        attrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
        hr = MFCreateSourceReaderFromURL(path, attrs, &reader);
        attrs->Release();
        if (FAILED(hr) || !reader)
            return false;

        IMFMediaType* outType = nullptr;
        if (FAILED(MFCreateMediaType(&outType)))
            return false;

        outType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
        outType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
        hr = reader->SetCurrentMediaType(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
            nullptr,
            outType
        );
        outType->Release();
        if (FAILED(hr))
            return false;

        IMFMediaType* curType = nullptr;
        if (FAILED(reader->GetCurrentMediaType(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
            &curType)))
            return false;

        UINT32 w = 0;
        UINT32 h = 0;
        hr = MFGetAttributeSize(curType, MF_MT_FRAME_SIZE, &w, &h);
        curType->Release();
        if (FAILED(hr) || w == 0 || h == 0)
            return false;

        width = static_cast<unsigned int>(w);
        height = static_cast<unsigned int>(h);
        rgbaBuffer = new uint8_t[static_cast<unsigned long long>(width) * height * 4];
        initialized = true;
        return true;
    }

    bool readNextFrame(Texture& targetTexture)
    {
        if (!initialized || finished || !reader)
            return false;

        DWORD streamIdx = 0;
        DWORD flags = 0;
        LONGLONG timestamp = 0;
        IMFSample* sample = nullptr;

        HRESULT hr = reader->ReadSample(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
            0,
            &streamIdx,
            &flags,
            &timestamp,
            &sample
        );

        if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM))
        {
            if (sample)
                sample->Release();
            finished = true;
            return false;
        }

        if (!sample)
            return false;

        IMFMediaBuffer* buffer = nullptr;
        hr = sample->ConvertToContiguousBuffer(&buffer);
        if (SUCCEEDED(hr) && buffer)
        {
            BYTE* src = nullptr;
            DWORD curLen = 0;
            if (SUCCEEDED(buffer->Lock(&src, nullptr, &curLen)))
            {
                const unsigned int pixelCount = width * height;
                const unsigned int expectedBytes = pixelCount * 4;
                if (curLen >= expectedBytes)
                {
                    for (unsigned int i = 0; i < pixelCount; ++i)
                    {
                        const unsigned int idx = i * 4;
                        rgbaBuffer[idx + 0] = src[idx + 2];
                        rgbaBuffer[idx + 1] = src[idx + 1];
                        rgbaBuffer[idx + 2] = src[idx + 0];
                        rgbaBuffer[idx + 3] = 255;
                    }
                    targetTexture.update(rgbaBuffer);
                }
                buffer->Unlock();
            }
            buffer->Release();
        }

        sample->Release();
        nextFrameTimeSec = static_cast<double>(timestamp) / 10000000.0;
        return true;
    }

    void close()
    {
        if (reader)
        {
            reader->Release();
            reader = nullptr;
        }
        delete[] rgbaBuffer;
        rgbaBuffer = nullptr;
        if (mfInitialized)
        {
            MFShutdown();
            mfInitialized = false;
        }
        if (comInitialized)
        {
            CoUninitialize();
            comInitialized = false;
        }
        initialized = false;
    }

    ~VideoPlayer()
    {
        close();
    }
};

static MenuButton createButton(float left, float top, float width, float height, int action)
{
    MenuButton btn;
    btn.bounds = FloatRect({ left, top }, { width, height });
    btn.action = action;
    btn.hovered = false;
    return btn;
}

static void runSettings(
    RenderWindow& window,
    const Font& font,
    ScoreManager& score,
    Music& bgMusic,
    bool musicLoaded,
    bool& musicEnabled,
    float& musicVolume)
{
    Texture settingsTex;
    if (!settingsTex.loadFromFile(SETTINGS_IMAGE_PATH))
        return;

    Sprite bg(settingsTex);
    fitSpriteToWindow(bg, settingsTex);

    const FloatRect backRect({ 36.f, 18.f }, { 110.f, 92.f });
    const FloatRect musicToggleRect({ 732.f, 290.f }, { 266.f, 88.f });
    const FloatRect volumeBarRect({ 762.f, 500.f }, { 764.f, 38.f });
    const FloatRect unlockToggleRect({ 1260.f, 670.f }, { 266.f, 68.f });

    bool draggingVolume = false;
    Vector2f mousePos(0.f, 0.f);

    auto applyVolumeFromX = [&](float x)
    {
        float t = (x - volumeBarRect.position.x) / volumeBarRect.size.x;
        if (t < 0.f) t = 0.f;
        if (t > 1.f) t = 1.f;
        musicVolume = t * 100.f;
        if (musicLoaded)
            bgMusic.setVolume(musicVolume);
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
            else if (const auto* mm = event->getIf<Event::MouseMoved>())
            {
                mousePos = window.mapPixelToCoords(mm->position);
                if (draggingVolume)
                    applyVolumeFromX(mousePos.x);
            }
            else if (const auto* mp = event->getIf<Event::MouseButtonPressed>())
            {
                if (mp->button == Mouse::Button::Left)
                {
                    const Vector2f clickPos = window.mapPixelToCoords(mp->position);
                    mousePos = clickPos;
                    if (backRect.contains(clickPos))
                        return;
                    else if (musicToggleRect.contains(clickPos))
                    {
                        musicEnabled = !musicEnabled;
                        if (musicLoaded)
                        {
                            if (musicEnabled) bgMusic.play();
                            else bgMusic.pause();
                        }
                    }
                    else if (volumeBarRect.contains(clickPos))
                    {
                        draggingVolume = true;
                        applyVolumeFromX(clickPos.x);
                    }
                    else if (unlockToggleRect.contains(clickPos))
                    {
                        score.toggleUnlockAll();
                    }
                }
            }
            else if (const auto* mr = event->getIf<Event::MouseButtonReleased>())
            {
                if (mr->button == Mouse::Button::Left)
                    draggingVolume = false;
            }
            else if (const auto* kp = event->getIf<Event::KeyPressed>())
            {
                if (kp->code == Keyboard::Key::Escape)
                    return;
                else if (kp->code == Keyboard::Key::U)
                    score.toggleUnlockAll();
            }
        }

        window.clear();
        window.draw(bg);

        drawHoverHighlight(window, backRect, backRect.contains(mousePos), Color(255, 255, 255, 235));

        drawRoundedBox(
            window,
            musicToggleRect,
            8.f,
            musicEnabled ? Color(35, 185, 165, 85) : Color(165, 55, 85, 70),
            musicToggleRect.contains(mousePos) ? Color(240, 120, 195, 255) : Color(65, 215, 215, 220),
            musicToggleRect.contains(mousePos) ? 3.5f : 2.f
        );
        Text musTxt(font, musicEnabled ? "ON" : "OFF", 28u);
        musTxt.setFillColor(Color::White);
        FloatRect mtb = musTxt.getLocalBounds();
        musTxt.setOrigin({ mtb.position.x + mtb.size.x * 0.5f, mtb.position.y + mtb.size.y * 0.5f });
        musTxt.setPosition({ musicToggleRect.position.x + musicToggleRect.size.x * 0.5f, musicToggleRect.position.y + musicToggleRect.size.y * 0.5f });
        window.draw(musTxt);

        float volRatio = musicVolume / 100.f;
        FloatRect fillRect({ volumeBarRect.position.x + 2.f, volumeBarRect.position.y + 2.f }, { (volumeBarRect.size.x - 4.f) * volRatio, volumeBarRect.size.y - 4.f });
        if (fillRect.size.x > 4.f)
            drawRoundedBox(window, fillRect, 6.f, Color(55, 210, 205, 185), Color(235, 105, 185, 220), 1.5f);

        float thumbX = volumeBarRect.position.x + volumeBarRect.size.x * volRatio;
        CircleShape thumb(16.f);
        thumb.setOrigin({ 16.f, 16.f });
        thumb.setPosition({ thumbX, volumeBarRect.position.y + volumeBarRect.size.y * 0.5f });
        thumb.setFillColor(Color(240, 120, 195));
        thumb.setOutlineColor(Color(90, 240, 235));
        thumb.setOutlineThickness(2.5f);
        window.draw(thumb);

        char volBuf[16];
        int vp = 0;
        appendIntBuf(volBuf, vp, 16, static_cast<int>(musicVolume + 0.5f));
        appendCharBuf(volBuf, vp, 16, '%');
        Text volTxt(font, volBuf, 24u);
        volTxt.setFillColor(Color::White);
        volTxt.setPosition({ volumeBarRect.position.x + volumeBarRect.size.x + 22.f, volumeBarRect.position.y + 4.f });
        window.draw(volTxt);

        drawRoundedBox(
            window,
            unlockToggleRect,
            8.f,
            score.allUnlocked ? Color(45, 200, 130, 85) : Color(185, 70, 95, 70),
            unlockToggleRect.contains(mousePos) ? Color(240, 120, 195, 255) : Color(65, 215, 215, 220),
            unlockToggleRect.contains(mousePos) ? 3.5f : 2.f
        );
        Text unlTxt(font, score.allUnlocked ? "UNLOCKED" : "LOCKED", 24u);
        unlTxt.setFillColor(Color::White);
        FloatRect utb = unlTxt.getLocalBounds();
        unlTxt.setOrigin({ utb.position.x + utb.size.x * 0.5f, utb.position.y + utb.size.y * 0.5f });
        unlTxt.setPosition({ unlockToggleRect.position.x + unlockToggleRect.size.x * 0.5f, unlockToggleRect.position.y + unlockToggleRect.size.y * 0.5f });
        window.draw(unlTxt);

        window.display();
    }
}

int runMenu()
{
    RenderWindow window(
        VideoMode({ MENU_WINDOW_WIDTH, MENU_WINDOW_HEIGHT }),
        "The Escape Network",
        Style::Default
    );
    window.setVerticalSyncEnabled(true);

    Font uiFont;
    if (!uiFont.openFromFile(MENU_FONT_PATH))
        return EXIT_FAILURE;

    VideoPlayer videoPlayer;
    if (!videoPlayer.open(MENU_VIDEO_PATH))
        return EXIT_FAILURE;

    Texture videoTexture;
    if (!videoTexture.resize({ videoPlayer.width, videoPlayer.height }))
        return EXIT_FAILURE;

    Sprite videoSprite(videoTexture);
    videoSprite.setScale({
        static_cast<float>(MENU_WINDOW_WIDTH) / static_cast<float>(videoPlayer.width),
        static_cast<float>(MENU_WINDOW_HEIGHT) / static_cast<float>(videoPlayer.height)
    });

    Texture menuTexture;
    if (!menuTexture.loadFromFile(MENU_IMAGE_PATH))
        return EXIT_FAILURE;

    Sprite menuSprite(menuTexture);
    fitSpriteToWindow(menuSprite, menuTexture);

    Music bgMusic;
    bool musicLoaded = bgMusic.openFromFile(BG_MUSIC_PATH);
    bool musicEnabled = true;
    float musicVolume = 60.f;
    if (musicLoaded)
    {
        bgMusic.setLooping(true);
        bgMusic.setVolume(musicVolume);
        bgMusic.play();
    }

    ScoreManager score;
    score.init();

    ButtonList buttons;
    buttons.pushBack(createButton(1263.f, 225.f, 554.f, 157.f, ACTION_CITY_MAP));
    buttons.pushBack(createButton(1263.f, 501.f, 554.f, 176.f, ACTION_SETTINGS));
    buttons.pushBack(createButton(1262.f, 817.f, 555.f, 175.f, ACTION_EXIT));

    int selectedIndex = 0;
    bool showingImage = false;
    Clock playbackClock;
    videoPlayer.readNextFrame(videoTexture);

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<Event::Closed>())
            {
                window.close();
            }
            else if (showingImage)
            {
                if (const auto* mouseMoved = event->getIf<Event::MouseMoved>())
                {
                    const Vector2f worldPos = window.mapPixelToCoords(mouseMoved->position);
                    for (int i = 0; i < buttons.size(); ++i)
                    {
                        buttons[i].hovered = buttons[i].bounds.contains(worldPos);
                        if (buttons[i].hovered)
                            selectedIndex = i;
                    }
                }
                else if (const auto* mousePressed = event->getIf<Event::MouseButtonPressed>())
                {
                    if (mousePressed->button == Mouse::Button::Left)
                    {
                        const Vector2f worldPos = window.mapPixelToCoords(mousePressed->position);
                        for (int i = 0; i < buttons.size(); ++i)
                        {
                            if (buttons[i].bounds.contains(worldPos))
                            {
                                if (buttons[i].action == ACTION_CITY_MAP)
                                {
                                    runMap(window, score);
                                    break;
                                }
                                else if (buttons[i].action == ACTION_SETTINGS)
                                {
                                    runSettings(window, uiFont, score, bgMusic, musicLoaded, musicEnabled, musicVolume);
                                    break;
                                }
                                else if (buttons[i].action == ACTION_EXIT)
                                {
                                    window.close();
                                }
                            }
                        }
                    }
                }
                else if (const auto* keyPressed = event->getIf<Event::KeyPressed>())
                {
                    const int count = buttons.size();
                    if (keyPressed->code == Keyboard::Key::Up)
                    {
                        selectedIndex = (selectedIndex - 1 + count) % count;
                    }
                    else if (keyPressed->code == Keyboard::Key::Down)
                    {
                        selectedIndex = (selectedIndex + 1) % count;
                    }
                    else if (keyPressed->code == Keyboard::Key::Enter)
                    {
                        const int chosen = buttons[selectedIndex].action;
                        if (chosen == ACTION_CITY_MAP)
                            runMap(window, score);
                        else if (chosen == ACTION_SETTINGS)
                            runSettings(window, uiFont, score, bgMusic, musicLoaded, musicEnabled, musicVolume);
                        else if (chosen == ACTION_EXIT)
                            window.close();
                    }
                }
            }
        }

        if (!showingImage)
        {
            const double elapsedSec = static_cast<double>(playbackClock.getElapsedTime().asSeconds());
            while (!videoPlayer.finished && elapsedSec >= videoPlayer.nextFrameTimeSec)
            {
                if (!videoPlayer.readNextFrame(videoTexture))
                    break;
            }
            if (videoPlayer.finished)
            {
                videoPlayer.close();
                showingImage = true;
            }
        }

        window.clear();
        if (!showingImage)
        {
            window.draw(videoSprite);
        }
        else
        {
            window.draw(menuSprite);
            const Color idleOutline(48, 86, 83, 210);
            const Color activeOutline(110, 168, 162, 255);
            const Color idleFill(24, 42, 41, 0);
            const Color activeFill(24, 42, 41, 75);
            for (int i = 0; i < buttons.size(); ++i)
            {
                const bool isActive = buttons[i].hovered || (i == selectedIndex);
                drawRoundedBox(
                    window,
                    buttons[i].bounds,
                    14.f,
                    isActive ? activeFill : idleFill,
                    isActive ? activeOutline : idleOutline,
                    isActive ? 4.f : 2.5f
                );
            }
        }
        window.display();
    }

    return EXIT_SUCCESS;
}
