#include "viewport_3d.h"
#include "skeleton_kinematics.h"
#include "rlgl.h"

void DrawViewport3DScreen(AppState& state, Vector2 mousePos) {
    Font f = state.uiFont;
    bool uiClickConsumed = false;

    Color hudTextColor = (state.selectedTheme == 3) ? BLACK : RAYWHITE;
    Color hudSubColor  = (state.selectedTheme == 3) ? DARKGRAY : LIGHTGRAY;

    Matrix jointMatrices[TOTAL_PARTS];
    Matrix worldMatrices[TOTAL_PARTS];
    for (int i = 0; i < TOTAL_PARTS; i++) {
        jointMatrices[i] = GetPartJointMatrix(i, state);
        worldMatrices[i] = GetPartWorldMatrix(i, state);
    }

    // 1. Process open Part dropdown first
    if (state.showControlWindow && state.showDropdownList && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Rectangle winRect = { (float)GetScreenWidth() - 320, 310, 300, 390 };
        for (int row = 0; row < TOTAL_PARTS; row++) {
            int partIdx = state.dropdownOrder[row];
            Rectangle itemRect = { winRect.x + 15, winRect.y + 75 + (float)(row * 20), 270, 20 };
            if (CheckCollisionPointRec(mousePos, itemRect)) {
                state.selectedPart = (state.selectedPart == partIdx) ? -1 : partIdx;
                if (state.selectedPart != -1) state.selectedGraphPart = state.selectedPart;
                break;
            }
        }
        state.showDropdownList = false;
        uiClickConsumed = true;
    }

    bool canInteract3D = (!uiClickConsumed && !state.showDropdownList && !state.showHelpWindow);

    Rectangle topMenuArea   = { (float)GetScreenWidth() - 190, 0, 190, 306 };
    Rectangle controlWinBox = { (float)GetScreenWidth() - 320, 310, 300, 390 };
    Rectangle keybindWinBox = { (float)GetScreenWidth() - 320, 310, 300, 310 };
    Rectangle btnTo2DBox    = { (float)GetScreenWidth() / 2.0f - 110, (float)GetScreenHeight() - 60, 220, 40 };
    Rectangle btnExitBox    = { (float)GetScreenWidth() - 130, (float)GetScreenHeight() - 55, 110, 35 };

    bool pointerOverUI = CheckCollisionPointRec(mousePos, topMenuArea) ||
                         CheckCollisionPointRec(mousePos, btnTo2DBox) ||
                         CheckCollisionPointRec(mousePos, btnExitBox) ||
                         (state.showControlWindow && CheckCollisionPointRec(mousePos, controlWinBox)) ||
                         (state.showKeybindsWindow && CheckCollisionPointRec(mousePos, keybindWinBox));

    // 3D Mouse Raycast Picking
    state.hoveredPart3D = -1;
    if (canInteract3D && !pointerOverUI) {
        Ray pickRay = GetMouseRay(mousePos, state.camera);
        float closestDist = 1e30f;

        for (int i = 0; i < TOTAL_PARTS; i++) {
            if (!state.isLoaded[i] || state.models[i].meshCount == 0) continue;
            Matrix meshTransform = MatrixMultiply(MatrixScale(state.parts[i].scale, state.parts[i].scale, state.parts[i].scale), worldMatrices[i]);
            RayCollision hit = GetRayCollisionMesh(pickRay, state.models[i].meshes[0], meshTransform);
            if (hit.hit && hit.distance < closestDist) {
                closestDist = hit.distance;
                state.hoveredPart3D = i;
            }
        }

        if (state.hoveredPart3D != -1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (state.selectedPart == state.hoveredPart3D) {
                state.selectedPart = -1;
            } else {
                state.selectedPart = state.hoveredPart3D;
                state.selectedGraphPart = state.selectedPart;
            }
            uiClickConsumed = true;
        }
    }

    BeginMode3D(state.camera);
        if (state.showGroundGrid) DrawGrid(50, 10.0f);

        for (int i = 0; i < TOTAL_PARTS; i++) {
            Vector3 jointPos = { jointMatrices[i].m12, jointMatrices[i].m13, jointMatrices[i].m14 };
            int pIdx = state.parentIndex[i];
            if (pIdx != -1 && state.showJointPivots) {
                Vector3 parentJointPos = { jointMatrices[pIdx].m12, jointMatrices[pIdx].m13, jointMatrices[pIdx].m14 };
                DrawLine3D(parentJointPos, jointPos, YELLOW);
                DrawSphere(jointPos, (i == state.selectedPart) ? 0.9f : 0.5f, (i == state.selectedPart) ? LIME : WHITE);
            }

            if (state.isLoaded[i]) {
                rlPushMatrix();
                    rlMultMatrixf(MatrixToFloat(worldMatrices[i]));
                    DrawModel(state.models[i], (Vector3){0, 0, 0}, state.parts[i].scale, state.partColors[i]);
                    if (i == state.selectedPart) {
                        DrawModelWires(state.models[i], (Vector3){0, 0, 0}, state.parts[i].scale, LIME);
                    } else if (i == state.hoveredPart3D) {
                        DrawModelWires(state.models[i], (Vector3){0, 0, 0}, state.parts[i].scale, GOLD);
                    } else if (state.showModelWireframe) {
                        DrawModelWires(state.models[i], (Vector3){0, 0, 0}, state.parts[i].scale, BLACK);
                    }
                rlPopMatrix();
            }
        }
    EndMode3D();

    int connectedNodesCount = 0;
    for (int i = 0; i < TOTAL_PARTS; i++) if (state.bodyConnected[i]) connectedNodesCount++;

    DrawUiText(f, "HS-1 Exoskeleton - Hierarchical Kinematic Configurator", 10, 10, 21, hudTextColor);
    DrawUiText(f, TextFormat("%s @ %i baud | Mode: %s | Nodes: %i/13",
        state.comPorts[state.selectedComPort], state.baudRates[state.selectedBaudRate],
        state.demoWaveMode ? "DEMO" : "UART", connectedNodesCount), 10, 36, 15, hudSubColor);

    Color rateColor = (state.measuredTelemetryHz >= 50.0f) ? LIME : ((state.measuredTelemetryHz > 0.1f) ? YELLOW : hudSubColor);
    DrawUiText(f, TextFormat("Telemetry Rate: %.0f Hz | Frame Delta: %.1f ms | Click 3D part to toggle select",
        state.measuredTelemetryHz, state.measuredLatencyMs), 10, 58, 14, rateColor);

    if (!state.modelsDirFound || state.loadedModelsCount == 0) {
        DrawRectangle(10, 82, 490, 26, MAROON);
        DrawRectangleLines(10, 82, 490, 26, RED);
        DrawUiText(f, "WARNING: 'Models/' folder not found next to HS1_App.exe!", 20, 88, 14, RAYWHITE);
    }

    // Bottom Center: 2D Map
    Rectangle btnTo2D = { (float)GetScreenWidth() / 2.0f - 110, (float)GetScreenHeight() - 60, 220, 40 };
    bool btn2DHover = canInteract3D && CheckCollisionPointRec(mousePos, btnTo2D);
    DrawRectangleRec(btnTo2D, btn2DHover ? SKYBLUE : BLUE);
    DrawRectangleLines((int)btnTo2D.x, (int)btnTo2D.y, (int)btnTo2D.width, (int)btnTo2D.height, BLACK);
    int map2dW = MeasureUiText(f, "Open 2D Body Map", 15);
    DrawUiText(f, "Open 2D Body Map", btnTo2D.x + (btnTo2D.width - map2dW) / 2.0f, btnTo2D.y + 12, 15, RAYWHITE);
    if (canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btn2DHover) {
        state.currentScreen = AppScreen::MAP_2D;
        state.showControlWindow = false; state.showKeybindsWindow = false; state.showHelpWindow = false;
    }

    // Bottom Right: Exit
    Rectangle btnExitApp = { (float)GetScreenWidth() - 130, (float)GetScreenHeight() - 55, 110, 35 };
    bool btnExitHover = canInteract3D && CheckCollisionPointRec(mousePos, btnExitApp);
    DrawRectangleRec(btnExitApp, btnExitHover ? RED : MAROON);
    DrawRectangleLines((int)btnExitApp.x, (int)btnExitApp.y, (int)btnExitApp.width, (int)btnExitApp.height, RAYWHITE);
    int exitTxtW = MeasureUiText(f, "Exit [X]", 15);
    DrawUiText(f, "Exit [X]", btnExitApp.x + (btnExitApp.width - exitTxtW) / 2.0f, btnExitApp.y + 10, 15, RAYWHITE);
    if (canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnExitHover) state.shouldExitApp = true;

    // Top Right Menu Stack
    auto DrawTopMenuBtn = [&](float y, float h, const char* label, int fontSize, Color baseCol, Color hoverCol, Color textCol) {
        Rectangle r = { (float)GetScreenWidth() - 180, y, 170, h };
        bool hover = canInteract3D && CheckCollisionPointRec(mousePos, r);
        DrawRectangleRec(r, hover ? hoverCol : baseCol);
        DrawRectangleLines((int)r.x, (int)r.y, (int)r.width, (int)r.height, BLACK);
        int tw = MeasureUiText(f, label, fontSize);
        DrawUiText(f, label, r.x + (r.width - tw) / 2.0f, r.y + (h - fontSize) / 2.0f, fontSize, textCol);
        return (canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover);
    };

    if (DrawTopMenuBtn(10, 30, "Part Controls", 15, GRAY, LIGHTGRAY, BLACK)) {
        state.showControlWindow = !state.showControlWindow;
        state.showKeybindsWindow = false; state.showHelpWindow = false; state.showDropdownList = false;
    }
    if (DrawTopMenuBtn(50, 30, "Keybinds Setup", 15, GRAY, LIGHTGRAY, BLACK)) {
        state.showKeybindsWindow = !state.showKeybindsWindow;
        state.showControlWindow = false; state.showHelpWindow = false;
    }
    if (DrawTopMenuBtn(90, 30, "Programm Settings", 15, GRAY, LIGHTGRAY, BLACK)) {
        state.currentScreen = AppScreen::SETTINGS;
        state.showControlWindow = false; state.showKeybindsWindow = false; state.showHelpWindow = false; state.showDropdownList = false;
    }
    if (DrawTopMenuBtn(130, 26, state.showJointPivots ? "Skeleton Bones: ON" : "Skeleton Bones: OFF", 13,
                       state.showJointPivots ? ORANGE : DARKGRAY, state.showJointPivots ? GOLD : GRAY,
                       state.showJointPivots ? BLACK : RAYWHITE)) {
        state.showJointPivots = !state.showJointPivots;
    }
    if (DrawTopMenuBtn(164, 28, "Help [F1]", 14, state.showHelpWindow ? SKYBLUE : BLUE, LIGHTGRAY,
                       state.showHelpWindow ? BLACK : RAYWHITE)) {
        state.showHelpWindow = !state.showHelpWindow;
        if (state.showHelpWindow) { state.showControlWindow = false; state.showKeybindsWindow = false; state.showDropdownList = false; }
    }
    if (DrawTopMenuBtn(200, 28, state.isHubConnected ? "Connect [ON]" : "Connect", 14,
                       state.isHubConnected ? GREEN : DARKGREEN, state.isHubConnected ? LIME : GREEN,
                       state.isHubConnected ? BLACK : RAYWHITE)) {
        state.currentScreen = AppScreen::CONNECT;
        state.showControlWindow = false; state.showKeybindsWindow = false; state.showHelpWindow = false; state.showDropdownList = false;
    }
    if (DrawTopMenuBtn(236, 28, "Motion Recorder", 14, MAROON, RED, RAYWHITE)) {
        state.currentScreen = AppScreen::RECORDER;
        state.showControlWindow = false; state.showKeybindsWindow = false; state.showHelpWindow = false; state.showDropdownList = false;
    }
    if (DrawTopMenuBtn(272, 28, "Joint Activity", 14, (Color){ 35, 115, 155, 255 }, SKYBLUE, RAYWHITE)) {
        if (state.selectedPart != -1) state.selectedGraphPart = state.selectedPart;
        state.currentScreen = AppScreen::JOINT_ACTIVITY;
        state.showControlWindow = false; state.showKeybindsWindow = false; state.showHelpWindow = false; state.showDropdownList = false;
    }

    // Part Controls Floating Window
    if (state.showControlWindow) {
        Rectangle winRect = { (float)GetScreenWidth() - 320, 310, 300, 390 };
        DrawRectangleRec(winRect, LIGHTGRAY);
        DrawRectangleLines((int)winRect.x, (int)winRect.y, (int)winRect.width, (int)winRect.height, BLACK);
        DrawRectangle((int)winRect.x, (int)winRect.y, (int)winRect.width, 30, DARKGRAY);
        DrawUiText(f, "Select & Control Part", winRect.x + 10, winRect.y + 8, 15, RAYWHITE);

        Rectangle btnCloseRect = { winRect.x + winRect.width - 25, winRect.y + 5, 20, 20 };
        bool btnCloseHover = canInteract3D && CheckCollisionPointRec(mousePos, btnCloseRect);
        DrawRectangleRec(btnCloseRect, btnCloseHover ? RED : DARKGRAY);
        DrawUiText(f, "X", btnCloseRect.x + 6, btnCloseRect.y + 3, 14, RAYWHITE);
        if (canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnCloseHover) {
            state.showControlWindow = false; state.showDropdownList = false;
        }

        Rectangle dropDownRect = { winRect.x + 15, winRect.y + 45, 270, 30 };
        bool dropHover = canInteract3D && CheckCollisionPointRec(mousePos, dropDownRect);
        DrawRectangleRec(dropDownRect, dropHover ? GRAY : WHITE);
        DrawRectangleLines((int)dropDownRect.x, (int)dropDownRect.y, (int)dropDownRect.width, (int)dropDownRect.height, BLACK);
        const char* currentPartLabel = (state.selectedPart != -1) ? state.partNames[state.selectedPart] : "None (Click 3D)";
        DrawUiText(f, TextFormat("Part: %s [v]", currentPartLabel), dropDownRect.x + 10, dropDownRect.y + 8, 13, BLACK);
        if (canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && dropHover) {
            state.showDropdownList = true;
            canInteract3D = false;
        }

        bool hasActivePart = (state.selectedPart != -1);

        auto DrawHoldButton = [&](Rectangle rect, const char* text) {
            bool hover = hasActivePart && canInteract3D && CheckCollisionPointRec(mousePos, rect);
            bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            DrawRectangleRec(rect, !hasActivePart ? (Color){ 185, 185, 185, 255 } : (down ? DARKGRAY : (hover ? GRAY : LIGHTGRAY)));
            DrawRectangleLines((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height, hasActivePart ? BLACK : GRAY);
            int tw = MeasureUiText(f, text, 12);
            DrawUiText(f, text, rect.x + (rect.width - tw) / 2.0f, rect.y + 9, 12, hasActivePart ? BLACK : DARKGRAY);
            return down;
        };

        auto DrawPressButton = [&](Rectangle rect, const char* text, bool allowWithoutPart = false) {
            bool enabled = (hasActivePart || allowWithoutPart);
            bool hover = enabled && canInteract3D && CheckCollisionPointRec(mousePos, rect);
            DrawRectangleRec(rect, !enabled ? GRAY : (hover ? GRAY : DARKGRAY));
            DrawRectangleLines((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height, BLACK);
            int tw = MeasureUiText(f, text, 12);
            DrawUiText(f, text, rect.x + (rect.width - tw) / 2.0f, rect.y + 11, 12, RAYWHITE);
            return (enabled && canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover);
        };

        float moveStep = 0.2f;
        if (DrawHoldButton({ winRect.x + 125, winRect.y + 90, 50, 30 }, "UP"))       state.parts[state.selectedPart].pos.y += moveStep;
        if (DrawHoldButton({ winRect.x + 125, winRect.y + 160, 50, 30 }, "DOWN"))   state.parts[state.selectedPart].pos.y -= moveStep;
        if (DrawHoldButton({ winRect.x + 20, winRect.y + 125, 65, 30 }, "LEFT"))    state.parts[state.selectedPart].pos.x -= moveStep;
        if (DrawHoldButton({ winRect.x + 215, winRect.y + 125, 65, 30 }, "RIGHT"))  state.parts[state.selectedPart].pos.x += moveStep;
        if (DrawHoldButton({ winRect.x + 90, winRect.y + 125, 30, 30 }, "BK"))      state.parts[state.selectedPart].pos.z += moveStep;
        if (DrawHoldButton({ winRect.x + 180, winRect.y + 125, 30, 30 }, "FW"))     state.parts[state.selectedPart].pos.z -= moveStep;

        float rotStep = 1.0f;
        if (DrawHoldButton({ winRect.x + 65, winRect.y + 205, 75, 30 }, "ROT -"))   state.parts[state.selectedPart].rotY -= rotStep;
        if (DrawHoldButton({ winRect.x + 160, winRect.y + 205, 75, 30 }, "ROT +"))  state.parts[state.selectedPart].rotY += rotStep;
        if (DrawHoldButton({ winRect.x + 65, winRect.y + 245, 75, 30 }, "TILT -"))  state.parts[state.selectedPart].rotX -= rotStep;
        if (DrawHoldButton({ winRect.x + 160, winRect.y + 245, 75, 30 }, "TILT +")) state.parts[state.selectedPart].rotX += rotStep;

        if (DrawPressButton({ winRect.x + 20, winRect.y + 295, 120, 35 }, "Reset Default", false) && state.selectedPart != -1) {
            PartTransform& p = state.parts[state.selectedPart];
            p.pos = p.defaultPos;
            p.rotX = p.defaultRotX; p.rotY = p.defaultRotY; p.rotZ = p.defaultRotZ;
            p.scale = p.defaultScale;
            p.sensorRotX = p.sensorRotY = p.sensorRotZ = 0.0f;
        }

        if (DrawPressButton({ winRect.x + 160, winRect.y + 295, 120, 35 }, "Save Settings", true)) {
            SaveExoskeletonConfig(state);
        }

        DrawUiText(f, "Config saved to exoskeleton_config.txt", winRect.x + 35, winRect.y + 345, 12, DARKGRAY);

        if (state.showDropdownList) {
            Rectangle fullListRect = { winRect.x + 15, winRect.y + 75, 270, 20.0f * TOTAL_PARTS };
            DrawRectangleRec(fullListRect, WHITE);
            for (int row = 0; row < TOTAL_PARTS; row++) {
                int partIdx = state.dropdownOrder[row];
                Rectangle itemRect = { winRect.x + 15, winRect.y + 75 + (float)(row * 20), 270, 20 };
                bool itemHover = CheckCollisionPointRec(mousePos, itemRect);
                Color rowBg = (partIdx == state.selectedPart) ? SKYBLUE : (itemHover ? LIGHTGRAY : WHITE);
                DrawRectangleRec(itemRect, rowBg);
                DrawRectangleLines((int)itemRect.x, (int)itemRect.y, (int)itemRect.width, (int)itemRect.height, BLACK);
                DrawUiText(f, TextFormat("%i. %s", row + 1, state.partNames[partIdx]), itemRect.x + 6, itemRect.y + 3, 13, BLACK);
            }
        }
    }

    // Keybinds Setup Window
    if (state.showKeybindsWindow) {
        Rectangle winKeyRect = { (float)GetScreenWidth() - 320, 310, 300, 310 };
        DrawRectangleRec(winKeyRect, LIGHTGRAY);
        DrawRectangleLines((int)winKeyRect.x, (int)winKeyRect.y, (int)winKeyRect.width, (int)winKeyRect.height, BLACK);
        DrawRectangle((int)winKeyRect.x, (int)winKeyRect.y, (int)winKeyRect.width, 30, DARKGRAY);
        DrawUiText(f, "Keybinds Configuration", winKeyRect.x + 10, winKeyRect.y + 8, 15, RAYWHITE);

        Rectangle btnCloseKey = { winKeyRect.x + winKeyRect.width - 25, winKeyRect.y + 5, 20, 20 };
        bool btnCloseKeyHover = canInteract3D && CheckCollisionPointRec(mousePos, btnCloseKey);
        DrawRectangleRec(btnCloseKey, btnCloseKeyHover ? RED : DARKGRAY);
        DrawUiText(f, "X", btnCloseKey.x + 6, btnCloseKey.y + 3, 14, RAYWHITE);
        if (canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnCloseKeyHover) {
            state.showKeybindsWindow = false; state.waitingForKeyIndex = -1;
        }

        const char* bindLabels[6] = { "Forward", "Backward", "Move Left", "Move Right", "Move Up", "Move Down" };
        int* bindKeys[6] = { &state.keyForward, &state.keyBackward, &state.keyLeft, &state.keyRight, &state.keyUpCam, &state.keyDownCam };

        for (int i = 0; i < 6; i++) {
            float yPos = winKeyRect.y + 45 + (float)(i * 38);
            DrawUiText(f, bindLabels[i], winKeyRect.x + 15, yPos + 8, 14, BLACK);

            Rectangle btnBindRect = { winKeyRect.x + 160, yPos, 125, 30 };
            bool btnBindHover = canInteract3D && CheckCollisionPointRec(mousePos, btnBindRect);
            bool isWaiting = (state.waitingForKeyIndex == i);
            DrawRectangleRec(btnBindRect, isWaiting ? YELLOW : (btnBindHover ? GRAY : WHITE));
            DrawRectangleLines((int)btnBindRect.x, (int)btnBindRect.y, (int)btnBindRect.width, (int)btnBindRect.height, BLACK);
            DrawUiText(f, isWaiting ? "Press Key..." : TextFormat("Key: %i", *bindKeys[i]), btnBindRect.x + 10, btnBindRect.y + 8, 13, BLACK);
            if (canInteract3D && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnBindHover) state.waitingForKeyIndex = i;
        }
    }

    // Left Telemetry Readout
    Color infoColor = (state.selectedTheme == 3) ? DARKBLUE : YELLOW;
    Color valColor  = (state.selectedTheme == 3) ? DARKGREEN : GREEN;

    if (state.selectedPart != -1) {
        int pIdx = state.parentIndex[state.selectedPart];
        const char* parentName = (pIdx == -1) ? "None (World Root)" : state.partNames[pIdx];
        DrawUiText(f, TextFormat("Selected: %s (click again to deselect)", state.partNames[state.selectedPart]), 10, 115, 16, infoColor);
        if (state.hoveredPart3D != -1) {
            const char* hoverAction = (state.hoveredPart3D == state.selectedPart) ? "LMB to deselect" : "LMB to select";
            DrawUiText(f, TextFormat("Hovering: %s (%s)", state.partNames[state.hoveredPart3D], hoverAction), 10, 137, 15, GOLD);
        } else {
            DrawUiText(f, TextFormat("Parent Joint: %s", parentName), 10, 137, 15, hudSubColor);
        }
        const PartTransform& sp = state.parts[state.selectedPart];
        DrawUiText(f, TextFormat("Local Offset: X=%.1f Y=%.1f Z=%.1f", sp.pos.x, sp.pos.y, sp.pos.z), 10, 159, 16, valColor);
        DrawUiText(f, TextFormat("Mount Rot: X=%.1f Y=%.1f Z=%.1f", sp.rotX, sp.rotY, sp.rotZ), 10, 181, 16, valColor);
        DrawUiText(f, TextFormat("Sensor Rot: X=%.1f Y=%.1f Z=%.1f", sp.sensorRotX, sp.sensorRotY, sp.sensorRotZ), 10, 203, 16, valColor);
    } else {
        DrawUiText(f, "Selected: None", 10, 115, 16, hudSubColor);
        if (state.hoveredPart3D != -1) {
            DrawUiText(f, TextFormat("Hovering: %s (LMB to select)", state.partNames[state.hoveredPart3D]), 10, 137, 15, GOLD);
        } else {
            DrawUiText(f, "Click any 3D segment to inspect or edit", 10, 137, 15, hudSubColor);
        }
    }

    // Help Modal Overlay
    if (state.showHelpWindow) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 0, 0, 0, 150 });
        float modalW = 760.0f, modalH = 540.0f;
        float modalX = (GetScreenWidth() - modalW) / 2.0f;
        float modalY = (GetScreenHeight() - modalH) / 2.0f;

        DrawRectangle((int)modalX, (int)modalY, (int)modalW, (int)modalH, (Color){ 32, 36, 42, 255 });
        DrawRectangleLines((int)modalX, (int)modalY, (int)modalW, (int)modalH, SKYBLUE);
        DrawRectangle((int)modalX, (int)modalY, (int)modalW, 38, (Color){ 20, 60, 100, 255 });
        DrawUiText(f, "HS-1 EXOSKELETON - USER GUIDE & SYSTEM OVERVIEW", modalX + 16, modalY + 10, 18, RAYWHITE);

        Rectangle btnCloseHelp = { modalX + modalW - 34, modalY + 6, 26, 26 };
        bool closeHelpHover = CheckCollisionPointRec(mousePos, btnCloseHelp);
        DrawRectangleRec(btnCloseHelp, closeHelpHover ? RED : MAROON);
        DrawRectangleLines((int)btnCloseHelp.x, (int)btnCloseHelp.y, (int)btnCloseHelp.width, (int)btnCloseHelp.height, RAYWHITE);
        DrawUiText(f, "X", btnCloseHelp.x + 8, btnCloseHelp.y + 5, 15, RAYWHITE);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && closeHelpHover) state.showHelpWindow = false;

        float tx = modalX + 22.0f, ty = modalY + 52.0f;
        DrawUiText(f, "1. ABOUT HS-1 FULL-BODY TELEMETRY CONFIGURATOR", tx, ty, 16, SKYBLUE); ty += 22.0f;
        DrawUiText(f, "- Real-time 3D kinematic visualizer for the 13-node HS-1 motion tracking suit.", tx + 10, ty, 14, RAYWHITE); ty += 19.0f;
        DrawUiText(f, "- Hardware nodes: ESP32-C3 SuperMini + BNO055 9-DOF IMU sensors over UART.", tx + 10, ty, 14, LIGHTGRAY); ty += 19.0f;
        DrawUiText(f, "- Hierarchical Skeleton Tree: Rotations propagate naturally across limb chains.", tx + 10, ty, 14, LIGHTGRAY); ty += 26.0f;

        DrawUiText(f, "2. 3D CAMERA & KEYBOARD SHORTCUTS", tx, ty, 16, GOLD); ty += 22.0f;
        DrawUiText(f, "- LMB on 3D Model: Click to select, click again to deselect", tx + 10, ty, 14, RAYWHITE); ty += 19.0f;
        DrawUiText(f, "- Hold RMB + Mouse: Rotate 3D camera freely | Arrows: Move camera", tx + 10, ty, 14, RAYWHITE); ty += 19.0f;
        DrawUiText(f, "- Left Shift / Left Ctrl: Elevate camera Up / Down", tx + 10, ty, 14, RAYWHITE); ty += 19.0f;
        DrawUiText(f, "- R Key: Reset 3D camera | '+' / '-': Scale part | F1: Help | ESC: Unlock cursor", tx + 10, ty, 14, RAYWHITE); ty += 26.0f;

        DrawUiText(f, "3. MENUS & WORKFLOW", tx, ty, 16, LIME); ty += 22.0f;
        DrawUiText(f, "- Part Controls: Adjust local joint offsets & mounting angles, then Save.", tx + 10, ty, 14, RAYWHITE); ty += 19.0f;
        DrawUiText(f, "- Connect: Scan suit hub, select COM port, and check online nodes.", tx + 10, ty, 14, RAYWHITE); ty += 19.0f;
        DrawUiText(f, "- Motion Recorder: Record joint trajectories (REC / STOP / PLAY) & Export CSV.", tx + 10, ty, 14, RAYWHITE); ty += 19.0f;
        DrawUiText(f, "- Joint Activity: Select any joint to plot real-time Pitch/Yaw/Roll waveforms.", tx + 10, ty, 14, RAYWHITE);

        Rectangle btnGotIt = { modalX + (modalW - 160.0f) / 2.0f, modalY + modalH - 46.0f, 160.0f, 32.0f };
        bool gotItHover = CheckCollisionPointRec(mousePos, btnGotIt);
        DrawRectangleRec(btnGotIt, gotItHover ? SKYBLUE : BLUE);
        DrawRectangleLines((int)btnGotIt.x, (int)btnGotIt.y, (int)btnGotIt.width, (int)btnGotIt.height, RAYWHITE);
        int gotItW = MeasureUiText(f, "Close Help", 15);
        DrawUiText(f, "Close Help", btnGotIt.x + (btnGotIt.width - gotItW) / 2.0f, btnGotIt.y + 8, 15, RAYWHITE);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && gotItHover) state.showHelpWindow = false;
    }
}