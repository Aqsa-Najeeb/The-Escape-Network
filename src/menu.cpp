#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <cstdlib>

using namespace std;
using namespace sf;

void runMap(RenderWindow& window);

static const wchar_t* MENU_VIDEO_PATH =
    L"C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\menu.mp4";
static const char* MENU_IMAGE_PATH =
    "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\menu.png";

static const unsigned int MENU_WINDOW_WIDTH = 1920u;
static const unsigned int MENU_WINDOW_HEIGHT = 1080u;

static const int ACTION_CITY_MAP = 0;
static const int ACTION_SETTINGS = 1;
static const int ACTION_EXIT = 2;

struct MenuButton
{
    FloatRect bounds;
    RectangleShape highlightBox;
    int action;
    bool hovered;

    MenuButton()
        : bounds(),
          highlightBox(Vector2f(0.f, 0.f)),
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
        {
            next[i] = m_data[i];
        }
        delete[] m_data;
        m_data = next;
        m_capacity = newCapacity;
    }

public:
    ButtonList() : m_data(nullptr), m_size(0), m_capacity(0) {}

    ~ButtonList()
    {
        delete[] m_data;
    }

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

    btn.highlightBox.setPosition({ left, top });
    btn.highlightBox.setSize({ width, height });
    btn.highlightBox.setFillColor(Color(24, 42, 41, 0));
    btn.highlightBox.setOutlineColor(Color(48, 86, 83, 210));
    btn.highlightBox.setOutlineThickness(3.f);

    return btn;
}

static void updateButtonVisuals(ButtonList& buttons, int selectedIndex)
{
    const Color idleOutline(48, 86, 83, 210);
    const Color activeOutline(110, 168, 162, 255);
    const Color idleFill(24, 42, 41, 0);
    const Color activeFill(24, 42, 41, 75);

    for (int i = 0; i < buttons.size(); ++i)
    {
        const bool isActive = buttons[i].hovered || (i == selectedIndex);
        buttons[i].highlightBox.setOutlineColor(isActive ? activeOutline : idleOutline);
        buttons[i].highlightBox.setOutlineThickness(isActive ? 4.f : 2.5f);
        buttons[i].highlightBox.setFillColor(isActive ? activeFill : idleFill);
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
    const Vector2u texSize = menuTexture.getSize();
    if (texSize.x > 0 && texSize.y > 0)
    {
        menuSprite.setScale({
            static_cast<float>(MENU_WINDOW_WIDTH) / static_cast<float>(texSize.x),
            static_cast<float>(MENU_WINDOW_HEIGHT) / static_cast<float>(texSize.y)
        });
    }

    ButtonList buttons;
    buttons.pushBack(createButton(1263.f, 225.f, 554.f, 157.f, ACTION_CITY_MAP));
    buttons.pushBack(createButton(1263.f, 501.f, 554.f, 176.f, ACTION_SETTINGS));
    buttons.pushBack(createButton(1262.f, 817.f, 555.f, 175.f, ACTION_EXIT));

    int selectedIndex = 0;
    updateButtonVisuals(buttons, selectedIndex);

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
                    updateButtonVisuals(buttons, selectedIndex);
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
                                    runMap(window);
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
                        updateButtonVisuals(buttons, selectedIndex);
                    }
                    else if (keyPressed->code == Keyboard::Key::Down)
                    {
                        selectedIndex = (selectedIndex + 1) % count;
                        updateButtonVisuals(buttons, selectedIndex);
                    }
                    else if (keyPressed->code == Keyboard::Key::Enter)
                    {
                        const int chosen = buttons[selectedIndex].action;
                        if (chosen == ACTION_CITY_MAP)
                            runMap(window);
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
            for (int i = 0; i < buttons.size(); ++i)
                window.draw(buttons[i].highlightBox);
        }
        window.display();
    }

    return EXIT_SUCCESS;
}
