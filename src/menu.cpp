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

namespace
{
    const wchar_t* MENU_VIDEO_PATH =
        L"C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\menu.mp4";
    const char* MENU_IMAGE_PATH =
        "C:\\Users\\jensc\\repos\\escape-network\\The-Escape-Network\\src\\assets\\menu.png";

    constexpr unsigned int WINDOW_WIDTH = 1920u;
    constexpr unsigned int WINDOW_HEIGHT = 1080u;

    enum class MenuAction
    {
        CityMap,
        Settings,
        Exit
    };

    struct MenuButton
    {
        FloatRect bounds;
        RectangleShape highlightBox;
        MenuAction action;
        bool hovered;

        MenuButton()
            : bounds(),
              highlightBox(Vector2f(0.f, 0.f)),
              action(MenuAction::CityMap),
              hovered(false)
        {
        }
    };

    // Custom dynamic array implemented from scratch (no std::vector or std::algorithm).
    class ButtonList
    {
    private:
        MenuButton* m_data;
        size_t m_size;
        size_t m_capacity;

        void grow()
        {
            size_t newCapacity = (m_capacity == 0) ? 4 : m_capacity * 2;
            MenuButton* next = new MenuButton[newCapacity];
            for (size_t i = 0; i < m_size; ++i)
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

        size_t size() const { return m_size; }

        MenuButton& operator[](size_t index) { return m_data[index]; }
        const MenuButton& operator[](size_t index) const { return m_data[index]; }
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
            rgbaBuffer = new uint8_t[static_cast<size_t>(width) * height * 4];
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
                    const size_t pixelCount = static_cast<size_t>(width) * height;
                    const size_t expectedBytes = pixelCount * 4;
                    if (curLen >= expectedBytes)
                    {
                        for (size_t i = 0; i < pixelCount; ++i)
                        {
                            const size_t idx = i * 4;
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

    MenuButton createButton(float left, float top, float width, float height, MenuAction action)
    {
        MenuButton btn;
        btn.bounds = FloatRect({ left, top }, { width, height });
        btn.action = action;
        btn.hovered = false;

        // Outline color matched to the dark teal-cyan background of menu.png.
        btn.highlightBox.setPosition({ left, top });
        btn.highlightBox.setSize({ width, height });
        btn.highlightBox.setFillColor(Color(24, 42, 41, 0));
        btn.highlightBox.setOutlineColor(Color(48, 86, 83, 210));
        btn.highlightBox.setOutlineThickness(3.f);

        return btn;
    }

    void updateButtonVisuals(ButtonList& buttons, int selectedIndex)
    {
        const Color idleOutline(48, 86, 83, 210);
        const Color activeOutline(110, 168, 162, 255);
        const Color idleFill(24, 42, 41, 0);
        const Color activeFill(24, 42, 41, 75);

        for (size_t i = 0; i < buttons.size(); ++i)
        {
            const bool isActive = buttons[i].hovered || (static_cast<int>(i) == selectedIndex);
            buttons[i].highlightBox.setOutlineColor(isActive ? activeOutline : idleOutline);
            buttons[i].highlightBox.setOutlineThickness(isActive ? 4.f : 2.5f);
            buttons[i].highlightBox.setFillColor(isActive ? activeFill : idleFill);
        }
    }
}

int runMenu()
{
    RenderWindow window(
        VideoMode({ WINDOW_WIDTH, WINDOW_HEIGHT }),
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
        static_cast<float>(WINDOW_WIDTH) / static_cast<float>(videoPlayer.width),
        static_cast<float>(WINDOW_HEIGHT) / static_cast<float>(videoPlayer.height)
    });

    // Load menu.png to display once the intro video finishes.
    Texture menuTexture;
    if (!menuTexture.loadFromFile(MENU_IMAGE_PATH))
        return EXIT_FAILURE;

    Sprite menuSprite(menuTexture);
    const Vector2u texSize = menuTexture.getSize();
    if (texSize.x > 0 && texSize.y > 0)
    {
        menuSprite.setScale({
            static_cast<float>(WINDOW_WIDTH) / static_cast<float>(texSize.x),
            static_cast<float>(WINDOW_HEIGHT) / static_cast<float>(texSize.y)
        });
    }

    // Define the three button regions matching menu.png (1920x1080).
    ButtonList buttons;
    buttons.pushBack(createButton(1263.f, 225.f, 554.f, 157.f, MenuAction::CityMap));
    buttons.pushBack(createButton(1263.f, 501.f, 554.f, 176.f, MenuAction::Settings));
    buttons.pushBack(createButton(1262.f, 817.f, 555.f, 175.f, MenuAction::Exit));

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
                    for (size_t i = 0; i < buttons.size(); ++i)
                    {
                        buttons[i].hovered = buttons[i].bounds.contains(worldPos);
                        if (buttons[i].hovered)
                            selectedIndex = static_cast<int>(i);
                    }
                    updateButtonVisuals(buttons, selectedIndex);
                }
                else if (const auto* mousePressed = event->getIf<Event::MouseButtonPressed>())
                {
                    if (mousePressed->button == Mouse::Button::Left)
                    {
                        const Vector2f worldPos = window.mapPixelToCoords(mousePressed->position);
                        for (size_t i = 0; i < buttons.size(); ++i)
                        {
                            if (buttons[i].bounds.contains(worldPos))
                            {
                                if (buttons[i].action == MenuAction::CityMap)
                                {
                                    runMap(window);
                                    break;
                                }
                                else if (buttons[i].action == MenuAction::Exit)
                                {
                                    window.close();
                                }
                            }
                        }
                    }
                }
                else if (const auto* keyPressed = event->getIf<Event::KeyPressed>())
                {
                    const int count = static_cast<int>(buttons.size());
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
                        const MenuAction chosen = buttons[static_cast<size_t>(selectedIndex)].action;
                        if (chosen == MenuAction::CityMap)
                            runMap(window);
                        else if (chosen == MenuAction::Exit)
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
            for (size_t i = 0; i < buttons.size(); ++i)
                window.draw(buttons[i].highlightBox);
        }
        window.display();
    }

    return EXIT_SUCCESS;
}
