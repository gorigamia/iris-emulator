#include "AppSettings.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

AppSettings& AppSettings::instance()
{
    static AppSettings s;
    return s;
}

bool AppSettings::load(const std::string& path)
{
    if (!path.empty()) {
        m_filePath = path;
    } else {
#ifdef _WIN32
        char buf[MAX_PATH];
        if (SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, buf) == S_OK) {
            m_filePath = std::string(buf) + "\\IrisEmulator\\settings.json";
        } else {
            m_filePath = "settings.json";
        }
#else
        const char* home = getenv("HOME");
        m_filePath = home ? std::string(home) + "/.config/irisemulator/settings.json" : "settings.json";
#endif
    }

    std::ifstream f(m_filePath);
    if (!f.is_open())
        return false;

    // Simple line-based key=value JSON reader (replaces full JSON parser)
    // Format: {"key":"value","key2":"value2"}
    m_values.clear();
    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    // Minimal JSON object parser
    size_t pos = 0;
    while ((pos = content.find('"', pos)) != std::string::npos) {
        size_t keyStart = pos + 1;
        size_t keyEnd = content.find('"', keyStart);
        if (keyEnd == std::string::npos) break;
        std::string key = content.substr(keyStart, keyEnd - keyStart);

        size_t colon = content.find(':', keyEnd + 1);
        if (colon == std::string::npos) break;

        size_t valStart = content.find_first_of("\"0123456789tfn[", colon + 1);
        if (valStart == std::string::npos) break;

        std::string val;
        if (content[valStart] == '"') {
            size_t valEnd = content.find('"', valStart + 1);
            if (valEnd == std::string::npos) break;
            val = content.substr(valStart + 1, valEnd - valStart - 1);
            pos = valEnd + 1;
        } else {
            size_t valEnd = content.find_first_of(",}\n", valStart + 1);
            if (valEnd == std::string::npos) valEnd = content.size();
            val = content.substr(valStart, valEnd - valStart);
            pos = valEnd;
        }

        // Unescape common sequences
        size_t e = 0;
        while ((e = val.find("\\\"", e)) != std::string::npos) { val.replace(e, 2, "\""); e++; }
        e = 0;
        while ((e = val.find("\\\\", e)) != std::string::npos) { val.replace(e, 2, "\\"); e++; }
        while ((e = val.find("\\n", e)) != std::string::npos) { val.replace(e, 2, "\n"); e++; }

        m_values[key] = val;
    }

    return true;
}

bool AppSettings::save()
{
    // Create directory if needed
    size_t slash = m_filePath.find_last_of("/\\");
    if (slash != std::string::npos) {
        std::string dir = m_filePath.substr(0, slash);
#ifdef _WIN32
        CreateDirectoryA(dir.c_str(), nullptr);
#else
        mkdir(dir.c_str(), 0755);
#endif
    }

    std::ofstream f(m_filePath);
    if (!f.is_open())
        return false;

    f << "{\n";
    bool first = true;
    for (const auto& [key, val] : m_values) {
        if (!first) f << ",\n";
        first = false;

        // Escape string values
        std::string escaped;
        escaped.reserve(val.size());
        for (char c : val) {
            switch (c) {
            case '"':  escaped += "\\\""; break;
            case '\\': escaped += "\\\\"; break;
            case '\n': escaped += "\\n"; break;
            default:   escaped += c;
            }
        }
        f << "  \"" << key << "\": \"" << escaped << "\"";
    }
    f << "\n}\n";
    return true;
}

std::string AppSettings::getString(const std::string& key, const std::string& defaultVal) const
{
    auto it = m_values.find(key);
    return (it != m_values.end()) ? it->second : defaultVal;
}

void AppSettings::setString(const std::string& key, const std::string& val)
{
    m_values[key] = val;
}

bool AppSettings::getBool(const std::string& key, bool defaultVal) const
{
    auto it = m_values.find(key);
    if (it == m_values.end()) return defaultVal;
    return (it->second == "true" || it->second == "1");
}

void AppSettings::setBool(const std::string& key, bool val)
{
    m_values[key] = val ? "true" : "false";
}

int AppSettings::getInt(const std::string& key, int defaultVal) const
{
    auto it = m_values.find(key);
    if (it == m_values.end()) return defaultVal;
    return std::stoi(it->second);
}

void AppSettings::setInt(const std::string& key, int val)
{
    m_values[key] = std::to_string(val);
}

std::vector<std::string> AppSettings::getStringList(const std::string& key) const
{
    auto it = m_values.find(key);
    if (it == m_values.end()) return {};

    std::vector<std::string> result;
    std::string s = it->second;
    // Format: ["item1","item2"]
    size_t pos = 0;
    while ((pos = s.find('"', pos)) != std::string::npos) {
        size_t start = pos + 1;
        size_t end = s.find('"', start);
        if (end == std::string::npos) break;
        result.push_back(s.substr(start, end - start));
        pos = end + 1;
    }
    return result;
}

void AppSettings::setStringList(const std::string& key, const std::vector<std::string>& list)
{
    std::string s = "[";
    for (size_t i = 0; i < list.size(); ++i) {
        if (i > 0) s += ",";
        s += "\"" + list[i] + "\"";
    }
    s += "]";
    m_values[key] = s;
}
