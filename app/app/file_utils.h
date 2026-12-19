#pragma once
#include "app_state.h"
#include <string>
#include <vector>

std::string OpenCsvFileDialog();
std::string GetShortFileName(const std::string& fullPath);
bool LoadMotionCsvFromFile(const std::string& filePath, std::vector<MotionFrame>& outFrames);
bool ExportMotionCsvToFile(const std::string& filePath, const std::vector<MotionFrame>& frames);