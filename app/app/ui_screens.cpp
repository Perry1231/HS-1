#include "ui_screens.h"
#include "skeleton_kinematics.h"
#include "file_utils.h"
#include "rlgl.h"

// ================= 1. JOINT ACTIVITY & LIVE OSCILLOSCOPE =================
void DrawJointActivityScreen(AppState& state, Vector2 mousePos) {
    Font f = state.uiFont;
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    DrawRectangle(0, 0, screenW, screenH, (Color){ 22, 26, 32, 255 });

    Rectangle btnActBack = { 24.0f, 18.0f, 120.0f, 36.0f };
    bool hoverActBack = CheckCollisionPointRec(mousePos, btnActBack);
    DrawRectangleRec(btnActBack, hoverActBack ? ORANGE : GRAY);
    DrawRectangleLines((int)btnActBack.x, (int)btnActBack.y, (int)btnActBack.width, (int)btnActBack.height, RAYWHITE);
    int actBackW = MeasureUiText(f, "<- Back", 16);
    DrawUiText(f, "<- Back", btnActBack.x + (btnActBack.width - actBackW) / 2.0f, btnActBack.y + 10, 16, BLACK);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverActBack) {
        state.currentScreen = AppScreen::VIEWPORT_3D;
    }

    const char* actTitle = "HS-1 JOINT ACTIVITY & LIVE OSCILLOSCOPE";
    int actTitleW = MeasureUiText(f, actTitle, 24);
    DrawUiText(f, actTitle, (screenW - actTitleW) / 2.0f, 22, 24, RAYWHITE);

    int movingCount = 0;
    for (int i = 0; i < TOTAL_PARTS; i++) {
        if (state.bodyConnected[i] && state.jointActivityLevel[i] > 0.12f) movingCount++;
    }
    DrawUiText(f, TextFormat("Rate: %.0f Hz | Moving: %i/13", state.measuredTelemetryHz, movingCount),
               (float)screenW - 260, 27, 15, SKYBLUE);
    DrawLine(24, 66, screenW - 24, 66, SKYBLUE);

    // Left Panel: Clickable Joint List
    float leftX = 24.0f, leftY = 78.0f, leftW = 470.0f, leftH = (float)screenH - 96.0f;
    DrawRectangle((int)leftX, (int)leftY, (int)leftW, (int)leftH, (Color){ 28, 33, 41, 255 });
    DrawRectangleLines((int)leftX, (int)leftY, (int)leftW, (int)leftH, GRAY);
    DrawUiText(f, "1. CLICK A JOINT TO PLOT ON GRAPH", leftX + 14, leftY + 10, 15, SKYBLUE);

    Rectangle btnResetPeaks = { leftX + leftW - 132.0f, leftY + 6.0f, 120.0f, 24.0f };
    bool hoverResetPeaks = CheckCollisionPointRec(mousePos, btnResetPeaks);
    DrawRectangleRec(btnResetPeaks, hoverResetPeaks ? GOLD : ORANGE);
    DrawRectangleLines((int)btnResetPeaks.x, (int)btnResetPeaks.y, (int)btnResetPeaks.width, (int)btnResetPeaks.height, BLACK);
    int rstPkW = MeasureUiText(f, "Reset Peaks", 12);
    DrawUiText(f, "Reset Peaks", btnResetPeaks.x + (btnResetPeaks.width - rstPkW) / 2.0f, btnResetPeaks.y + 6, 12, BLACK);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverResetPeaks) {
        for (int i = 0; i < TOTAL_PARTS; i++) {
            state.minPitchSeen[i] = state.parts[i].sensorRotX;
            state.maxPitchSeen[i] = state.parts[i].sensorRotX;
        }
    }

    float rowStartY = leftY + 38.0f;
    float rowH = (leftH - 46.0f) / (float)TOTAL_PARTS;
    if (rowH > 42.0f) rowH = 42.0f;

    for (int row = 0; row < TOTAL_PARTS; row++) {
        int idx = state.dropdownOrder[row];
        float ry = rowStartY + row * rowH;
        Rectangle rowRect = { leftX + 8.0f, ry, leftW - 16.0f, rowH - 3.0f };

        bool isGraphSelected = (state.selectedGraphPart == idx);
        bool rowHover = CheckCollisionPointRec(mousePos, rowRect);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && rowHover) state.selectedGraphPart = idx;

        bool online = state.bodyConnected[idx];
        bool moving = online && (state.jointActivityLevel[idx] > 0.12f);

        Color rowBg = isGraphSelected ? (Color){ 32, 78, 125, 255 }
                                      : (rowHover ? (Color){ 42, 49, 60, 255 } : (Color){ 34, 40, 49, 255 });
        DrawRectangleRec(rowRect, rowBg);
        DrawRectangleLines((int)rowRect.x, (int)rowRect.y, (int)rowRect.width, (int)rowRect.height,
                           isGraphSelected ? SKYBLUE : (Color){ 52, 60, 72, 255 });

        DrawCircle((int)rowRect.x + 14, (int)(ry + (rowH - 3.0f) * 0.5f), 5.0f, !online ? GRAY : (moving ? LIME : GOLD));
        DrawUiText(f, state.partNames[idx], rowRect.x + 28, ry + (rowH - 18.0f) * 0.5f, 14,
                   isGraphSelected ? WHITE : (online ? RAYWHITE : LIGHTGRAY));

        DrawUiText(f, TextFormat("P:%+5.1f", state.parts[idx].sensorRotX),
                   rowRect.x + 215, ry + (rowH - 16.0f) * 0.5f, 13,
                   (fabsf(state.parts[idx].sensorRotX) > 135.0f) ? RED : SKYBLUE);

        DrawUiText(f, TextFormat("[%+.0f..%+.0f]", state.minPitchSeen[idx], state.maxPitchSeen[idx]),
                   rowRect.x + 305, ry + (rowH - 16.0f) * 0.5f, 12, LIGHTGRAY);

        if (isGraphSelected) {
            DrawUiText(f, ">>", rowRect.x + rowRect.width - 24, ry + (rowH - 16.0f) * 0.5f, 14, LIME);
        }
    }

    // Right Panel: Live 3-Axis Graph
    float rightX = leftX + leftW + 16.0f, rightY = leftY;
    float rightW = (float)screenW - rightX - 24.0f, rightH = leftH;
    DrawRectangle((int)rightX, (int)rightY, (int)rightW, (int)rightH, (Color){ 28, 33, 41, 255 });
    DrawRectangleLines((int)rightX, (int)rightY, (int)rightW, (int)rightH, GRAY);

    DrawUiText(f, TextFormat("2. LIVE GRAPH: %s", state.partNames[state.selectedGraphPart]),
               rightX + 18, rightY + 12, 18, GOLD);

    Rectangle btnClearGraph = { rightX + rightW - 135.0f, rightY + 10.0f, 118.0f, 28.0f };
    bool hoverClearGraph = CheckCollisionPointRec(mousePos, btnClearGraph);
    DrawRectangleRec(btnClearGraph, hoverClearGraph ? RED : MAROON);
    DrawRectangleLines((int)btnClearGraph.x, (int)btnClearGraph.y, (int)btnClearGraph.width, (int)btnClearGraph.height, RAYWHITE);
    int clrGrW = MeasureUiText(f, "Clear Graph", 13);
    DrawUiText(f, "Clear Graph", btnClearGraph.x + (btnClearGraph.width - clrGrW) / 2.0f, btnClearGraph.y + 7, 13, RAYWHITE);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverClearGraph) {
        const PartTransform& sp = state.parts[state.selectedGraphPart];
        for (int k = 0; k < GRAPH_HISTORY_LEN; k++) {
            state.jointAngleHistory[state.selectedGraphPart][k] = (Vector3){ sp.sensorRotX, sp.sensorRotY, sp.sensorRotZ };
        }
    }

    const PartTransform& curPart = state.parts[state.selectedGraphPart];
    DrawRectangle((int)rightX + 18, (int)rightY + 46, 14, 14, RED);
    DrawUiText(f, TextFormat("Pitch (X): %+6.1f deg", curPart.sensorRotX), rightX + 38, rightY + 45, 15, RAYWHITE);

    DrawRectangle((int)rightX + 230, (int)rightY + 46, 14, 14, LIME);
    DrawUiText(f, TextFormat("Yaw (Y): %+6.1f deg", curPart.sensorRotY), rightX + 250, rightY + 45, 15, RAYWHITE);

    DrawRectangle((int)rightX + 435, (int)rightY + 46, 14, 14, SKYBLUE);
    DrawUiText(f, TextFormat("Roll (Z): %+6.1f deg", curPart.sensorRotZ), rightX + 455, rightY + 45, 15, RAYWHITE);

    float plotX = rightX + 62.0f, plotY = rightY + 78.0f;
    float plotW = rightW - 82.0f, plotH = rightH - 110.0f;
    DrawRectangle((int)plotX, (int)plotY, (int)plotW, (int)plotH, (Color){ 16, 20, 25, 255 });
    DrawRectangleLines((int)plotX, (int)plotY, (int)plotW, (int)plotH, SKYBLUE);

    const float gridAngles[5] = { 180.0f, 90.0f, 0.0f, -90.0f, -180.0f };
    for (int g = 0; g < 5; g++) {
        float gy = plotY + ((180.0f - gridAngles[g]) / 360.0f) * plotH;
        DrawLine((int)plotX, (int)gy, (int)(plotX + plotW), (int)gy, (g == 2) ? GRAY : (Color){ 36, 44, 54, 255 });
        DrawUiText(f, TextFormat("%+.0f", gridAngles[g]), rightX + 14, gy - 7, 13, LIGHTGRAY);
    }

    for (int v = 1; v < 6; v++) {
        float vx = plotX + (plotW / 6.0f) * v;
        DrawLine((int)vx, (int)plotY, (int)vx, (int)(plotY + plotH), (Color){ 32, 39, 48, 255 });
    }

    const std::vector<Vector3>& hist = state.jointAngleHistory[state.selectedGraphPart];
    if ((int)hist.size() >= 2) {
        float stepX = plotW / (float)(GRAPH_HISTORY_LEN - 1);
        for (int k = 0; k < GRAPH_HISTORY_LEN - 1; k++) {
            float x1 = plotX + k * stepX, x2 = plotX + (k + 1) * stepX;
            float py1 = plotY + ((180.0f - Clamp(hist[k].x, -180.0f, 180.0f)) / 360.0f) * plotH;
            float py2 = plotY + ((180.0f - Clamp(hist[k + 1].x, -180.0f, 180.0f)) / 360.0f) * plotH;
            DrawLineEx((Vector2){ x1, py1 }, (Vector2){ x2, py2 }, 2.2f, RED);

            float yy1 = plotY + ((180.0f - Clamp(hist[k].y, -180.0f, 180.0f)) / 360.0f) * plotH;
            float yy2 = plotY + ((180.0f - Clamp(hist[k + 1].y, -180.0f, 180.0f)) / 360.0f) * plotH;
            DrawLineEx((Vector2){ x1, yy1 }, (Vector2){ x2, yy2 }, 2.2f, LIME);

            float ry1 = plotY + ((180.0f - Clamp(hist[k].z, -180.0f, 180.0f)) / 360.0f) * plotH;
            float ry2 = plotY + ((180.0f - Clamp(hist[k + 1].z, -180.0f, 180.0f)) / 360.0f) * plotH;
            DrawLineEx((Vector2){ x1, ry1 }, (Vector2){ x2, ry2 }, 2.2f, SKYBLUE);
        }
    }

    DrawUiText(f, "Time (Latest samples on the right ->)", plotX + 10, plotY + plotH + 6, 13, LIGHTGRAY);
}

