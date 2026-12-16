#pragma once
#include <string>
#include <unordered_map>
#include <vector>

// Minimal key-value settings store backed by a JSON file.
// Replaces QSettings without the Qt dependency.
class AppSettings
{
public:
    static AppSettings& instance();

    bool load(const std::string& path = "");
    bool save();
    void remove(const std::string &key) { m_values.erase(key); }

    // String value
    std::string getString(const std::string& key, const std::string& defaultVal = "") const;
    void setString(const std::string& key, const std::string& val);

    // Boolean value
    bool getBool(const std::string& key, bool defaultVal = false) const;
    void setBool(const std::string& key, bool val);

    // Integer value
    int getInt(const std::string& key, int defaultVal = 0) const;
    void setInt(const std::string& key, int val);

    // String list
    std::vector<std::string> getStringList(const std::string& key) const;
    void setStringList(const std::string& key, const std::vector<std::string>& list);

private:
    AppSettings() = default;
    std::string m_filePath;
    std::unordered_map<std::string, std::string> m_values;
};
