#include "skeleton_kinematics.h"
#include "stl_loader.h"
#include <fstream>

bool SetupPortableWorkingDirectory() {
    const char* appDir = GetApplicationDirectory();
    if (appDir != nullptr) ChangeDirectory(appDir);

    if (DirectoryExists("Models")) return true;
    if (DirectoryExists("../Models")) { ChangeDirectory(".."); return true; }
    if (DirectoryExists("../../Models")) { ChangeDirectory("../.."); return true; }
    return false;
}

void ApplyWindowResolution(int width, int height) {
    int monitor = GetCurrentMonitor();
    int monW = GetMonitorWidth(monitor);
    int monH = GetMonitorHeight(monitor);

    if (width >= 1920 || (width >= monW && height >= monH)) {
        ClearWindowState(FLAG_WINDOW_TOPMOST);
        SetWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(width, height);
        SetWindowPosition(0, 0);
    } else {
        ClearWindowState(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TOPMOST);
        SetWindowSize(width, height);
        SetWindowPosition((monW - width) / 2, (monH - height) / 2);
    }
}

Font LoadCrispFont(int baseSize) {
    const char* fontPaths[] = {
        "Fonts/font.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/segoeui.ttf"
    };

    for (const char* path : fontPaths) {
        if (FileExists(path)) {
            Font f = LoadFontEx(path, baseSize, nullptr, 400);
            if (f.texture.id != 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_POINT);
                return f;
            }
        }
    }

    Font def = GetFontDefault();
    SetTextureFilter(def.texture, TEXTURE_FILTER_POINT);
    return def;
}

void LoadAllBodyModels(AppState& state) {
    const char* modelFiles[TOTAL_PARTS] = {
        "Models/Biceps_2_0.stl",
        "Models/Body_2_1.stl",
        "Models/Forearm_2_0.stl",
        "Models/Hand_2_0.stl",
        "Models/Leg_Foot_2_0.stl",
        "Models/Leg_Higher_2_0.stl",
        "Models/Leg_Lower_2_0.stl",
        "Models/Biceps_Left_2_0.stl",
        "Models/Forearm_Left_2_0.stl",
        "Models/Hand_Left_2_0.stl",
        "Models/Leg_Foot_Left_2_0.stl",
        "Models/Leg_Higher_Left_2_0.stl",
        "Models/Leg_Lower_Left_2_0.stl"
    };

    state.loadedModelsCount = 0;
    for (int i = 0; i < TOTAL_PARTS; i++) {
        state.models[i] = LoadBinarySTL(modelFiles[i]);
        state.isLoaded[i] = (state.models[i].meshCount > 0);
        if (state.isLoaded[i]) state.loadedModelsCount++;
    }
}

void UnloadAllBodyModels(AppState& state) {
    for (int i = 0; i < TOTAL_PARTS; i++) {
        if (state.isLoaded[i]) UnloadModel(state.models[i]);
    }
}

void LoadProgramSettings(AppState& state) {
    std::ifstream progIn("program_settings.txt");
    if (!progIn.is_open()) return;

    int savedRes = 0, savedFps = 1, savedCom = 2, savedBaud = 0;
    int savedGrid = 1, savedWire = 1;
    int savedSpeed = 1, savedFov = 0, savedSmooth = 1;
    int savedTheme = 0, savedDemo = 0, savedAutoRec = 1;

    if (progIn >> savedRes >> savedFps >> savedCom >> savedBaud >> savedGrid >> savedWire
               >> savedSpeed >> savedFov >> savedSmooth >> savedTheme >> savedDemo >> savedAutoRec
               >> state.keyForward >> state.keyBackward >> state.keyLeft >> state.keyRight
               >> state.keyUpCam >> state.keyDownCam) {
        if (savedRes >= 0 && savedRes < 4)       state.selectedResolution = savedRes;
        if (savedFps >= 0 && savedFps < 4)       state.selectedFps = savedFps;
        if (savedCom >= 0 && savedCom < 10)      state.selectedComPort = savedCom;
        if (savedBaud >= 0 && savedBaud < 4)     state.selectedBaudRate = savedBaud;
        state.showGroundGrid = (savedGrid != 0);
        state.showModelWireframe = (savedWire != 0);
        if (savedSpeed >= 0 && savedSpeed < 4)   state.selectedCamSpeed = savedSpeed;
        if (savedFov >= 0 && savedFov < 3)       state.selectedFov = savedFov;
        if (savedSmooth >= 0 && savedSmooth < 4) state.selectedSmoothing = savedSmooth;
        if (savedTheme >= 0 && savedTheme < 4)   state.selectedTheme = savedTheme;
        state.demoWaveMode = (savedDemo != 0);
        state.autoReconnectUart = (savedAutoRec != 0);
    }
    progIn.close();
}