// ================= 2. CONNECT & NODE SCANNER SCREEN =================
void DrawConnectScreen(AppState& state, Vector2 mousePos) {
    Font f = state.uiFont;
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    DrawRectangle(0, 0, screenW, screenH, (Color){ 24, 28, 34, 255 });

    Rectangle btnArrowBack = { 24.0f, 20.0f, 125.0f, 38.0f };
    bool hoverArrowBack = (state.activeConnectDropdown == -1) && CheckCollisionPointRec(mousePos, btnArrowBack);
    DrawRectangleRec(btnArrowBack, hoverArrowBack ? ORANGE : GRAY);
    DrawRectangleLines((int)btnArrowBack.x, (int)btnArrowBack.y, (int)btnArrowBack.width, (int)btnArrowBack.height, RAYWHITE);
    int arrowTxtW = MeasureUiText(f, "<- Back", 17);
    DrawUiText(f, "<- Back", btnArrowBack.x + (btnArrowBack.width - arrowTxtW) / 2.0f, btnArrowBack.y + 10, 17, BLACK);
    if (state.activeConnectDropdown == -1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverArrowBack) {
        state.currentScreen = AppScreen::VIEWPORT_3D;
    }

    const char* connTitle = "HS-1 SUIT CONNECTION & NODE SCANNER";
    DrawUiText(f, connTitle, (screenW - MeasureUiText(f, connTitle, 26)) / 2.0f, 26, 26, RAYWHITE);
    DrawLine(40, 74, screenW - 40, 74, SKYBLUE);

    float cx = screenW / 2.0f;
    float leftBoxX = cx - 470.0f, leftBoxY = 100.0f, leftBoxW = 430.0f, leftBoxH = 440.0f;
    DrawRectangle((int)leftBoxX, (int)leftBoxY, (int)leftBoxW, (int)leftBoxH, (Color){ 34, 39, 46, 255 });
    DrawRectangleLines((int)leftBoxX, (int)leftBoxY, (int)leftBoxW, (int)leftBoxH, GRAY);
    DrawUiText(f, "1. MAIN HUB & SERIAL LINK", leftBoxX + 20, leftBoxY + 18, 18, SKYBLUE);

    Rectangle comSelRect  = { leftBoxX + 180.0f, leftBoxY + 58.0f, 220.0f, 34.0f };
    Rectangle baudSelRect = { leftBoxX + 180.0f, leftBoxY + 104.0f, 220.0f, 34.0f };
    bool uiClickConsumed = false;

    if (state.activeConnectDropdown != -1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        uiClickConsumed = true;
        if (state.activeConnectDropdown == 0) {
            for (int i = 0; i < 10; i++) {
                Rectangle itemRect = { comSelRect.x, comSelRect.y + comSelRect.height + (float)(i * 25), comSelRect.width, 25 };
                if (CheckCollisionPointRec(mousePos, itemRect)) { state.selectedComPort = i; break; }
            }
        } else if (state.activeConnectDropdown == 1) {
            for (int i = 0; i < 4; i++) {
                Rectangle itemRect = { baudSelRect.x, baudSelRect.y + baudSelRect.height + (float)(i * 28), baudSelRect.width, 28 };
                if (CheckCollisionPointRec(mousePos, itemRect)) { state.selectedBaudRate = i; break; }
            }
        }
        state.activeConnectDropdown = -1;
    }

    bool canClickConn = (!uiClickConsumed && state.activeConnectDropdown == -1);

    DrawUiText(f, "Hub COM Port:", leftBoxX + 20, leftBoxY + 66, 16, RAYWHITE);
    bool hoverComSel = canClickConn && CheckCollisionPointRec(mousePos, comSelRect);
    DrawRectangleRec(comSelRect, hoverComSel ? LIGHTGRAY : WHITE);
    DrawRectangleLines((int)comSelRect.x, (int)comSelRect.y, (int)comSelRect.width, (int)comSelRect.height, BLACK);
    DrawUiText(f, TextFormat("%s [v]", state.comPorts[state.selectedComPort]), comSelRect.x + 12, comSelRect.y + 9, 15, BLACK);
    if (canClickConn && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverComSel) { state.activeConnectDropdown = 0; canClickConn = false; }

    DrawUiText(f, "UART Baud Rate:", leftBoxX + 20, leftBoxY + 112, 16, RAYWHITE);
    bool hoverBaudSel = canClickConn && CheckCollisionPointRec(mousePos, baudSelRect);
    DrawRectangleRec(baudSelRect, hoverBaudSel ? LIGHTGRAY : WHITE);
    DrawRectangleLines((int)baudSelRect.x, (int)baudSelRect.y, (int)baudSelRect.width, (int)baudSelRect.height, BLACK);
    DrawUiText(f, TextFormat("%i baud [v]", state.baudRates[state.selectedBaudRate]), baudSelRect.x + 12, baudSelRect.y + 9, 15, BLACK);
    if (canClickConn && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverBaudSel) { state.activeConnectDropdown = 1; canClickConn = false; }

    DrawUiText(f, "Hub Status:", leftBoxX + 20, leftBoxY + 156, 16, LIGHTGRAY);
    DrawUiText(f, state.isHubConnected ? TextFormat("CONNECTED (%s)", state.comPorts[state.selectedComPort]) : "STANDBY / WAITING",
               leftBoxX + 180, leftBoxY + 156, 16, state.isHubConnected ? LIME : GOLD);

    Rectangle btnScanSuit = { leftBoxX + 20.0f, leftBoxY + 195.0f, leftBoxW - 40.0f, 40.0f };
    bool hoverScanSuit = canClickConn && CheckCollisionPointRec(mousePos, btnScanSuit);
    DrawRectangleRec(btnScanSuit, hoverScanSuit ? LIME : (Color){ 35, 160, 75, 255 });
    DrawRectangleLines((int)btnScanSuit.x, (int)btnScanSuit.y, (int)btnScanSuit.width, (int)btnScanSuit.height, RAYWHITE);
    const char* scanLbl = "CONNECT & SCAN SUIT (CMD:SCAN)";
    DrawUiText(f, scanLbl, btnScanSuit.x + (btnScanSuit.width - MeasureUiText(f, scanLbl, 15)) / 2.0f, btnScanSuit.y + 12, 15, BLACK);
    if (canClickConn && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverScanSuit) {
        state.isHubConnected = true;
        state.connectMsgText = TextFormat("Sent CMD:SCAN to %s @ %i baud", state.comPorts[state.selectedComPort], state.baudRates[state.selectedBaudRate]);
        state.connectMsgTimer = 4.0f;
    }

    Rectangle btnConnTare = { leftBoxX + 20.0f, leftBoxY + 245.0f, leftBoxW - 40.0f, 36.0f };
    bool hoverConnTare = canClickConn && CheckCollisionPointRec(mousePos, btnConnTare);
    DrawRectangleRec(btnConnTare, hoverConnTare ? GOLD : ORANGE);
    DrawRectangleLines((int)btnConnTare.x, (int)btnConnTare.y, (int)btnConnTare.width, (int)btnConnTare.height, BLACK);
    const char* tareLbl = "Zero / Tare Suit Pose (CMD:TARE)";
    DrawUiText(f, tareLbl, btnConnTare.x + (btnConnTare.width - MeasureUiText(f, tareLbl, 15)) / 2.0f, btnConnTare.y + 10, 15, BLACK);
    if (canClickConn && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverConnTare) {
        for (int i = 0; i < TOTAL_PARTS; i++) {
            state.parts[i].sensorRotX = state.parts[i].sensorRotY = state.parts[i].sensorRotZ = 0.0f;
        }
        state.connectMsgText = "Pose zeroed! Sent CMD:TARE to suit.";
        state.connectMsgTimer = 3.5f;
    }

    Rectangle btnDisconn = { leftBoxX + 20.0f, leftBoxY + 291.0f, leftBoxW - 40.0f, 34.0f };
    bool hoverDisconn = canClickConn && CheckCollisionPointRec(mousePos, btnDisconn);
    DrawRectangleRec(btnDisconn, hoverDisconn ? RED : MAROON);
    DrawRectangleLines((int)btnDisconn.x, (int)btnDisconn.y, (int)btnDisconn.width, (int)btnDisconn.height, RAYWHITE);
    const char* discLbl = "Disconnect Suit";
    DrawUiText(f, discLbl, btnDisconn.x + (btnDisconn.width - MeasureUiText(f, discLbl, 15)) / 2.0f, btnDisconn.y + 9, 15, RAYWHITE);
    if (canClickConn && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverDisconn) {
        state.isHubConnected = false;
        if (!state.demoWaveMode) {
            for (int i = 0; i < TOTAL_PARTS; i++) state.bodyConnected[i] = false;
        }
        state.connectMsgText = "Disconnected from suit hub.";
        state.connectMsgTimer = 3.0f;
    }

    // Simulator UDP Stream Toggle (MuJoCo / Unity / Blender)
    Rectangle btnUdpStream = { leftBoxX + 20.0f, leftBoxY + 340.0f, leftBoxW - 40.0f, 38.0f };
    bool hoverUdp = canClickConn && CheckCollisionPointRec(mousePos, btnUdpStream);
    DrawRectangleRec(btnUdpStream, state.udpStreamEnabled ? (hoverUdp ? LIME : (Color){ 30, 145, 90, 255 }) : (hoverUdp ? SKYBLUE : (Color){ 45, 75, 110, 255 }));
    DrawRectangleLines((int)btnUdpStream.x, (int)btnUdpStream.y, (int)btnUdpStream.width, (int)btnUdpStream.height, RAYWHITE);
    const char* udpLbl = state.udpStreamEnabled
        ? TextFormat("SIMULATOR UDP :%i [STREAMING ON]", state.udpTargetPort)
        : TextFormat("SIMULATOR UDP :%i [OFF]", state.udpTargetPort);
    DrawUiText(f, udpLbl, btnUdpStream.x + (btnUdpStream.width - MeasureUiText(f, udpLbl, 14)) / 2.0f, btnUdpStream.y + 12, 14, state.udpStreamEnabled ? BLACK : RAYWHITE);
    if (canClickConn && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverUdp) {
        state.udpStreamEnabled = !state.udpStreamEnabled;
        state.connectMsgText = state.udpStreamEnabled
            ? TextFormat("Streaming JSON to 127.0.0.1:%i", state.udpTargetPort)
            : "Simulator UDP stream stopped.";
        state.connectMsgTimer = 3.0f;
    }

    if (state.connectMsgTimer > 0.0f) {
        DrawUiText(f, state.connectMsgText.c_str(), leftBoxX + 20, leftBoxY + 394, 14, YELLOW);
    }

    // Right Panel: 13-Node Matrix
    float rightBoxX = cx - 10.0f, rightBoxY = 100.0f, rightBoxW = 480.0f, rightBoxH = 440.0f;
    DrawRectangle((int)rightBoxX, (int)rightBoxY, (int)rightBoxW, (int)rightBoxH, (Color){ 34, 39, 46, 255 });
    DrawRectangleLines((int)rightBoxX, (int)rightBoxY, (int)rightBoxW, (int)rightBoxH, GRAY);

    int connCount = 0;
    for (int i = 0; i < TOTAL_PARTS; i++) if (state.bodyConnected[i]) connCount++;
    DrawUiText(f, TextFormat("2. SUIT SEGMENTS STATUS (%i / 13 ONLINE)", connCount), rightBoxX + 20, rightBoxY + 18, 18, SKYBLUE);

    for (int row = 0; row < TOTAL_PARTS; row++) {
        int pIdx = state.dropdownOrder[row];
        float itemY = rightBoxY + 52.0f + row * 28.0f;
        bool online = state.bodyConnected[pIdx];
        DrawCircle((int)rightBoxX + 30, (int)itemY + 9, 6.0f, online ? LIME : DARKGRAY);
        DrawUiText(f, TextFormat("ID %02i: %s", pIdx, state.partNames[pIdx]), rightBoxX + 46, itemY + 2, 15, online ? RAYWHITE : LIGHTGRAY);
        DrawUiText(f, online ? "ONLINE" : "OFFLINE", rightBoxX + rightBoxW - 95, itemY + 2, 14, online ? LIME : GRAY);
    }

    if (state.activeConnectDropdown == 0) {
        for (int i = 0; i < 10; i++) {
            Rectangle itemRect = { comSelRect.x, comSelRect.y + comSelRect.height + (float)(i * 25), comSelRect.width, 25 };
            bool itemHover = CheckCollisionPointRec(mousePos, itemRect);
            DrawRectangleRec(itemRect, (i == state.selectedComPort) ? SKYBLUE : (itemHover ? LIGHTGRAY : RAYWHITE));
            DrawRectangleLines((int)itemRect.x, (int)itemRect.y, (int)itemRect.width, (int)itemRect.height, BLACK);
            DrawUiText(f, state.comPorts[i], itemRect.x + 12, itemRect.y + 5, 14, BLACK);
        }
    } else if (state.activeConnectDropdown == 1) {
        for (int i = 0; i < 4; i++) {
            Rectangle itemRect = { baudSelRect.x, baudSelRect.y + baudSelRect.height + (float)(i * 28), baudSelRect.width, 28 };
            bool itemHover = CheckCollisionPointRec(mousePos, itemRect);
            DrawRectangleRec(itemRect, (i == state.selectedBaudRate) ? SKYBLUE : (itemHover ? LIGHTGRAY : RAYWHITE));
            DrawRectangleLines((int)itemRect.x, (int)itemRect.y, (int)itemRect.width, (int)itemRect.height, BLACK);
            DrawUiText(f, TextFormat("%i baud", state.baudRates[i]), itemRect.x + 12, itemRect.y + 7, 14, BLACK);
        }
    }
}

