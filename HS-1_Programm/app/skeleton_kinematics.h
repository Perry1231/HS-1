#pragma once
#include "app_state.h"

bool SetupPortableWorkingDirectory();
void ApplyWindowResolution(int width, int height);
Font LoadCrispFont(int baseSize);

void LoadAllBodyModels(AppState& state);
void UnloadAllBodyModels(AppState& state);

void LoadProgramSettings(AppState& state);
void SaveProgramSettings(const AppState& state);
void LoadExoskeletonConfig(AppState& state);
void SaveExoskeletonConfig(const AppState& state);

Matrix GetPartJointMatrix(int index, const AppState& state);
Matrix GetPartWorldMatrix(int index, const AppState& state);