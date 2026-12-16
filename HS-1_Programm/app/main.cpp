#include "app_state.h"
#include "skeleton_kinematics.h"
#include "viewport_3d.h"
#include "ui_screens.h"
#include "udp_streamer.h"

int main() {
    AppState state;
    state.modelsDirFound = SetupPortableWorkingDirectory();

    for (int i = 0; i < TOTAL_PARTS; i++) {
        state.jointAngleHistory[i].resize(GRAPH_HISTORY_LEN, (Vector3){ 0.0f, 0.0f, 0.0f });
    }

    LoadProgramSettings(state);
    InitUdpStreamer();

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(state.resolutions[state.selectedResolution].width,
               state.resolutions[state.selectedResolution].height,
               "HS-1 Exoskeleton - Full Body Configurator");
    ApplyWindowResolution(state.resolutions[state.selectedResolution].width,
                          state.resolutions[state.selectedResolution].height);
    SetTargetFPS(state.fpsOptions[state.selectedFps].value);
    SetExitKey(KEY_NULL);

    state.uiFont = LoadCrispFont(16);
    LoadAllBodyModels(state);
    LoadExoskeletonConfig(state);

    state.camera.position = (Vector3){ 0.0f, 30.0f, 150.0f };
    state.camera.target = (Vector3){ 0.0f, 20.0f, 0.0f };
    state.camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    state.camera.fovy = state.fovOptions[state.selectedFov].value;
    state.camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose() && !state.shouldExitApp) {
        float dt = GetFrameTime();
        if (state.statusMsgTimer > 0.0f) state.statusMsgTimer -= dt;
        if (state.recorderMsgTimer > 0.0f) state.recorderMsgTimer -= dt;
        if (state.connectMsgTimer > 0.0f) state.connectMsgTimer -= dt;

        bool telemetryFrameArrived = false;

        // 1. Update Playback (with Pause & Timeline Scrubber support) or Demo Simulation
        if (!state.recordedFrames.empty() && (state.isPlaying || state.isPaused || state.isDraggingTimeline)) {
            float totalDuration = state.recordedFrames.back().timestamp;
            if (state.isPlaying && !state.isPaused && !state.isDraggingTimeline) {
                state.playbackTime += dt * state.playbackSpeed;
                if (totalDuration > 0.001f && state.playbackTime > totalDuration) {
                    state.playbackTime = fmodf(state.playbackTime, totalDuration);
                    state.playbackFrameIndex = 0;
                }
            }

            int targetIdx = 0;
            for (int f = 0; f < (int)state.recordedFrames.size(); f++) {
                if (state.recordedFrames[f].timestamp <= state.playbackTime) targetIdx = f;
                else break;
            }
            state.playbackFrameIndex = targetIdx;

            const MotionFrame& frame = state.recordedFrames[targetIdx];
            for (int i = 0; i < TOTAL_PARTS; i++) {
                state.parts[i].sensorRotX = frame.angles[i].x;
                state.parts[i].sensorRotY = frame.angles[i].y;
                state.parts[i].sensorRotZ = frame.angles[i].z;
            }
            telemetryFrameArrived = state.isPlaying && !state.isPaused;
        } else if (state.demoWaveMode) {
            float t = (float)GetTime() * 2.2f;
            float shoulderWave = sinf(t) * 25.0f;
            float elbowWave = (sinf(t - 0.6f) + 1.0f) * 20.0f;

            state.parts[0].sensorRotX = -shoulderWave;
            state.parts[2].sensorRotX = -elbowWave;
            state.parts[7].sensorRotX =  shoulderWave;
            state.parts[8].sensorRotX = -elbowWave;

            state.parts[5].sensorRotX  =  shoulderWave * 0.5f;
            state.parts[6].sensorRotX  =  fabsf(shoulderWave) * 0.6f;
            state.parts[11].sensorRotX = -shoulderWave * 0.5f;
            state.parts[12].sensorRotX =  fabsf(shoulderWave) * 0.6f;

            for (int i = 0; i < TOTAL_PARTS; i++) state.bodyConnected[i] = true;
            telemetryFrameArrived = true;
        }

        // Stream live joint angles to external simulator (MuJoCo / Unity / Blender) via UDP
        if (state.udpStreamEnabled) {
            SendSkeletonTelemetryUdp(state, state.udpTargetPort);
        }

        // 2. Update Joint Activity, Min/Max Peaks & Oscilloscope History
        for (int i = 0; i < TOTAL_PARTS; i++) {
            float dPitch = fabsf(state.parts[i].sensorRotX - state.prevSensorAngles[i].x);
            float dYaw   = fabsf(state.parts[i].sensorRotY - state.prevSensorAngles[i].y);
            float dRoll  = fabsf(state.parts[i].sensorRotZ - state.prevSensorAngles[i].z);
            float deltaSum = dPitch + dYaw + dRoll;

            state.jointActivityLevel[i] = (deltaSum > 0.05f)
                ? Clamp(state.jointActivityLevel[i] + deltaSum * 0.18f, 0.0f, 1.0f)
                : Clamp(state.jointActivityLevel[i] - dt * 1.8f, 0.0f, 1.0f);

            Vector3 curAngles = { state.parts[i].sensorRotX, state.parts[i].sensorRotY, state.parts[i].sensorRotZ };
            state.prevSensorAngles[i] = curAngles;

            state.jointAngleHistory[i].erase(state.jointAngleHistory[i].begin());
            state.jointAngleHistory[i].push_back(curAngles);

            if (state.parts[i].sensorRotX < state.minPitchSeen[i]) state.minPitchSeen[i] = state.parts[i].sensorRotX;
            if (state.parts[i].sensorRotX > state.maxPitchSeen[i]) state.maxPitchSeen[i] = state.parts[i].sensorRotX;
        }

        // 3. Telemetry Hz & Latency Calculation
        if (telemetryFrameArrived) {
            double now = GetTime();
            if (state.lastTelemetryTimestamp > 0.0) {
                float instantMs = (float)((now - state.lastTelemetryTimestamp) * 1000.0);
                state.measuredLatencyMs = (state.measuredLatencyMs <= 0.01f)
                    ? instantMs : (state.measuredLatencyMs * 0.85f + instantMs * 0.15f);
            }
            state.lastTelemetryTimestamp = now;
            state.telemetryPacketCounter++;
        }

        state.telemetryTimer += dt;
        if (state.telemetryTimer >= 0.5f) {
            state.measuredTelemetryHz = (float)state.telemetryPacketCounter / state.telemetryTimer;
            state.telemetryPacketCounter = 0;
            state.telemetryTimer = 0.0f;
            if (state.measuredTelemetryHz < 0.1f) {
                state.measuredLatencyMs = 0.0f;
                state.lastTelemetryTimestamp = 0.0;
            }
        }

        // 4. Record Frame if Active
        if (state.isRecording) {
            MotionFrame mf;
            mf.timestamp = (float)GetTime() - state.recordStartTime;
            for (int i = 0; i < TOTAL_PARTS; i++) {
                mf.angles[i] = (Vector3){ state.parts[i].sensorRotX, state.parts[i].sensorRotY, state.parts[i].sensorRotZ };
            }
            state.recordedFrames.push_back(mf);
        }

        // 5. Global Shortcuts & Camera Controls
        if (state.currentScreen == AppScreen::VIEWPORT_3D && IsKeyPressed(KEY_F1)) {
            state.showHelpWindow = !state.showHelpWindow;
            if (state.showHelpWindow) {
                state.showControlWindow = false;
                state.showKeybindsWindow = false;
                state.showDropdownList = false;
            }
        }

        if (IsKeyPressed(KEY_ESCAPE)) {
            if (state.showHelpWindow) {
                state.showHelpWindow = false;
            } else {
                state.cursorUnlocked = !state.cursorUnlocked;
                if (state.cursorUnlocked) EnableCursor();
                else DisableCursor();
            }
        }

        if (state.waitingForKeyIndex != -1) {
            int keyPressed = GetKeyPressed();
            if (keyPressed != 0) {
                if (state.waitingForKeyIndex == 0) state.keyForward = keyPressed;
                else if (state.waitingForKeyIndex == 1) state.keyBackward = keyPressed;
                else if (state.waitingForKeyIndex == 2) state.keyLeft = keyPressed;
                else if (state.waitingForKeyIndex == 3) state.keyRight = keyPressed;
                else if (state.waitingForKeyIndex == 4) state.keyUpCam = keyPressed;
                else if (state.waitingForKeyIndex == 5) state.keyDownCam = keyPressed;
                state.waitingForKeyIndex = -1;
            }
        }

        bool is3DActive = (state.currentScreen == AppScreen::VIEWPORT_3D || state.currentScreen == AppScreen::RECORDER);
        if (is3DActive && !state.showControlWindow && !state.showKeybindsWindow && !state.showHelpWindow && state.waitingForKeyIndex == -1) {
            float camSpeed = state.camSpeedOptions[state.selectedCamSpeed].value;
            Vector3 forward = { state.camera.target.x - state.camera.position.x, 0.0f, state.camera.target.z - state.camera.position.z };
            float forwardLen = sqrtf(forward.x * forward.x + forward.z * forward.z);
            if (forwardLen > 0.001f) { forward.x /= forwardLen; forward.z /= forwardLen; }
            Vector3 right = { -forward.z, 0.0f, forward.x };

            if (IsKeyDown(state.keyForward))  { state.camera.position.x += forward.x * camSpeed; state.camera.position.z += forward.z * camSpeed; state.camera.target.x += forward.x * camSpeed; state.camera.target.z += forward.z * camSpeed; }
            if (IsKeyDown(state.keyBackward)) { state.camera.position.x -= forward.x * camSpeed; state.camera.position.z -= forward.z * camSpeed; state.camera.target.x -= forward.x * camSpeed; state.camera.target.z -= forward.z * camSpeed; }
            if (IsKeyDown(state.keyLeft))     { state.camera.position.x -= right.x * camSpeed; state.camera.position.z -= right.z * camSpeed; state.camera.target.x -= right.x * camSpeed; state.camera.target.z -= right.z * camSpeed; }
            if (IsKeyDown(state.keyRight))    { state.camera.position.x += right.x * camSpeed; state.camera.position.z += right.z * camSpeed; state.camera.target.x += right.x * camSpeed; state.camera.target.z += right.z * camSpeed; }
            if (IsKeyDown(state.keyDownCam))  { state.camera.position.y -= camSpeed; state.camera.target.y -= camSpeed; }
            if (IsKeyDown(state.keyUpCam))    { state.camera.position.y += camSpeed; state.camera.target.y += camSpeed; }
        }

        if (is3DActive && !state.showHelpWindow && IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            UpdateCamera(&state.camera, CAMERA_FREE);
        }

        if (is3DActive && !state.showHelpWindow && IsKeyPressed(KEY_R)) {
            state.camera.position = (Vector3){ 0.0f, 30.0f, 150.0f };
            state.camera.target = (Vector3){ 0.0f, 20.0f, 0.0f };
        }

        if (state.currentScreen == AppScreen::VIEWPORT_3D && !state.showHelpWindow && state.selectedPart != -1) {
            if (IsKeyDown(KEY_KP_ADD) || IsKeyDown(KEY_EQUAL))      state.parts[state.selectedPart].scale += 0.001f;
            if (IsKeyDown(KEY_KP_SUBTRACT) || IsKeyDown(KEY_MINUS)) state.parts[state.selectedPart].scale -= 0.001f;
        }

        // 6. Render Active Screen
        Vector2 mousePos = GetMousePosition();
        BeginDrawing();
        ClearBackground(state.themes[state.selectedTheme].bgColor);

        switch (state.currentScreen) {
            case AppScreen::JOINT_ACTIVITY: DrawJointActivityScreen(state, mousePos); break;
            case AppScreen::CONNECT:        DrawConnectScreen(state, mousePos);       break;
            case AppScreen::SETTINGS:       DrawSettingsScreen(state, mousePos);      break;
            case AppScreen::RECORDER:       DrawRecorderScreen(state, mousePos);      break;
            case AppScreen::MAP_2D:         Draw2DMapScreen(state, mousePos);         break;
            case AppScreen::VIEWPORT_3D:
            default:                        DrawViewport3DScreen(state, mousePos);    break;
        }

        EndDrawing();
    }

    ShutdownUdpStreamer();
    if (state.uiFont.texture.id != GetFontDefault().texture.id) {
        UnloadFont(state.uiFont);
    }
    UnloadAllBodyModels(state);
    CloseWindow();
    return 0;
}