// ================= 3. PROGRAMM SETTINGS SCREEN =================
void DrawSettingsScreen(AppState& state, Vector2 mousePos) {
    Font f = state.uiFont;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), DARKGRAY);
    float cx = GetScreenWidth() / 2.0f;

    const char* titleText = "PROGRAMM SETTINGS";
    DrawUiText(f, titleText, cx - MeasureUiText(f, titleText, 30) / 2.0f, 25, 30, RAYWHITE);
    DrawLine((int)(cx - 480), 65, (int)(cx + 480), 65, GRAY);

    float leftLabelX = cx - 470.0f, leftBtnX = cx - 260.0f;
    float rightLabelX = cx + 30.0f, rightBtnX = cx + 250.0f;
    float btnW = 220.0f, btnH = 34.0f;
    float r1Y = 110.0f, r2Y = 160.0f, r3Y = 210.0f, r4Y = 260.0f, r5Y = 310.0f, r6Y = 360.0f;

    Rectangle resBtnRect    = { leftBtnX,  r1Y, btnW, btnH };
    Rectangle fpsBtnRect    = { leftBtnX,  r2Y, btnW, btnH };
    Rectangle comBtnRect    = { leftBtnX,  r3Y, btnW, btnH };
    Rectangle baudBtnRect   = { leftBtnX,  r4Y, btnW, btnH };
    Rectangle themeBtnRect  = { rightBtnX, r1Y, btnW, btnH };
    Rectangle speedBtnRect  = { rightBtnX, r3Y, btnW, btnH };
    Rectangle fovBtnRect    = { rightBtnX, r4Y, btnW, btnH };
    Rectangle smoothBtnRect = { rightBtnX, r5Y, btnW, btnH };

    bool uiClickConsumed = false;

    if (state.activeSettingsDropdown != -1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        uiClickConsumed = true;
        if (state.activeSettingsDropdown == 0) {
            for (int i = 0; i < 4; i++) {
                Rectangle itemRect = { resBtnRect.x, resBtnRect.y + resBtnRect.height + (float)(i * 30), resBtnRect.width, 30 };
                if (CheckCollisionPointRec(mousePos, itemRect)) {
                    state.selectedResolution = i;
                    ApplyWindowResolution(state.resolutions[i].width, state.resolutions[i].height);
                    break;
                }
            }
        } else if (state.activeSettingsDropdown == 1) {
            for (int i = 0; i < 4; i++) {
                Rectangle itemRect = { fpsBtnRect.x, fpsBtnRect.y + fpsBtnRect.height + (float)(i * 30), fpsBtnRect.width, 30 };
                if (CheckCollisionPointRec(mousePos, itemRect)) {
                    state.selectedFps = i;
                    SetTargetFPS(state.fpsOptions[i].value);
                    break;
                }
            }
        } else if (state.activeSettingsDropdown == 2) {
            for (int i = 0; i < 10; i++) {
                Rectangle itemRect = { comBtnRect.x, comBtnRect.y + comBtnRect.height + (float)(i * 26), comBtnRect.width, 26 };
                if (CheckCollisionPointRec(mousePos, itemRect)) { state.selectedComPort = i; break; }
            }
        } else if (state.activeSettingsDropdown == 3) {
            for (int i = 0; i < 4; i++) {
                Rectangle itemRect = { baudBtnRect.x, baudBtnRect.y + baudBtnRect.height + (float)(i * 30), baudBtnRect.width, 30 };
                if (CheckCollisionPointRec(mousePos, itemRect)) { state.selectedBaudRate = i; break; }
            }
        } else if (state.activeSettingsDropdown == 4) {
            for (int i = 0; i < 4; i++) {
                Rectangle itemRect = { speedBtnRect.x, speedBtnRect.y + speedBtnRect.height + (float)(i * 30), speedBtnRect.width, 30 };
                if (CheckCollisionPointRec(mousePos, itemRect)) { state.selectedCamSpeed = i; break; }
            }
        } else if (state.activeSettingsDropdown == 5) {
            for (int i = 0; i < 3; i++) {
                Rectangle itemRect = { fovBtnRect.x, fovBtnRect.y + fovBtnRect.height + (float)(i * 30), fovBtnRect.width, 30 };
                if (CheckCollisionPointRec(mousePos, itemRect)) {
                    state.selectedFov = i;
                    state.camera.fovy = state.fovOptions[i].value;
                    break;
                }
            }
        } else if (state.activeSettingsDropdown == 6) {
            for (int i = 0; i < 4; i++) {
                Rectangle itemRect = { smoothBtnRect.x, smoothBtnRect.y + smoothBtnRect.height + (float)(i * 30), smoothBtnRect.width, 30 };
                if (CheckCollisionPointRec(mousePos, itemRect)) { state.selectedSmoothing = i; break; }
            }
        } else if (state.activeSettingsDropdown == 7) {
            for (int i = 0; i < 4; i++) {
                Rectangle itemRect = { themeBtnRect.x, themeBtnRect.y + themeBtnRect.height + (float)(i * 30), themeBtnRect.width, 30 };
                if (CheckCollisionPointRec(mousePos, itemRect)) { state.selectedTheme = i; break; }
            }
        }
        state.activeSettingsDropdown = -1;
    }

    bool canClickUI = (!uiClickConsumed && state.activeSettingsDropdown == -1);

    Rectangle btnBackTopRight = { (float)GetScreenWidth() - 140, 20, 120, 35 };
    bool btnBackHover = canClickUI && CheckCollisionPointRec(mousePos, btnBackTopRight);
    DrawRectangleRec(btnBackTopRight, btnBackHover ? ORANGE : GRAY);
    DrawRectangleLines((int)btnBackTopRight.x, (int)btnBackTopRight.y, (int)btnBackTopRight.width, (int)btnBackTopRight.height, RAYWHITE);
    DrawUiText(f, "Back", btnBackTopRight.x + (btnBackTopRight.width - MeasureUiText(f, "Back", 16)) / 2.0f, btnBackTopRight.y + 9, 16, BLACK);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnBackHover) {
        state.currentScreen = AppScreen::VIEWPORT_3D;
        state.statusMsgTimer = 0.0f;
    }

    DrawUiText(f, "SYSTEM & TELEMETRY", leftLabelX, 80, 16, SKYBLUE);
    DrawUiText(f, "GRAPHICS, CAMERA & MODE", rightLabelX, 80, 16, SKYBLUE);
    DrawLine((int)cx, 80, (int)cx, 440, GRAY);

    auto DrawDropdownHeader = [&](Rectangle rect, const char* text, int dropdownId) {
        bool hover = canClickUI && CheckCollisionPointRec(mousePos, rect);
        DrawRectangleRec(rect, hover ? LIGHTGRAY : WHITE);
        DrawRectangleLines((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height, BLACK);
        DrawUiText(f, text, rect.x + 10, rect.y + 10, 14, BLACK);
        if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover) {
            state.activeSettingsDropdown = dropdownId;
            uiClickConsumed = true;
            canClickUI = false;
        }
    };

    DrawUiText(f, "Window Resolution:", leftLabelX, r1Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(resBtnRect, TextFormat("%s [v]", state.resolutions[state.selectedResolution].label), 0);

    DrawUiText(f, "Target Frame Rate:", leftLabelX, r2Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(fpsBtnRect, TextFormat("%s [v]", state.fpsOptions[state.selectedFps].label), 1);

    DrawUiText(f, "Telemetry COM Port:", leftLabelX, r3Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(comBtnRect, TextFormat("%s [v]", state.comPorts[state.selectedComPort]), 2);

    DrawUiText(f, "UART Baud Rate:", leftLabelX, r4Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(baudBtnRect, TextFormat("%i baud [v]", state.baudRates[state.selectedBaudRate]), 3);

    DrawUiText(f, "Auto-Reconnect UART:", leftLabelX, r5Y + 8, 16, RAYWHITE);
    Rectangle autoRecBtnRect = { leftBtnX, r5Y, btnW, btnH };
    bool autoRecHover = canClickUI && CheckCollisionPointRec(mousePos, autoRecBtnRect);
    DrawRectangleRec(autoRecBtnRect, state.autoReconnectUart ? (autoRecHover ? LIME : GREEN) : (autoRecHover ? GRAY : LIGHTGRAY));
    DrawRectangleLines((int)autoRecBtnRect.x, (int)autoRecBtnRect.y, (int)autoRecBtnRect.width, (int)autoRecBtnRect.height, BLACK);
    DrawUiText(f, state.autoReconnectUart ? "Auto-Reconnect: ON" : "Auto-Reconnect: OFF", autoRecBtnRect.x + 35, autoRecBtnRect.y + 10, 14, BLACK);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && autoRecHover) state.autoReconnectUart = !state.autoReconnectUart;

    DrawUiText(f, "Sensors Calibration:", leftLabelX, r6Y + 8, 16, RAYWHITE);
    Rectangle zeroBtnRect = { leftBtnX, r6Y, btnW, btnH };
    bool zeroBtnHover = canClickUI && CheckCollisionPointRec(mousePos, zeroBtnRect);
    DrawRectangleRec(zeroBtnRect, zeroBtnHover ? GOLD : ORANGE);
    DrawRectangleLines((int)zeroBtnRect.x, (int)zeroBtnRect.y, (int)zeroBtnRect.width, (int)zeroBtnRect.height, BLACK);
    DrawUiText(f, "Zero / Tare All Sensors", zeroBtnRect.x + 25, zeroBtnRect.y + 10, 14, BLACK);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && zeroBtnHover) {
        for (int i = 0; i < TOTAL_PARTS; i++) {
            state.parts[i].sensorRotX = state.parts[i].sensorRotY = state.parts[i].sensorRotZ = 0.0f;
        }
        state.statusMsgText = "All 13 sensor angles reset to zero!";
        state.statusMsgTimer = 3.0f;
    }

    DrawUiText(f, "3D Scene Theme:", rightLabelX, r1Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(themeBtnRect, TextFormat("%s [v]", state.themes[state.selectedTheme].label), 7);

    DrawUiText(f, "Scene Overlays:", rightLabelX, r2Y + 8, 16, RAYWHITE);
    Rectangle gridBtnRect = { rightBtnX, r2Y, 105, btnH };
    bool gridBtnHover = canClickUI && CheckCollisionPointRec(mousePos, gridBtnRect);
    DrawRectangleRec(gridBtnRect, state.showGroundGrid ? (gridBtnHover ? LIME : GREEN) : (gridBtnHover ? GRAY : LIGHTGRAY));
    DrawRectangleLines((int)gridBtnRect.x, (int)gridBtnRect.y, (int)gridBtnRect.width, (int)gridBtnRect.height, BLACK);
    DrawUiText(f, state.showGroundGrid ? "Grid: ON" : "Grid: OFF", gridBtnRect.x + 22, gridBtnRect.y + 10, 13, BLACK);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && gridBtnHover) state.showGroundGrid = !state.showGroundGrid;

    Rectangle wireBtnRect = { rightBtnX + 115, r2Y, 105, btnH };
    bool wireBtnHover = canClickUI && CheckCollisionPointRec(mousePos, wireBtnRect);
    DrawRectangleRec(wireBtnRect, state.showModelWireframe ? (wireBtnHover ? LIME : GREEN) : (wireBtnHover ? GRAY : LIGHTGRAY));
    DrawRectangleLines((int)wireBtnRect.x, (int)wireBtnRect.y, (int)wireBtnRect.width, (int)wireBtnRect.height, BLACK);
    DrawUiText(f, state.showModelWireframe ? "Wires: ON" : "Wires: OFF", wireBtnRect.x + 18, wireBtnRect.y + 10, 13, BLACK);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && wireBtnHover) state.showModelWireframe = !state.showModelWireframe;

    DrawUiText(f, "Camera Speed:", rightLabelX, r3Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(speedBtnRect, TextFormat("%s [v]", state.camSpeedOptions[state.selectedCamSpeed].label), 4);

    DrawUiText(f, "Camera Field of View:", rightLabelX, r4Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(fovBtnRect, TextFormat("%s [v]", state.fovOptions[state.selectedFov].label), 5);

    DrawUiText(f, "Motion Smoothing:", rightLabelX, r5Y + 8, 16, RAYWHITE);
    DrawDropdownHeader(smoothBtnRect, TextFormat("%s [v]", state.smoothingOptions[state.selectedSmoothing].label), 6);

    DrawUiText(f, "Telemetry Source:", rightLabelX, r6Y + 8, 16, RAYWHITE);
    Rectangle demoBtnRect = { rightBtnX, r6Y, btnW, btnH };
    bool demoBtnHover = canClickUI && CheckCollisionPointRec(mousePos, demoBtnRect);
    DrawRectangleRec(demoBtnRect, state.demoWaveMode ? (demoBtnHover ? SKYBLUE : BLUE) : (demoBtnHover ? GRAY : LIGHTGRAY));
    DrawRectangleLines((int)demoBtnRect.x, (int)demoBtnRect.y, (int)demoBtnRect.width, (int)demoBtnRect.height, BLACK);
    DrawUiText(f, state.demoWaveMode ? "Mode: DEMO SIMULATION" : "Mode: LIVE UART HARDWARE", demoBtnRect.x + 16, demoBtnRect.y + 10, 13, state.demoWaveMode ? RAYWHITE : BLACK);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && demoBtnHover) {
        state.demoWaveMode = !state.demoWaveMode;
        if (!state.demoWaveMode) {
            for (int i = 0; i < TOTAL_PARTS; i++) {
                state.bodyConnected[i] = false;
                state.parts[i].sensorRotX = state.parts[i].sensorRotY = state.parts[i].sensorRotZ = 0.0f;
            }
        }
    }

    // Bottom Buttons
    float bottomY = (float)GetScreenHeight() - 70.0f;
    Rectangle btnSaveProgRect = { cx - 250, bottomY, 240, 42 };
    bool btnSaveProgHover = canClickUI && CheckCollisionPointRec(mousePos, btnSaveProgRect);
    DrawRectangleRec(btnSaveProgRect, btnSaveProgHover ? LIME : GREEN);
    DrawRectangleLines((int)btnSaveProgRect.x, (int)btnSaveProgRect.y, (int)btnSaveProgRect.width, (int)btnSaveProgRect.height, BLACK);
    DrawUiText(f, "Save Program Settings", btnSaveProgRect.x + (btnSaveProgRect.width - MeasureUiText(f, "Save Program Settings", 16)) / 2.0f, btnSaveProgRect.y + 13, 16, BLACK);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnSaveProgHover) {
        SaveProgramSettings(state);
        state.statusMsgText = "All settings saved to program_settings.txt!";
        state.statusMsgTimer = 3.0f;
    }

    Rectangle btnResetProgRect = { cx + 10, bottomY, 240, 42 };
    bool btnResetProgHover = canClickUI && CheckCollisionPointRec(mousePos, btnResetProgRect);
    DrawRectangleRec(btnResetProgRect, btnResetProgHover ? RED : MAROON);
    DrawRectangleLines((int)btnResetProgRect.x, (int)btnResetProgRect.y, (int)btnResetProgRect.width, (int)btnResetProgRect.height, RAYWHITE);
    DrawUiText(f, "Reset All to Default", btnResetProgRect.x + (btnResetProgRect.width - MeasureUiText(f, "Reset All to Default", 16)) / 2.0f, btnResetProgRect.y + 13, 16, RAYWHITE);
    if (canClickUI && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnResetProgHover) {
        state.selectedResolution = 0; state.selectedFps = 1; state.selectedComPort = 2; state.selectedBaudRate = 0;
        state.showGroundGrid = true; state.showModelWireframe = true; state.selectedCamSpeed = 1; state.selectedFov = 0;
        state.selectedSmoothing = 1; state.selectedTheme = 0; state.demoWaveMode = false; state.autoReconnectUart = true;
        for (int i = 0; i < TOTAL_PARTS; i++) {
            state.bodyConnected[i] = false;
            state.parts[i].sensorRotX = state.parts[i].sensorRotY = state.parts[i].sensorRotZ = 0.0f;
        }
        ApplyWindowResolution(state.resolutions[0].width, state.resolutions[0].height);
        SetTargetFPS(state.fpsOptions[1].value);
        state.camera.fovy = state.fovOptions[0].value;
        state.statusMsgText = "All settings restored to defaults!";
        state.statusMsgTimer = 3.0f;
    }

    if (state.statusMsgTimer > 0.0f) {
        DrawUiText(f, state.statusMsgText, cx - MeasureUiText(f, state.statusMsgText, 16) / 2.0f, bottomY - 28, 16, YELLOW);
    }

    // Open Dropdown Overlay
    auto RenderDropdownList = [&](Rectangle baseRect, int count, float itemH, int currentSel, auto labelGetter) {
        for (int i = 0; i < count; i++) {
            Rectangle itemRect = { baseRect.x, baseRect.y + baseRect.height + (float)(i * itemH), baseRect.width, itemH };
            bool itemHover = CheckCollisionPointRec(mousePos, itemRect);
            DrawRectangleRec(itemRect, (i == currentSel) ? SKYBLUE : (itemHover ? LIGHTGRAY : RAYWHITE));
            DrawRectangleLines((int)itemRect.x, (int)itemRect.y, (int)itemRect.width, (int)itemRect.height, BLACK);
            DrawUiText(f, labelGetter(i), itemRect.x + 10, itemRect.y + (itemH - 14) / 2.0f, 14, BLACK);
        }
    };

    if (state.activeSettingsDropdown == 0) RenderDropdownList(resBtnRect, 4, 30, state.selectedResolution, [&](int i) { return state.resolutions[i].label; });
    else if (state.activeSettingsDropdown == 1) RenderDropdownList(fpsBtnRect, 4, 30, state.selectedFps, [&](int i) { return state.fpsOptions[i].label; });
    else if (state.activeSettingsDropdown == 2) RenderDropdownList(comBtnRect, 10, 26, state.selectedComPort, [&](int i) { return state.comPorts[i]; });
    else if (state.activeSettingsDropdown == 3) RenderDropdownList(baudBtnRect, 4, 30, state.selectedBaudRate, [&](int i) { return TextFormat("%i baud", state.baudRates[i]); });
    else if (state.activeSettingsDropdown == 4) RenderDropdownList(speedBtnRect, 4, 30, state.selectedCamSpeed, [&](int i) { return state.camSpeedOptions[i].label; });
    else if (state.activeSettingsDropdown == 5) RenderDropdownList(fovBtnRect, 3, 30, state.selectedFov, [&](int i) { return state.fovOptions[i].label; });
    else if (state.activeSettingsDropdown == 6) RenderDropdownList(smoothBtnRect, 4, 30, state.selectedSmoothing, [&](int i) { return state.smoothingOptions[i].label; });
    else if (state.activeSettingsDropdown == 7) RenderDropdownList(themeBtnRect, 4, 30, state.selectedTheme, [&](int i) { return state.themes[i].label; });
}

