#pragma once
#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <string>
#include <cmath>

constexpr int TOTAL_PARTS = 13;
constexpr int GRAPH_HISTORY_LEN = 240;

struct PartTransform {
    Vector3 defaultPos;
    float defaultRotX;
    float defaultRotY;
    float defaultRotZ;
    float defaultScale;

    Vector3 pos;
    float rotX;
    float rotY;
    float rotZ;
    float scale;

    float sensorRotX;
    float sensorRotY;
    float sensorRotZ;
};

struct MotionFrame {
    float timestamp;
    Vector3 angles[TOTAL_PARTS];
};

struct ResolutionOption {
    const char* label;
    int width;
    int height;
};

struct FpsOption {
    const char* label;
    int value;
};

struct FloatOption {
    const char* label;
    float value;
};

struct ThemeOption {
    const char* label;
    Color bgColor;
    Color gridColor;
};

enum class AppScreen {
    VIEWPORT_3D,
    MAP_2D,
    SETTINGS,
    RECORDER,
    CONNECT,
    JOINT_ACTIVITY
};

struct AppState {
    Font uiFont{};
    bool modelsDirFound = false;
    int loadedModelsCount = 0;
    bool shouldExitApp = false;

    AppScreen currentScreen = AppScreen::VIEWPORT_3D;

    // Timeline Scrubber & Trimming
    bool isPaused = false;
    bool isDraggingTimeline = false;
    float trimStartTime = 0.0f;
    float trimEndTime = 0.0f;

    // Simulator UDP Streaming
    bool udpStreamEnabled = false;
    int udpTargetPort = 9000;
    
    // System & Window Options
    ResolutionOption resolutions[4] = {
        { "1280 x 720 (HD)",      1280, 720  },
        { "1366 x 768",           1366, 768  },
        { "1600 x 900 (HD+)",     1600, 900  },
        { "1920 x 1080 (FullHD)", 1920, 1080 }
    };
    int selectedResolution = 0;

    FpsOption fpsOptions[4] = {
        { "30 FPS (Power Save)", 30  },
        { "60 FPS (Standard)",   60  },
        { "120 FPS (Smooth)",    120 },
        { "Unlimited (Max)",     0   }
    };
    int selectedFps = 1;

    const char* comPorts[10] = {
        "COM1", "COM2", "COM3", "COM4", "COM5",
        "COM6", "COM7", "COM8", "COM9", "COM10"
    };
    int selectedComPort = 2; // COM3

    int baudRates[4] = { 115200, 230400, 460800, 921600 };
    int selectedBaudRate = 0;

    bool showGroundGrid = true;
    bool showModelWireframe = true;

    FloatOption camSpeedOptions[4] = {
        { "0.5x (Precision)", 0.75f },
        { "1.0x (Standard)",  1.50f },
        { "2.0x (Fast)",      3.00f },
        { "3.5x (Turbo)",     5.25f }
    };
    int selectedCamSpeed = 1;

    FloatOption fovOptions[3] = {
        { "45 deg (Narrow)",   45.0f },
        { "60 deg (Standard)", 60.0f },
        { "75 deg (Wide)",     75.0f }
    };
    int selectedFov = 0;

    FloatOption smoothingOptions[4] = {
        { "0% (Raw Data)",     0.00f },
        { "25% (Low Filter)",  0.25f },
        { "50% (Balanced)",    0.50f },
        { "75% (High Smooth)", 0.75f }
    };
    int selectedSmoothing = 1;

    ThemeOption themes[4] = {
        { "Dark Gray (Default)", DARKGRAY,                    LIGHTGRAY },
        { "Pure Black (OLED)",   BLACK,                       DARKGRAY  },
        { "Blueprint CAD",       (Color){ 18, 42, 76, 255 },  SKYBLUE   },
        { "Light Studio",        (Color){ 215, 220, 225, 255 }, GRAY    }
    };
    int selectedTheme = 0;

    bool demoWaveMode = false;
    bool autoReconnectUart = true;
    bool showJointPivots = true;
    int activeSettingsDropdown = -1;

    // Keybinds
    int keyForward = KEY_UP;
    int keyBackward = KEY_DOWN;
    int keyLeft = KEY_LEFT;
    int keyRight = KEY_RIGHT;
    int keyUpCam = KEY_LEFT_SHIFT;
    int keyDownCam = KEY_LEFT_CONTROL;
    int waitingForKeyIndex = -1;

    // 3D Models & Skeleton Data
    Model models[TOTAL_PARTS]{};
    bool isLoaded[TOTAL_PARTS]{};

    const int parentIndex[TOTAL_PARTS] = {
        1, -1, 0, 2, 6, 1, 5, 1, 7, 8, 12, 1, 11
    };

    const char* partNames[TOTAL_PARTS] = {
        "Right Biceps", "Body (Root)", "Right Forearm", "Right Hand",
        "Right Foot", "Right Leg High", "Right Leg Low",
        "Left Biceps", "Left Forearm", "Left Hand",
        "Left Foot", "Left Leg High", "Left Leg Low"
    };

    const int dropdownOrder[TOTAL_PARTS] = {
        1, 0, 7, 2, 8, 3, 9, 5, 11, 6, 12, 4, 10
    };