void SaveProgramSettings(const AppState& state) {
    std::ofstream progOut("program_settings.txt");
    if (!progOut.is_open()) return;

    progOut << state.selectedResolution << " " << state.selectedFps << " " << state.selectedComPort << " "
            << state.selectedBaudRate << " " << (state.showGroundGrid ? 1 : 0) << " " << (state.showModelWireframe ? 1 : 0) << " "
            << state.selectedCamSpeed << " " << state.selectedFov << " " << state.selectedSmoothing << " "
            << state.selectedTheme << " " << (state.demoWaveMode ? 1 : 0) << " " << (state.autoReconnectUart ? 1 : 0) << " "
            << state.keyForward << " " << state.keyBackward << " " << state.keyLeft << " " << state.keyRight << " "
            << state.keyUpCam << " " << state.keyDownCam << "\n";
    progOut.close();
}

void LoadExoskeletonConfig(AppState& state) {
    std::ifstream inFile("exoskeleton_config.txt");
    if (!inFile.is_open()) return;

    Vector3 loadedWorldPos[TOTAL_PARTS];
    for (int i = 0; i < TOTAL_PARTS; i++) {
        inFile >> loadedWorldPos[i].x >> loadedWorldPos[i].y >> loadedWorldPos[i].z
               >> state.parts[i].rotX >> state.parts[i].rotY >> state.parts[i].rotZ >> state.parts[i].scale;
    }
    inFile.close();

    for (int i = 0; i < TOTAL_PARTS; i++) {
        state.parts[i].sensorRotX = 0.0f;
        state.parts[i].sensorRotY = 0.0f;
        state.parts[i].sensorRotZ = 0.0f;

        int pIdx = state.parentIndex[i];
        if (pIdx == -1) {
            state.parts[i].pos = loadedWorldPos[i];
        } else {
            state.parts[i].pos = Vector3Subtract(loadedWorldPos[i], loadedWorldPos[pIdx]);
        }
    }
}

void SaveExoskeletonConfig(const AppState& state) {
    std::ofstream outFile("exoskeleton_config.txt");
    if (!outFile.is_open()) return;

    for (int i = 0; i < TOTAL_PARTS; i++) {
        Matrix jMat = GetPartJointMatrix(i, state);
        outFile << jMat.m12 << " " << jMat.m13 << " " << jMat.m14 << " "
                << state.parts[i].rotX << " " << state.parts[i].rotY << " " << state.parts[i].rotZ << " " << state.parts[i].scale << "\n";
    }
    outFile.close();
}

Matrix GetPartJointMatrix(int index, const AppState& state) {
    Matrix dynRot = MatrixMultiply(
        MatrixMultiply(MatrixRotateZ(state.parts[index].sensorRotZ * DEG2RAD), MatrixRotateY(state.parts[index].sensorRotY * DEG2RAD)),
        MatrixRotateX(state.parts[index].sensorRotX * DEG2RAD)
    );
    Matrix matTrans = MatrixTranslate(state.parts[index].pos.x, state.parts[index].pos.y, state.parts[index].pos.z);
    Matrix jointLocal = MatrixMultiply(dynRot, matTrans);

    int parent = state.parentIndex[index];
    if (parent != -1) {
        return MatrixMultiply(jointLocal, GetPartJointMatrix(parent, state));
    }
    return jointLocal;
}

Matrix GetPartWorldMatrix(int index, const AppState& state) {
    Matrix baseRot = MatrixMultiply(
        MatrixMultiply(MatrixRotateZ(state.parts[index].rotZ * DEG2RAD), MatrixRotateY(state.parts[index].rotY * DEG2RAD)),
        MatrixRotateX(state.parts[index].rotX * DEG2RAD)
    );
    return MatrixMultiply(baseRot, GetPartJointMatrix(index, state));
}