// ================= 4. MOTION RECORDER SCREEN =================
void DrawRecorderScreen(AppState& state, Vector2 mousePos) {
    Font f = state.uiFont;
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    int panelW = 340;
    int viewW = screenW - panelW;

    Color hudTextColor = (state.selectedTheme == 3) ? BLACK : RAYWHITE;
    Color hudSubColor  = (state.selectedTheme == 3) ? DARKGRAY : LIGHTGRAY;

    Matrix jointMatrices[TOTAL_PARTS];
    Matrix worldMatrices[TOTAL_PARTS];
    for (int i = 0; i < TOTAL_PARTS; i++) {
        jointMatrices[i] = GetPartJointMatrix(i, state);
        worldMatrices[i] = GetPartWorldMatrix(i, state);
    }

    BeginScissorMode(0, 0, viewW, screenH);
        BeginMode3D(state.camera);
            if (state.showGroundGrid) DrawGrid(50, 10.0f);
            for (int i = 0; i < TOTAL_PARTS; i++) {
                Vector3 jointPos = { jointMatrices[i].m12, jointMatrices[i].m13, jointMatrices[i].m14 };
                int pIdx = state.parentIndex[i];
                if (pIdx != -1 && state.showJointPivots) {
                    Vector3 parentJointPos = { jointMatrices[pIdx].m12, jointMatrices[pIdx].m13, jointMatrices[pIdx].m14 };
                    DrawLine3D(parentJointPos, jointPos, YELLOW);
                    DrawSphere(jointPos, 0.55f, WHITE);
                }
                if (state.isLoaded[i]) {
                    rlPushMatrix();
                        rlMultMatrixf(MatrixToFloat(worldMatrices[i]));
                        DrawModel(state.models[i], (Vector3){0, 0, 0}, state.parts[i].scale, state.partColors[i]);
                        if (state.showModelWireframe) DrawModelWires(state.models[i], (Vector3){0, 0, 0}, state.parts[i].scale, BLACK);
                    rlPopMatrix();
                }
            }
        EndMode3D();

        DrawUiText(f, "HS-1 LIVE SKELETON VIEWPORT", 20, 18, 22, hudTextColor);
        DrawUiText(f, "Hold RMB + Mouse to orbit | Arrows to move | R to reset camera", 20, 46, 14, hudSubColor);

        if (state.isRecording) {
            DrawRectangle(20, 72, 165, 28, (Color){ 180, 20, 20, 220 });
            DrawRectangleLines(20, 72, 165, 28, RAYWHITE);
            if ((int)(GetTime() * 4.0) % 2 == 0) DrawCircle(36, 86, 6.0f, WHITE);
            DrawUiText(f, "REC IN PROGRESS", 50, 79, 14, RAYWHITE);
        } else if (state.isPlaying) {
            DrawRectangle(20, 72, 195, 28, state.isPaused ? (Color){ 180, 130, 20, 220 } : (Color){ 20, 140, 40, 220 });
            DrawRectangleLines(20, 72, 195, 28, RAYWHITE);
            DrawUiText(f, state.isPaused ? "PAUSED (SCRUBBING)" : TextFormat("PLAYBACK (%.1fx)", state.playbackSpeed), 30, 79, 14, RAYWHITE);
        }
    EndScissorMode();

    float px = (float)viewW;
    DrawRectangle((int)px, 0, panelW, screenH, (Color){ 26, 30, 36, 255 });
    DrawLine((int)px, 0, (int)px, screenH, SKYBLUE);
    DrawUiText(f, "MOTION RECORDER", px + 20, 20, 20, RAYWHITE);

    Rectangle btnBackRec = { px + panelW - 115.0f, 16.0f, 98.0f, 32.0f };
    bool btnBackRecHover = CheckCollisionPointRec(mousePos, btnBackRec);
    DrawRectangleRec(btnBackRec, btnBackRecHover ? ORANGE : GRAY);
    DrawRectangleLines((int)btnBackRec.x, (int)btnBackRec.y, (int)btnBackRec.width, (int)btnBackRec.height, RAYWHITE);
    DrawUiText(f, "Back", btnBackRec.x + (btnBackRec.width - MeasureUiText(f, "Back", 15)) / 2.0f, btnBackRec.y + 9, 15, BLACK);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnBackRecHover) {
        state.currentScreen = AppScreen::VIEWPORT_3D;
        state.isRecording = false;
        state.isPaused = false;
        state.isDraggingTimeline = false;
        if (state.isPlaying) { state.isPlaying = false; state.demoWaveMode = state.savedDemoStateBeforePlay; }
    }

    DrawLine((int)px + 15, 60, (int)px + panelW - 15, 60, GRAY);

    float durationSec = state.recordedFrames.empty() ? 0.0f : state.recordedFrames.back().timestamp;
    DrawUiText(f, "Status:", px + 20, 72, 15, LIGHTGRAY);
    DrawUiText(f, state.isRecording ? "RECORDING" : (state.isPlaying ? (state.isPaused ? "PAUSED" : "PLAYING") : "READY / IDLE"),
               px + 95, 72, 15, state.isRecording ? RED : (state.isPlaying ? (state.isPaused ? GOLD : LIME) : SKYBLUE));

    DrawUiText(f, "Frames:", px + 20, 96, 15, LIGHTGRAY);
    DrawUiText(f, TextFormat("%i (Frame #%i)", (int)state.recordedFrames.size(), state.playbackFrameIndex), px + 95, 96, 15, RAYWHITE);

    DrawUiText(f, "Time:", px + 20, 120, 15, LIGHTGRAY);
    DrawUiText(f, TextFormat("%.2f / %.2f s", state.playbackTime, durationSec), px + 95, 120, 15, RAYWHITE);

    DrawUiText(f, "Source:", px + 20, 144, 15, LIGHTGRAY);
    DrawUiText(f, state.demoWaveMode ? "DEMO SIMULATION" : state.comPorts[state.selectedComPort], px + 95, 144, 15, GOLD);

    // Interactive Timeline Scrubber Bar
    float barX = px + 20.0f, barY = 172.0f, barW = panelW - 40.0f, barH = 18.0f;
    Rectangle timelineRect = { barX, barY, barW, barH };
    DrawRectangleRec(timelineRect, DARKGRAY);
    DrawRectangleLines((int)barX, (int)barY, (int)barW, (int)barH, GRAY);

    if (!state.recordedFrames.empty() && durationSec > 0.001f) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePos, timelineRect) && !state.isRecording) {
            if (!state.isPlaying) {
                state.savedDemoStateBeforePlay = state.demoWaveMode;
                state.demoWaveMode = false;
                state.isPlaying = true;
            }
            state.isDraggingTimeline = true;
            state.isPaused = true;
        }
        if (state.isDraggingTimeline) {
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                float norm = Clamp((mousePos.x - barX) / barW, 0.0f, 1.0f);
                state.playbackTime = norm * durationSec;
            } else {
                state.isDraggingTimeline = false;
            }
        }

        // Highlight active Trim region [A .. B]
        float endT = (state.trimEndTime > state.trimStartTime && state.trimEndTime <= durationSec) ? state.trimEndTime : durationSec;
        float startX = barX + (Clamp(state.trimStartTime, 0.0f, durationSec) / durationSec) * barW;
        float endX   = barX + (endT / durationSec) * barW;
        DrawRectangle((int)startX, (int)barY + 1, (int)(endX - startX), (int)barH - 2, (Color){ 40, 110, 160, 180 });

        // Current Playhead Cursor
        float progress = Clamp(state.playbackTime / durationSec, 0.0f, 1.0f);
        float headX = barX + progress * barW;
        DrawRectangle((int)headX - 3, (int)barY - 2, 6, (int)barH + 4, state.isRecording ? RED : GOLD);
    }

    // Trim Controls Row: [Set A] [Set B] [TRIM]
    float trimBtnW = (barW - 12.0f) / 3.0f;
    Rectangle btnSetA = { barX, 196.0f, trimBtnW, 24.0f };
    Rectangle btnSetB = { barX + trimBtnW + 6.0f, 196.0f, trimBtnW, 24.0f };
    Rectangle btnTrim = { barX + (trimBtnW + 6.0f) * 2.0f, 196.0f, trimBtnW, 24.0f };

    auto DrawMiniBtn = [&](Rectangle r, const char* txt, Color bg) {
        bool hov = CheckCollisionPointRec(mousePos, r);
        DrawRectangleRec(r, hov ? GOLD : bg);
        DrawRectangleLines((int)r.x, (int)r.y, (int)r.width, (int)r.height, BLACK);
        DrawUiText(f, txt, r.x + (r.width - MeasureUiText(f, txt, 12)) / 2.0f, r.y + 6, 12, hov ? BLACK : RAYWHITE);
        return (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hov);
    };

    if (DrawMiniBtn(btnSetA, TextFormat("A: %.1fs", state.trimStartTime), DARKGRAY) && !state.recordedFrames.empty()) {
        state.trimStartTime = state.playbackTime;
    }
    if (DrawMiniBtn(btnSetB, TextFormat("B: %.1fs", (state.trimEndTime > 0.0f) ? state.trimEndTime : durationSec), DARKGRAY) && !state.recordedFrames.empty()) {
        state.trimEndTime = state.playbackTime;
    }
    if (DrawMiniBtn(btnTrim, "TRIM [A-B]", MAROON) && !state.recordedFrames.empty()) {
        float endT = (state.trimEndTime > state.trimStartTime) ? state.trimEndTime : durationSec;
        std::vector<MotionFrame> trimmed;
        for (const auto& fr : state.recordedFrames) {
            if (fr.timestamp >= state.trimStartTime && fr.timestamp <= endT) {
                MotionFrame copy = fr;
                copy.timestamp -= state.trimStartTime;
                trimmed.push_back(copy);
            }
        }
        if (!trimmed.empty()) {
            state.recordedFrames = trimmed;
            state.trimStartTime = 0.0f;
            state.trimEndTime = trimmed.back().timestamp;
            state.playbackTime = 0.0f;
            state.playbackFrameIndex = 0;
            state.recorderMsgText = TextFormat("Trimmed to %i frames!", (int)trimmed.size());
            state.recorderMsgTimer = 3.0f;
        }
    }

    // Playback Speed Row
    DrawUiText(f, "Playback Speed:", px + 20, 232, 14, LIGHTGRAY);
    float speeds[3] = { 0.5f, 1.0f, 2.0f };
    const char* speedLabels[3] = { "0.5x", "1.0x", "2.0x" };
    for (int s = 0; s < 3; s++) {
        Rectangle sBtn = { px + 140.0f + s * 60.0f, 227.0f, 54.0f, 24.0f };
        bool sHover = CheckCollisionPointRec(mousePos, sBtn);
        bool isSelectedSpeed = (fabsf(state.playbackSpeed - speeds[s]) < 0.05f);
        DrawRectangleRec(sBtn, isSelectedSpeed ? SKYBLUE : (sHover ? GRAY : DARKGRAY));
        DrawRectangleLines((int)sBtn.x, (int)sBtn.y, (int)sBtn.width, (int)sBtn.height, BLACK);
        DrawUiText(f, speedLabels[s], sBtn.x + 12, sBtn.y + 5, 13, isSelectedSpeed ? BLACK : RAYWHITE);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && sHover) state.playbackSpeed = speeds[s];
    }

    float btnX = px + 25.0f, btnW = panelW - 50.0f, btnH = 38.0f, curY = 264.0f, gapY = 10.0f;

    auto DrawRecBtn = [&](float y, float h, const char* lbl, int fSize, Color col, Color hoverCol, Color txtCol) {
        Rectangle r = { btnX, y, btnW, h };
        bool hover = CheckCollisionPointRec(mousePos, r);
        DrawRectangleRec(r, hover ? hoverCol : col);
        DrawRectangleLines((int)r.x, (int)r.y, (int)r.width, (int)r.height, RAYWHITE);
        DrawUiText(f, lbl, r.x + (r.width - MeasureUiText(f, lbl, fSize)) / 2.0f, r.y + (h - fSize) / 2.0f, fSize, txtCol);
        return (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover);
    };

    if (DrawRecBtn(curY, btnH, "REC (Start Capture)", 15, state.isRecording ? RED : (Color){ 170, 30, 30, 255 }, MAROON, RAYWHITE)) {
        if (state.isPlaying) { state.isPlaying = false; state.demoWaveMode = state.savedDemoStateBeforePlay; }
        state.recordedFrames.clear();
        state.isRecording = true;
        state.isPaused = false;
        state.trimStartTime = 0.0f;
        state.trimEndTime = 0.0f;
        state.recordStartTime = (float)GetTime();
        state.playbackFrameIndex = 0; state.playbackTime = 0.0f;
        state.recorderMsgText = "Recording started..."; state.recorderMsgTimer = 2.5f;
    }
    curY += btnH + gapY;

    // Split row: [PLAY] and [PAUSE]
    float halfBtnW = (btnW - 8.0f) / 2.0f;
    Rectangle playRect  = { btnX, curY, halfBtnW, btnH };
    Rectangle pauseRect = { btnX + halfBtnW + 8.0f, curY, halfBtnW, btnH };

    bool hoverPlay = CheckCollisionPointRec(mousePos, playRect);
    DrawRectangleRec(playRect, hoverPlay ? GREEN : ((state.isPlaying && !state.isPaused) ? LIME : DARKGREEN));
    DrawRectangleLines((int)playRect.x, (int)playRect.y, (int)playRect.width, (int)playRect.height, RAYWHITE);
    DrawUiText(f, "PLAY", playRect.x + (playRect.width - MeasureUiText(f, "PLAY", 15)) / 2.0f, playRect.y + 11, 15, (state.isPlaying && !state.isPaused) ? BLACK : RAYWHITE);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverPlay) {
        if (!state.recordedFrames.empty()) {
            state.isRecording = false;
            if (!state.isPlaying) {
                state.savedDemoStateBeforePlay = state.demoWaveMode;
                state.demoWaveMode = false;
                state.playbackFrameIndex = 0;
                state.playbackTime = 0.0f;
            }
            state.isPlaying = true;
            state.isPaused = false;
            state.recorderMsgText = "Playing trajectory..."; state.recorderMsgTimer = 2.0f;
        } else {
            state.recorderMsgText = "No frames! Press REC or SELECT CSV."; state.recorderMsgTimer = 3.0f;
        }
    }

    bool hoverPause = CheckCollisionPointRec(mousePos, pauseRect);
    DrawRectangleRec(pauseRect, hoverPause ? GOLD : (state.isPaused ? ORANGE : DARKGRAY));
    DrawRectangleLines((int)pauseRect.x, (int)pauseRect.y, (int)pauseRect.width, (int)pauseRect.height, RAYWHITE);
    DrawUiText(f, state.isPaused ? "PAUSED" : "PAUSE", pauseRect.x + (pauseRect.width - MeasureUiText(f, state.isPaused ? "PAUSED" : "PAUSE", 15)) / 2.0f, pauseRect.y + 11, 15, state.isPaused ? BLACK : RAYWHITE);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverPause && state.isPlaying) {
        state.isPaused = !state.isPaused;
    }
    curY += btnH + gapY;

    if (DrawRecBtn(curY, btnH, "STOP (Reset to 0.0s)", 15, GRAY, LIGHTGRAY, BLACK)) {
        if (state.isRecording || state.isPlaying || state.isPaused) {
            state.isRecording = false;
            state.isPaused = false;
            state.playbackTime = 0.0f;
            state.playbackFrameIndex = 0;
            if (state.isPlaying) { state.isPlaying = false; state.demoWaveMode = state.savedDemoStateBeforePlay; }
            state.recorderMsgText = TextFormat("Stopped (%i frames)", (int)state.recordedFrames.size());
            state.recorderMsgTimer = 3.0f;
        }
    }
    curY += btnH + gapY;

    if (DrawRecBtn(curY, btnH, "EXPORT CSV", 15, BLUE, SKYBLUE, RAYWHITE)) {
        if (!state.recordedFrames.empty()) {
            if (ExportMotionCsvToFile("hs1_motion_record.csv", state.recordedFrames)) {
                state.selectedRecordCsvPath = "hs1_motion_record.csv";
                state.recorderMsgText = "Saved: hs1_motion_record.csv"; state.recorderMsgTimer = 3.5f;
            }
        } else {
            state.recorderMsgText = "Nothing to export! Press REC first."; state.recorderMsgTimer = 3.0f;
        }
    }
    curY += btnH + gapY;

    if (DrawRecBtn(curY, 36.0f, "SELECT CSV FILE FROM PC...", 14, (Color){ 45, 95, 145, 255 }, SKYBLUE, RAYWHITE)) {
        std::string picked = OpenCsvFileDialog();
        if (!picked.empty()) {
            state.selectedRecordCsvPath = picked;
            std::vector<MotionFrame> loaded;
            if (LoadMotionCsvFromFile(state.selectedRecordCsvPath, loaded)) {
                state.isRecording = false; state.isPlaying = false; state.isPaused = false;
                state.recordedFrames = loaded; state.playbackFrameIndex = 0; state.playbackTime = 0.0f;
                state.trimStartTime = 0.0f; state.trimEndTime = loaded.back().timestamp;
                state.recorderMsgText = TextFormat("Loaded %i frames!", (int)state.recordedFrames.size());
                state.recorderMsgTimer = 3.5f;
            } else {
                state.recorderMsgText = "Selected CSV is empty or invalid!"; state.recorderMsgTimer = 3.5f;
            }
        }
    }
    curY += 42.0f;

    std::string shortCsvName = GetShortFileName(state.selectedRecordCsvPath);
    DrawUiText(f, TextFormat("File: %s", shortCsvName.c_str()), btnX, curY, 13, SKYBLUE);
    curY += 18.0f;

    if (DrawRecBtn(curY, 34.0f, "RELOAD SELECTED CSV", 13, DARKGRAY, GOLD, RAYWHITE)) {
        std::vector<MotionFrame> loaded;
        if (LoadMotionCsvFromFile(state.selectedRecordCsvPath, loaded)) {
            state.isRecording = false; state.isPlaying = false; state.isPaused = false;
            state.recordedFrames = loaded; state.playbackFrameIndex = 0; state.playbackTime = 0.0f;
            state.trimStartTime = 0.0f; state.trimEndTime = loaded.back().timestamp;
            state.recorderMsgText = TextFormat("Loaded %i frames from CSV!", (int)state.recordedFrames.size());
            state.recorderMsgTimer = 3.5f;
        } else {
            state.recorderMsgText = "File not found or invalid CSV!"; state.recorderMsgTimer = 3.5f;
        }
    }

    if (state.recorderMsgTimer > 0.0f) {
        DrawUiText(f, state.recorderMsgText.c_str(), px + 25, curY + 40, 14, YELLOW);
    }
}