    Color partColors[TOTAL_PARTS] = {
        RED, ORANGE, BLUE, SKYBLUE, GREEN, YELLOW, PURPLE,
        RED, BLUE, SKYBLUE, GREEN, YELLOW, PURPLE
    };

    PartTransform parts[TOTAL_PARTS] = {
        { {-12.4f, 1.6f, 5.2f},     0.0f, -90.0f, 0.0f, 0.05f,   {-12.4f, 1.6f, 5.2f},     0.0f, -90.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {11.8f, 66.0f, -5.0f},   90.0f,  -1.0f, 0.0f, 0.05f,   {11.8f, 66.0f, -5.0f},   90.0f,  -1.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {0.0f, -12.1f, 0.0f},     0.0f,  90.0f, 0.0f, 0.05f,   {0.0f, -12.1f, 0.0f},     0.0f,  90.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {-1.9f, -7.3f, 0.0f},     0.0f,  90.0f, 0.0f, 0.05f,   {-1.9f, -7.3f, 0.0f},     0.0f,  90.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {-0.6f, -6.6f, 9.8f},     0.0f,   2.0f, 0.0f, 0.05f,   {-0.6f, -6.6f, 9.8f},     0.0f,   2.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {-6.8f, -36.0f, 4.2f},   90.0f, 180.0f, 0.0f, 0.05f,   {-6.8f, -36.0f, 4.2f},   90.0f, 180.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {0.0f, -23.4f, -0.2f}, -270.0f,-180.0f, 0.0f, 0.05f,   {0.0f, -23.4f, -0.2f}, -270.0f,-180.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {13.0f, 1.4f, 5.0f},      0.0f,  90.0f, 0.0f, 0.05f,   {13.0f, 1.4f, 5.0f},      0.0f,  90.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {0.0f, -11.8f, 0.0f},     0.0f,   0.0f, 0.0f, 0.05f,   {0.0f, -11.8f, 0.0f},     0.0f,   0.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {-1.8f, -7.4f, 0.0f},     0.0f,  90.0f, 0.0f, 0.05f,   {-1.8f, -7.4f, 0.0f},     0.0f,  90.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {-1.4f, -6.4f, 10.0f},    0.0f,  -1.0f, 0.0f, 0.05f,   {-1.4f, -6.4f, 10.0f},    0.0f,  -1.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {6.4f, -36.0f, 4.6f},   -89.0f, 360.0f, 0.0f, 0.05f,   {6.4f, -36.0f, 4.6f},   -89.0f, 360.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f },
        { {-0.2f, -23.4f, -0.2f}, 270.0f,   0.0f, 0.0f, 0.05f,   {-0.2f, -23.4f, -0.2f}, 270.0f,   0.0f, 0.0f, 0.05f,   0.0f, 0.0f, 0.0f }
    };

    bool bodyConnected[TOTAL_PARTS]{};
    int selectedPart = -1;
    int hoveredPart3D = -1;

    // 3D Viewport Windows & Camera
    Camera3D camera{};
    bool showControlWindow = false;
    bool showKeybindsWindow = false;
    bool showHelpWindow = false;
    bool showDropdownList = false;
    bool cursorUnlocked = false;

    // Status & Connect State
    float statusMsgTimer = 0.0f;
    const char* statusMsgText = "";

    bool isHubConnected = false;
    int activeConnectDropdown = -1;
    float connectMsgTimer = 0.0f;
    std::string connectMsgText = "";

    // Joint Activity & Live Graph State
    std::vector<Vector3> jointAngleHistory[TOTAL_PARTS];
    int selectedGraphPart = 0;
    Vector3 prevSensorAngles[TOTAL_PARTS]{};
    float jointActivityLevel[TOTAL_PARTS]{};
    float minPitchSeen[TOTAL_PARTS]{};
    float maxPitchSeen[TOTAL_PARTS]{};

    // Motion Recorder State
    std::vector<MotionFrame> recordedFrames;
    std::string selectedRecordCsvPath = "hs1_motion_record.csv";
    bool isRecording = false;
    bool isPlaying = false;
    bool savedDemoStateBeforePlay = false;
    float recordStartTime = 0.0f;
    float playbackTime = 0.0f;
    float playbackSpeed = 1.0f;
    int playbackFrameIndex = 0;
    float recorderMsgTimer = 0.0f;
    std::string recorderMsgText = "";

    // Telemetry Metrics
    int telemetryPacketCounter = 0;
    float telemetryTimer = 0.0f;
    float measuredTelemetryHz = 0.0f;
    float measuredLatencyMs = 0.0f;
    double lastTelemetryTimestamp = 0.0;
};

// Pixel-crisp UI Text Helpers (replaces DrawText / MeasureText macros cleanly across modules)
inline void DrawUiText(const Font& font, const char* text, float x, float y, int fontSize, Color color) {
    DrawTextEx(font, text, (Vector2){ roundf(x), roundf(y) }, (float)fontSize, 1.0f, color);
}

inline int MeasureUiText(const Font& font, const char* text, int fontSize) {
    return (int)MeasureTextEx(font, text, (float)fontSize, 1.0f).x;
}