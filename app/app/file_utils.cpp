#include "file_utils.h"
#include <fstream>
#include <sstream>
#include <cstdio>

std::string OpenCsvFileDialog() {
#ifdef _WIN32
    const char* cmd =
        "powershell -NoProfile -Command \""
        "Add-Type -AssemblyName System.Windows.Forms; "
        "$f = New-Object System.Windows.Forms.OpenFileDialog; "
        "$f.Filter = 'CSV Motion Files (*.csv)|*.csv|All Files (*.*)|*.*'; "
        "$f.Title = 'Select HS-1 Motion Recording (.csv)'; "
        "if ($f.ShowDialog() -eq 'OK') { Write-Output $f.FileName }\"";

    FILE* pipe = _popen(cmd, "r");
    if (!pipe) return "";

    char buffer[1024];
    std::string result;
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }
    _pclose(pipe);

    while (!result.empty() && (result.back() == '\n' || result.back() == '\r' || result.back() == ' ')) {
        result.pop_back();
    }
    return result;
#else
    return "";
#endif
}

std::string GetShortFileName(const std::string& fullPath) {
    size_t pos = fullPath.find_last_of("\\/");
    if (pos != std::string::npos) return fullPath.substr(pos + 1);
    return fullPath;
}

bool LoadMotionCsvFromFile(const std::string& filePath, std::vector<MotionFrame>& outFrames) {
    std::ifstream csvIn(filePath);
    if (!csvIn.is_open()) return false;

    std::string line;
    std::getline(csvIn, line); // skip header
    std::vector<MotionFrame> loaded;

    while (std::getline(csvIn, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string cell;
        MotionFrame mf;

        if (!std::getline(ss, cell, ',')) continue;
        if (!std::getline(ss, cell, ',')) continue;
        try {
            mf.timestamp = std::stof(cell);
        } catch (...) {
            continue;
        }

        bool validRow = true;
        for (int p = 0; p < TOTAL_PARTS; p++) {
            try {
                if (!std::getline(ss, cell, ',')) { validRow = false; break; }
                mf.angles[p].x = std::stof(cell);
                if (!std::getline(ss, cell, ',')) { validRow = false; break; }
                mf.angles[p].y = std::stof(cell);
                if (!std::getline(ss, cell, ',')) { validRow = false; break; }
                mf.angles[p].z = std::stof(cell);
            } catch (...) {
                validRow = false;
                break;
            }
        }
        if (validRow) loaded.push_back(mf);
    }
    csvIn.close();

    if (loaded.empty()) return false;
    outFrames = loaded;
    return true;
}

bool ExportMotionCsvToFile(const std::string& filePath, const std::vector<MotionFrame>& frames) {
    std::ofstream csvOut(filePath);
    if (!csvOut.is_open()) return false;

    csvOut << "Frame,Timestamp_s";
    for (int p = 0; p < TOTAL_PARTS; p++) {
        csvOut << ",Part" << p << "_Pitch,Part" << p << "_Yaw,Part" << p << "_Roll";
    }
    csvOut << "\n";

    for (size_t f = 0; f < frames.size(); f++) {
        csvOut << f << "," << frames[f].timestamp;
        for (int p = 0; p < TOTAL_PARTS; p++) {
            csvOut << "," << frames[f].angles[p].x
                   << "," << frames[f].angles[p].y
                   << "," << frames[f].angles[p].z;
        }
        csvOut << "\n";
    }
    csvOut.close();
    return true;
}