// ================= 5. 2D BODY MAP SCREEN =================
void Draw2DMapScreen(AppState& state, Vector2 mousePos) {
    Font f = state.uiFont;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), BLACK);
    DrawUiText(f, "HS-1 EXOSKELETON - 2D BODY CONNECTION STATUS", 50, 30, 24, RAYWHITE);
    DrawUiText(f, "Green = Connected to Real Block | White = Disconnected", 50, 60, 15, LIGHTGRAY);

    struct BodyBox2D { const char* label; Rectangle rect; int partIndex; };
    float cx = GetScreenWidth() / 2.0f;

    BodyBox2D layout[TOTAL_PARTS] = {
        { "Right Biceps",    { cx - 220, 180, 130, 45 }, 0  },
        { "Body / Torso",    { cx - 75,  180, 150, 50 }, 1  },
        { "Right Forearm",   { cx - 220, 240, 130, 45 }, 2  },
        { "Right Hand",      { cx - 220, 300, 130, 40 }, 3  },
        { "Right Foot",      { cx - 110, 500, 100, 40 }, 4  },
        { "Right Leg High",  { cx - 110, 380, 100, 50 }, 5  },
        { "Right Leg Low",   { cx - 110, 440, 100, 50 }, 6  },
        { "Left Biceps",     { cx + 90,  180, 130, 45 }, 7  },
        { "Left Forearm",    { cx + 90,  240, 130, 45 }, 8  },
        { "Left Hand",       { cx + 90,  300, 130, 40 }, 9  },
        { "Left Foot",       { cx + 10,  500, 100, 40 }, 10 },
        { "Left Leg High",   { cx + 10,  380, 100, 50 }, 11 },
        { "Left Leg Low",    { cx + 10,  440, 100, 50 }, 12 }
    };

    for (int i = 0; i < TOTAL_PARTS; i++) {
        bool isConnected = state.bodyConnected[layout[i].partIndex];
        DrawRectangleRec(layout[i].rect, isConnected ? GREEN : WHITE);
        DrawRectangleLines((int)layout[i].rect.x, (int)layout[i].rect.y, (int)layout[i].rect.width, (int)layout[i].rect.height, BLACK);
        int textWidth = MeasureUiText(f, layout[i].label, 13);
        DrawUiText(f, layout[i].label, layout[i].rect.x + (layout[i].rect.width - textWidth) / 2.0f, layout[i].rect.y + 16, 13, BLACK);
    }

    Rectangle btnBackTo3D = { cx - 110, (float)GetScreenHeight() - 60, 220, 40 };
    bool btnBackHover = CheckCollisionPointRec(mousePos, btnBackTo3D);
    DrawRectangleRec(btnBackTo3D, btnBackHover ? ORANGE : DARKGRAY);
    DrawRectangleLines((int)btnBackTo3D.x, (int)btnBackTo3D.y, (int)btnBackTo3D.width, (int)btnBackTo3D.height, RAYWHITE);
    DrawUiText(f, "Back to 3D", btnBackTo3D.x + (btnBackTo3D.width - MeasureUiText(f, "Back to 3D", 15)) / 2.0f, btnBackTo3D.y + 12, 15, RAYWHITE);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && btnBackHover) {
        state.currentScreen = AppScreen::VIEWPORT_3D;
    }
}