#pragma once
// ── Qt Compatibility Layer ─────────────────────────────────────────────────
// Minimal stubs for Qt types used by the emulator cores.
// Remove each stub as the corresponding core file is migrated to pure C++.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <list>
#include <map>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <functional>
#include <type_traits>
#include <filesystem>
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif
namespace fs = std::filesystem;

// ── qDebug / qWarning / qCritical ──────────────────────────────────────────
// These are temporary; replace with proper logging later.
#define qDebug()   DebugStream(__FILE__, __LINE__, 'D')
#define qWarning() DebugStream(__FILE__, __LINE__, 'W')
#define qCritical() DebugStream(__FILE__, __LINE__, 'C')

struct DebugStream {
    const char* file; int line; char level;
    DebugStream(const char* f, int l, char lev) : file(f), line(l), level(lev) {}
    ~DebugStream() { fprintf(stderr, "[%c] %s:%d\n", level, file, line); }
    DebugStream& operator<<(const char* s) { fprintf(stderr, "%s", s); return *this; }
    DebugStream& operator<<(const std::string& s) { fprintf(stderr, "%s", s.c_str()); return *this; }
    DebugStream& operator<<(int v) { fprintf(stderr, "%d", v); return *this; }
    DebugStream& operator<<(unsigned v) { fprintf(stderr, "%u", v); return *this; }
    DebugStream& operator<<(long v) { fprintf(stderr, "%ld", v); return *this; }
    DebugStream& operator<<(unsigned long v) { fprintf(stderr, "%lu", v); return *this; }
    DebugStream& operator<<(long long v) { fprintf(stderr, "%lld", v); return *this; }
    DebugStream& operator<<(unsigned long long v) { fprintf(stderr, "%llu", v); return *this; }
    DebugStream& operator<<(double v) { fprintf(stderr, "%g", v); return *this; }
    DebugStream& operator<<(float v) { fprintf(stderr, "%g", v); return *this; }
    DebugStream& operator<<(void* v) { fprintf(stderr, "%p", v); return *this; }
    DebugStream& operator<<(char c) { fprintf(stderr, "%c", c); return *this; }
};

// hex modifier
struct Hex { unsigned long long v; };
inline Hex hex(unsigned long long v) { return {v}; }
inline DebugStream& operator<<(DebugStream& s, Hex h) {
    char buf[32]; snprintf(buf, sizeof(buf), "0x%llX", h.v); return s << buf;
}

// Qt is intentionally NOT a macro, to allow namespace Qt usage

// ── Qt namespace macros ────────────────────────────────────────────────────
#define Q_OBJECT
#define signals public
#define Q_SLOTS void
#define Q_SIGNALS public
#define emit
#define Q_UNUSED(x) (void)(x)
#define override
#define SLOT(x) "1" x
#define Q_DECL_OVERRIDE

template <typename T>
inline const T& qMin(const T& a, const T& b) { return std::min(a, b); }

template <typename T>
inline const T& qMax(const T& a, const T& b) { return std::max(a, b); }

template <typename T>
inline const T& qBound(const T& min, const T& val, const T& max) {
    return std::max(min, std::min(val, max));
}

// ── QString ────────────────────────────────────────────────────────────────
class QString {
public:
    QString() = default;
    QString(const char* s) : m_str(s ? s : "") {}
    QString(const std::string& s) : m_str(s) {}
    QString(char c) : m_str(1, c) {}
    QString(int v) : m_str(std::to_string(v)) {}
    QString(long v) : m_str(std::to_string(v)) {}
    QString(long long v) : m_str(std::to_string(v)) {}
    QString(unsigned v) : m_str(std::to_string(v)) {}
    QString(unsigned long v) : m_str(std::to_string(v)) {}
    QString(float v) : m_str(std::to_string(v)) {}
    QString(double v) : m_str(std::to_string(v)) {}

    QString(const QString&) = default;
    QString& operator=(const QString&) = default;
    QString(QString&&) = default;
    QString& operator=(QString&&) = default;

    const std::string& toStdString() const { return m_str; }
    std::string toUpper() const {
        std::string r = m_str;
        std::transform(r.begin(), r.end(), r.begin(), ::toupper);
        return r;
    }
    std::string toLower() const {
        std::string r = m_str;
        std::transform(r.begin(), r.end(), r.begin(), ::tolower);
        return r;
    }
    bool isEmpty() const { return m_str.empty(); }
    int size() const { return (int)m_str.size(); }
    int length() const { return (int)m_str.size(); }
    bool contains(const QString& o) const { return m_str.find(o.m_str) != std::string::npos; }
    bool contains(const char* s) const { return m_str.find(s) != std::string::npos; }
    bool startsWith(const QString& o) const { return m_str.rfind(o.m_str, 0) == 0; }
    bool endsWith(const QString& o) const { return m_str.size() >= o.m_str.size() && m_str.compare(m_str.size()-o.m_str.size(), o.m_str.size(), o.m_str) == 0; }
    int indexOf(const QString& o, int from = 0) const { auto p = m_str.find(o.m_str, from); return p == std::string::npos ? -1 : (int)p; }
    int lastIndexOf(const QString& o, int from = -1) const { auto p = m_str.rfind(o.m_str, from < 0 ? std::string::npos : (size_t)from); return p == std::string::npos ? -1 : (int)p; }
    QString mid(int pos, int len = -1) const {
        if (len < 0) return m_str.substr(pos);
        return m_str.substr(pos, len);
    }
    QString left(int n) const { return m_str.substr(0, n); }
    QString right(int n) const { return m_str.substr(m_str.size() - n); }
    QString trimmed() const {
        auto s = m_str.find_first_not_of(" \t\r\n");
        auto e = m_str.find_last_not_of(" \t\r\n");
        return (s == std::string::npos) ? "" : m_str.substr(s, e - s + 1);
    }
    void clear() { m_str.clear(); }
    QString& append(const QString& o) { m_str += o.m_str; return *this; }
    QString& prepend(const QString& o) { m_str = o.m_str + m_str; return *this; }
    bool operator==(const QString& o) const { return m_str == o.m_str; }
    bool operator!=(const QString& o) const { return m_str != o.m_str; }
    bool operator<(const QString& o) const { return m_str < o.m_str; }
    bool operator==(const char* o) const { return m_str == o; }
    bool operator!=(const char* o) const { return m_str != o; }
    bool operator==(const std::string& o) const { return m_str == o; }
    bool operator!=(const std::string& o) const { return m_str != o; }

    int toInt(bool* ok = nullptr, int base = 10) const {
        try {
            size_t idx = 0;
            int v = std::stoi(m_str, &idx, base);
            if (ok) *ok = (idx == m_str.size());
            return v;
        } catch (...) {
            if (ok) *ok = false;
            return 0;
        }
    }
    unsigned int toUInt(bool* ok = nullptr, int base = 10) const {
        try {
            size_t idx = 0;
            unsigned long v = std::stoul(m_str, &idx, base);
            if (ok) *ok = (idx == m_str.size());
            return (unsigned int)v;
        } catch (...) {
            if (ok) *ok = false;
            return 0;
        }
    }

    QString operator+(const QString& o) const { return m_str + o.m_str; }
    QString& operator+=(const QString& o) { m_str += o.m_str; return *this; }
    QString& operator+=(const char* s) { m_str += s; return *this; }
    const char* operator*() const { return m_str.c_str(); }
    operator const char*() const { return m_str.c_str(); }
    const char* data() const { return m_str.data(); }
    char at(int i) const { return m_str[i]; }

    static QString number(int v) { return std::to_string(v); }
    static QString number(unsigned v) { return std::to_string(v); }
    static QString number(long v) { return std::to_string(v); }
    static QString number(unsigned long v) { return std::to_string(v); }
    static QString number(double v, char fmt = 'g', int prec = 6) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.*g", prec, v);
        return buf;
    }
    static QString fromUtf8(const char* s, int len = -1) {
        if (len < 0) return QString(s);
        return QString(std::string(s, (size_t)len));
    }
    static QString fromStdString(const std::string& s) { return QString(s); }

    QString arg(const QString& a, int fieldWidth = 0) const {
        std::string r = m_str;
        size_t p = r.find("%1");
        if (p != std::string::npos) { r.replace(p, 2, a.m_str); return r; }
        p = r.find("%2");
        if (p != std::string::npos) { r.replace(p, 2, a.m_str); return r; }
        p = r.find('%');
        if (p != std::string::npos) {
            while (p < r.size() && (r[p] == '%' || (r[p] >= '0' && r[p] <= '9'))) p++;
            r.replace(0, p, a.m_str);
        }
        return r;
    }
    QString arg(int v, int fw = 0, int base = 10) const { return arg(std::to_string(v), fw); }
    QString arg(long v, int fw = 0, int base = 10) const { return arg(std::to_string(v), fw); }

    const char* toLocal8Bit() const { return m_str.c_str(); }
    const char* toUtf8() const { return m_str.c_str(); }

    std::vector<QString> split(const QString& sep) const {
        std::vector<QString> r;
        size_t s = 0, e;
        while ((e = m_str.find(sep.m_str, s)) != std::string::npos) {
            r.push_back(m_str.substr(s, e - s));
            s = e + sep.m_str.size();
        }
        if (s < m_str.size() || !m_str.empty()) r.push_back(m_str.substr(s));
        return r;
    }

private:
    std::string m_str;
};

inline QString operator+(const char* a, const QString& b) { return QString(a) + b; }

// ── QStringList ────────────────────────────────────────────────────────────
class QStringList : public std::vector<QString> {
public:
    QStringList() = default;
    QStringList(std::initializer_list<QString> l) : std::vector<QString>(l) {}
    bool contains(const QString& s) const {
        for (const auto& e : *this) if (e == s) return true;
        return false;
    }
    QString join(const QString& sep) const {
        QString r;
        for (size_t i = 0; i < size(); ++i) {
            if (i > 0) r += sep;
            r += (*this)[i];
        }
        return r;
    }
    QStringList& operator<<(const QString& s) { push_back(s); return *this; }
    QStringList& append(const QString& s) { push_back(s); return *this; }
    int size() const { return (int)std::vector<QString>::size(); }
    bool isEmpty() const { return std::vector<QString>::empty(); }
};

// ── QVector<T> ─────────────────────────────────────────────────────────────
template<typename T>
class QVector : public std::vector<T> {
public:
    QVector() = default;
    QVector(std::initializer_list<T> l) : std::vector<T>(l) {}
    int size() const { return (int)std::vector<T>::size(); }
    bool isEmpty() const { return std::vector<T>::empty(); }
    QVector& operator<<(const T& v) { this->push_back(v); return *this; }
    QVector& append(const T& v) { this->push_back(v); return *this; }
    void reserve(int n) { std::vector<T>::reserve(n); }
    void resize(int n) { std::vector<T>::resize(n); }
    void fill(const T& v) { std::fill(this->begin(), this->end(), v); }
    int indexOf(const T& v, int from = 0) const {
        for (int i = from; i < size(); ++i) if ((*this)[i] == v) return i;
        return -1;
    }
    bool contains(const T& v) const { return indexOf(v) >= 0; }
    void removeAt(int i) { this->erase(this->begin() + i); }
    void removeOne(const T& v) { for (auto it = this->begin(); it != this->end(); ++it) if (*it == v) { this->erase(it); return; } }
};

// ── QByteArray ─────────────────────────────────────────────────────────────
class QByteArray : public std::vector<uint8_t> {
public:
    QByteArray() = default;
    QByteArray(const char* d, int len) : std::vector<uint8_t>(d, d + len) {}
    QByteArray(int size) : std::vector<uint8_t>(size) {}
    QByteArray(const uint8_t* d, int len) : std::vector<uint8_t>(d, d + len) {}

    int size() const { return (int)std::vector<uint8_t>::size(); }
    bool isEmpty() const { return std::vector<uint8_t>::empty(); }
    const char* data() const { return (const char*)std::vector<uint8_t>::data(); }
    char* data() { return (char*)std::vector<uint8_t>::data(); }
    const char* constData() const { return (const char*)std::vector<uint8_t>::data(); }
    QByteArray left(int n) const { int sz = size(); return QByteArray((const char*)data(), n < sz ? n : sz); }
    void clear() { std::vector<uint8_t>::clear(); }
    void resize(int n) { std::vector<uint8_t>::resize(n); }
    void fill(char c) { std::fill(begin(), end(), (uint8_t)c); }
    QByteArray& append(const QByteArray& o) { insert(end(), o.begin(), o.end()); return *this; }
    QByteArray& append(char c) { push_back((uint8_t)c); return *this; }
    QByteArray toHex() const {
        QString r;
        char buf[4];
        for (auto b : *this) { snprintf(buf, sizeof(buf), "%02X", b); r += buf; }
        std::string s = r.toStdString();
        return QByteArray(s.data(), (int)s.size());
    }
    QByteArray toBase64() const {
        static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string r;
        int val = 0;
        int i = 0;
        for (auto b : *this) {
            val = (val << 8) | b; i++;
            if (i == 3) {
                r += t[(val >> 18) & 0x3F];
                r += t[(val >> 12) & 0x3F];
                r += t[(val >> 6) & 0x3F];
                r += t[val & 0x3F];
                val = 0; i = 0;
            }
        }
        if (i) {
            val <<= (3 - i) * 8;
            r += t[(val >> 18) & 0x3F];
            if (i >= 1) r += t[(val >> 12) & 0x3F]; else r += '=';
            if (i >= 2) r += t[(val >> 6) & 0x3F]; else r += '=';
            r += '=';
        }
        return QByteArray(r.data(), r.size());
    }
    QByteArray& operator+=(const QByteArray& o) { return append(o); }
    bool operator==(const QByteArray& o) const {
        return size() == o.size() && memcmp(data(), o.data(), size()) == 0;
    }
    bool operator!=(const QByteArray& o) const { return !(*this == o); }
};

// ── Type aliases (must be before QDataStream) ─────────────────────────────
using qint8 = int8_t;
using qint16 = int16_t;
using qint32 = int32_t;
using qint64 = int64_t;
using quint8 = uint8_t;
using quint16 = uint16_t;
using quint32 = uint32_t;
using quint64 = uint64_t;
using QRgb = uint32_t;
using uchar = unsigned char;

// ── QDataStream ────────────────────────────────────────────────────────────
class QDataStream {
public:
    enum ByteOrder { BigEndian, LittleEndian };
    enum Status { Ok, ReadPastEnd, ReadCorruptData };

    QDataStream() : m_byteOrder(BigEndian) {}
    explicit QDataStream(const QByteArray* data) : m_byteOrder(BigEndian), m_readData(data) {}
    explicit QDataStream(QByteArray* data) : m_byteOrder(BigEndian), m_writeData(data) {}

    void setByteOrder(ByteOrder o) { m_byteOrder = o; }
    ByteOrder byteOrder() const { return m_byteOrder; }
    Status status() const { return m_status; }

    QDataStream& operator<<(bool v) { return *this << quint8(v); }
    QDataStream& operator>>(bool& v) { quint8 b = 0; *this >> b; v = b != 0; return *this; }
    QDataStream& operator<<(qint8 v)          { write(&v, 1); return *this; }
    QDataStream& operator<<(quint8 v)         { write(&v, 1); return *this; }
    QDataStream& operator<<(qint16 v)         { writeSwapped(v); return *this; }
    QDataStream& operator<<(quint16 v)        { writeSwapped(v); return *this; }
    QDataStream& operator<<(qint32 v)         { writeSwapped(v); return *this; }
    QDataStream& operator<<(quint32 v)        { writeSwapped(v); return *this; }
    QDataStream& operator<<(qint64 v)         { writeSwapped(v); return *this; }
    QDataStream& operator<<(quint64 v)        { writeSwapped(v); return *this; }
    QDataStream& operator<<(float v) {
        quint32 bits; memcpy(&bits, &v, 4);
        if (m_byteOrder == LittleEndian) bits = byteswap(bits);
        write(&bits, 4); return *this;
    }
    QDataStream& operator<<(double v) {
        quint64 bits; memcpy(&bits, &v, 8);
        if (m_byteOrder == LittleEndian) bits = byteswap(bits);
        write(&bits, 8); return *this;
    }
    QDataStream& operator<<(const QString& s) {
        std::string utf8 = s.toStdString();
        quint32 len = (quint32)utf8.size();
        *this << len;
        write(utf8.data(), len);
        return *this;
    }
    QDataStream& operator<<(const QByteArray& b) {
        quint32 sz = (quint32)b.size();
        *this << sz;
        writeRawData(b.data(), sz);
        return *this;
    }

    QDataStream& operator>>(qint8& v)         { read(&v, 1); return *this; }
    QDataStream& operator>>(quint8& v)        { read(&v, 1); return *this; }
    QDataStream& operator>>(qint16& v)        { readSwapped(v); return *this; }
    QDataStream& operator>>(quint16& v)       { readSwapped(v); return *this; }
    QDataStream& operator>>(qint32& v)        { readSwapped(v); return *this; }
    QDataStream& operator>>(quint32& v)       { readSwapped(v); return *this; }
    QDataStream& operator>>(qint64& v)        { readSwapped(v); return *this; }
    QDataStream& operator>>(quint64& v)       { readSwapped(v); return *this; }
    QDataStream& operator>>(float& v) {
        quint32 bits; read(&bits, 4);
        if (m_byteOrder == LittleEndian) bits = byteswap(bits);
        memcpy(&v, &bits, 4); return *this;
    }
    QDataStream& operator>>(double& v) {
        quint64 bits; read(&bits, 8);
        if (m_byteOrder == LittleEndian) bits = byteswap(bits);
        memcpy(&v, &bits, 8); return *this;
    }
    QDataStream& operator>>(QString& s) {
        quint32 len; *this >> len;
        if (m_status != Ok) return *this;
        std::string buf((size_t)len, '\0');
        read(&buf[0], len);
        s = buf; return *this;
    }
    QDataStream& operator>>(QByteArray& b) {
        quint32 sz; *this >> sz;
        if (m_status != Ok) return *this;
        b.resize((int)sz);
        readRawData((char*)b.data(), sz);
        return *this;
    }

    qint64 readRawData(char* d, qint64 len) {
        if (!m_readData) { m_status = ReadCorruptData; return -1; }
        qint64 avail = (qint64)m_readData->size() - (qint64)m_readPos;
        qint64 n = (std::min)(len, avail);
        if (n > 0) { memcpy(d, m_readData->data() + m_readPos, (size_t)n); m_readPos += (size_t)n; }
        if (n < len) m_status = ReadPastEnd;
        return n;
    }
    qint64 writeRawData(const char* d, qint64 len) {
        if (!m_writeData) return -1;
        m_writeData->insert(m_writeData->end(), (const uint8_t*)d, (const uint8_t*)d + len);
        return len;
    }

private:
    ByteOrder m_byteOrder = BigEndian;
    Status m_status = Ok;
    const QByteArray* m_readData = nullptr;
    QByteArray* m_writeData = nullptr;
    size_t m_readPos = 0;

    void write(const void* d, size_t len) {
        if (m_writeData) {
            const uint8_t* p = (const uint8_t*)d;
            m_writeData->insert(m_writeData->end(), p, p + len);
        }
    }
    bool read(void* d, size_t len) {
        if (!m_readData || m_readPos + len > (size_t)m_readData->size()) {
            m_status = ReadPastEnd; return false;
        }
        memcpy(d, m_readData->data() + m_readPos, len);
        m_readPos += len;
        return true;
    }

    template<typename T>
    static T byteswap(T val) {
        T r; unsigned char* s = (unsigned char*)&val, *d = (unsigned char*)&r;
        for (size_t i = 0; i < sizeof(T); ++i) d[i] = s[sizeof(T) - 1 - i];
        return r;
    }
    template<typename T>
    void writeSwapped(T v) {
        if (m_byteOrder != LittleEndian) { typename std::make_unsigned<T>::type t; memcpy(&t, &v, sizeof(T)); t = byteswap(t); write(&t, sizeof(T)); }
        else { write(&v, sizeof(T)); }
    }
    template<typename T>
    void readSwapped(T& v) {
        read(&v, sizeof(T));
        if (m_byteOrder != LittleEndian) { typename std::make_unsigned<T>::type t; memcpy(&t, &v, sizeof(T)); t = byteswap(t); memcpy(&v, &t, sizeof(T)); }
    }
};

class QEvent;

// ── QObject stub ───────────────────────────────────────────────────────────
class QObject {
public:
    QObject(QObject* = nullptr) {}
    virtual ~QObject() = default;
    QObject* parent() const { return nullptr; }
    void setParent(QObject*) {}
    virtual bool event(QEvent*) { return false; }
    bool inherits(const char*) const { return false; }
    QString objectName() const { return {}; }
    void setObjectName(const QString&) {}
};

// ── QRect (forward declaration for QImage) ─────────────────────────────────
class QRect;

// ── QSize (must be BEFORE QImage) ───────────────────────────────────────────
class QSize {
public:
    QSize() = default;
    QSize(int w, int h) : m_w(w), m_h(h) {}
    int width() const { return m_w; }
    int height() const { return m_h; }
    bool operator==(const QSize& o) const { return m_w == o.m_w && m_h == o.m_h; }
    bool operator!=(const QSize& o) const { return !(*this == o); }
private:
    int m_w = 0, m_h = 0;
    friend class QImage;
};

// ── QImage ─────────────────────────────────────────────────────────────────
class QImage {
public:
    enum Format { Format_Invalid, Format_RGB32, Format_ARGB32, Format_ARGB32_Premultiplied,
                  Format_RGB888, Format_Indexed8, Format_Grayscale8 };

    QImage() = default;
    void setPixel(int x, int y, QRgb pixel) {
        if (x >= 0 && y >= 0 && x < m_w && y < m_h) scanLine(y)[x] = pixel;
    }
    QImage copy(int x, int y, int w, int h) const {
        if (w <= 0 || h <= 0) return {};
        QImage result(w, h, m_fmt);
        int left = std::max(0, x), right = std::min(m_w, x + w);
        if (left < right)
            for (int row = std::max(0,y); row < std::min(m_h,y+h); ++row)
                std::copy(scanLine(row)+left, scanLine(row)+right, result.scanLine(row-y)+(left-x));
        return result;
    }
    QImage(int w, int h, Format f) : m_w(w), m_h(h), m_fmt(f) {
        m_data.resize(w * h * 4, 0);
    }
    QImage(const QImage&) = default;
    QImage& operator=(const QImage&) = default;
    QImage(QImage&&) = default;
    QImage& operator=(QImage&&) = default;

    int width() const { return m_w; }
    int height() const { return m_h; }
    QSize size() const { return {m_w, m_h}; }
    Format format() const { return m_fmt; }
    bool isNull() const { return m_w <= 0 || m_h <= 0 || m_data.empty(); }
    void fill(uint32_t color) {
        for (size_t i = 0; i < m_data.size(); i += 4) {
            m_data[i] = (color >> 16) & 0xFF;
            m_data[i+1] = (color >> 8) & 0xFF;
            m_data[i+2] = color & 0xFF;
            m_data[i+3] = (color >> 24) & 0xFF;
        }
    }
    QRgb* scanLine(int y) { return (QRgb*)(m_data.data() + y * m_w * 4); }
    const QRgb* scanLine(int y) const { return (const QRgb*)(m_data.data() + y * m_w * 4); }
    const uint8_t* bits() const { return m_data.data(); }
    uint8_t* bits() { return m_data.data(); }
    qint64 sizeInBytes() const { return (qint64)m_data.size(); }

    QImage scaled(int w, int h, int aspect = 0, int smooth = 0) const {
        QImage r(w, h, m_fmt);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                r.m_data[(y*w + x)*4 + 0] = 0;
        return r;
    }

private:
    int m_w = 0, m_h = 0;
    Format m_fmt = Format_Invalid;
    std::vector<uint8_t> m_data;
    friend class QPainter;
};

// ── QColor ─────────────────────────────────────────────────────────────────
class QColor {
public:
    QColor() = default;
    QColor(int r, int g, int b) : m_r(r), m_g(g), m_b(b) {}
    QColor(int r, int g, int b, int a) : m_r(r), m_g(g), m_b(b), m_a(a) {}
    int red()   const { return m_r; }
    int green() const { return m_g; }
    int blue()  const { return m_b; }
    int alpha() const { return m_a; }
    QRgb rgba() const { return ((m_r&0xFF)<<24) | ((m_g&0xFF)<<16) | ((m_b&0xFF)<<8) | (m_a&0xFF); }
    QRgb rgb()  const { return 0xFF000000 | ((m_r&0xFF)<<16) | ((m_g&0xFF)<<8) | (m_b&0xFF); }
    static QColor fromRgb(QRgb rgb) { return QColor((rgb>>16)&0xFF, (rgb>>8)&0xFF, rgb&0xFF); }
private:
    int m_r = 0, m_g = 0, m_b = 0, m_a = 255;
};

inline QRgb qRgb(int r, int g, int b) { return 0xFF000000 | ((r&0xFF)<<16) | ((g&0xFF)<<8) | (b&0xFF); }
inline int qRed(QRgb rgb)   { return (rgb >> 16) & 0xFF; }
inline int qGreen(QRgb rgb) { return (rgb >> 8) & 0xFF; }
inline int qBlue(QRgb rgb)  { return rgb & 0xFF; }
inline int qAlpha(QRgb rgb) { return (rgb >> 24) & 0xFF; }

// ── QRect ───────────────────────────────────────────────────────────────────
class QRect {
public:
    QRect() = default;
    QRect(int x, int y, int w, int h) : m_x(x), m_y(y), m_w(w), m_h(h) {}
    int x() const { return m_x; }
    int y() const { return m_y; }
    int width() const { return m_w; }
    int height() const { return m_h; }
    int left() const { return m_x; }
    int right() const { return m_x + m_w - 1; }
    int top() const { return m_y; }
    int bottom() const { return m_y + m_h - 1; }
    bool isEmpty() const { return m_w <= 0 || m_h <= 0; }
    QSize size() const { return {m_w, m_h}; }
private:
    int m_x = 0, m_y = 0, m_w = 0, m_h = 0;
};

// ── QMetaObject (forward before QMetaObject uses Qt::) ─────────────────────
namespace Qt {
    enum ConnectionType { AutoConnection, DirectConnection, QueuedConnection, BlockingQueuedConnection };
}

// ── QMutex / QMutexLocker ──────────────────────────────────────────────────
using QMutex = std::mutex;
class QMutexLocker {
public:
    explicit QMutexLocker(QMutex* m) : m_mutex(m) { if (m_mutex) m_mutex->lock(); }
    ~QMutexLocker() { if (m_mutex) m_mutex->unlock(); }
    void unlock() { if (m_mutex) m_mutex->unlock(); }
    void relock() { if (m_mutex) m_mutex->lock(); }
private:
    QMutex* m_mutex;
};

// ── QMetaObject ────────────────────────────────────────────────────────────
class QMetaObject {
public:
    static bool invokeMethod(QObject*, const char*, Qt::ConnectionType = Qt::AutoConnection) { return true; }
};

namespace Qt {
    enum AlignmentFlag { AlignLeft, AlignRight, AlignCenter };
    enum GlobalColor { black, white, red, green, blue, yellow, cyan, magenta, gray, darkGray, lightGray, transparent };
    enum AspectRatioMode { IgnoreAspectRatio, KeepAspectRatio, KeepAspectRatioByExpanding };
    enum WindowType { Window, Dialog, Sheet, Popup, Tool, ToolTip, SplashScreen, SubWindow,
                      WindowMinMaxButtonsHint, WindowCloseButtonHint };
    enum DropAction { CopyAction, MoveAction, LinkAction, IgnoreAction };
    enum ImageConversionFlag { AutoColor, ColorOnly, MonoOnly, ThresholdDither, OrderedDither, DiffuseDither };
    enum KeyboardModifier { NoModifier, ShiftModifier, ControlModifier, AltModifier, MetaModifier, KeypadModifier, GroupSwitchModifier };
    enum Key {
        Key_Escape = 0x01000000, Key_Tab = 0x01000001, Key_Backspace = 0x01000003,
        Key_Return = 0x01000004, Key_Enter = 0x01000005, Key_Insert = 0x01000006,
        Key_Delete = 0x01000007, Key_Home = 0x01000010, Key_End = 0x01000011,
        Key_PageUp = 0x01000016, Key_PageDown = 0x01000017,
        Key_Up = 0x01000013, Key_Down = 0x01000015, Key_Left = 0x01000012, Key_Right = 0x01000014,
        Key_F1 = 0x01000030, Key_F2, Key_F3, Key_F4, Key_F5, Key_F6, Key_F7, Key_F8,
        Key_F9, Key_F10, Key_F11, Key_F12,
        Key_Space = 0x20,
        Key_0 = 0x30, Key_1, Key_2, Key_3, Key_4, Key_5, Key_6, Key_7, Key_8, Key_9,
        Key_A = 0x41, Key_B, Key_C, Key_D, Key_E, Key_F, Key_G, Key_H, Key_I,
        Key_J, Key_K, Key_L, Key_M, Key_N, Key_O, Key_P, Key_Q, Key_R,
        Key_S, Key_T, Key_U, Key_V, Key_W, Key_X, Key_Y, Key_Z,
        Key_Shift = 0x01000020, Key_Control = 0x01000021, Key_Alt = 0x01000023,
    };
};

// ── QEvent ─────────────────────────────────────────────────────────────────
class QEvent {
public:
    enum Type { None, Timer, MouseButtonPress, MouseButtonRelease, MouseMove, KeyPress, KeyRelease, FocusIn, FocusOut, Paint, Resize, Close, Drop, DragEnter, DragMove, DragLeave };
    explicit QEvent(Type t) : m_type(t) {}
    Type type() const { return m_type; }
    void accept() {}
    void ignore() {}
    bool isAccepted() const { return true; }
private:
    Type m_type;
};

// ── QCloseEvent ────────────────────────────────────────────────────────────
class QCloseEvent : public QEvent {
public:
    QCloseEvent() : QEvent(QEvent::Close) {}
};

// ── QWidget ─────────────────────────────────────────────────────────────────
class QWidget {
public:
    QWidget(QWidget* = nullptr) {}
    virtual ~QWidget() = default;
    virtual void setFocus() {}
    virtual QSize size() const { return {}; }
    virtual int width() const { return 0; }
    virtual int height() const { return 0; }
};

// ── QDialog ─────────────────────────────────────────────────────────────────
class QDialog : public QWidget {
public:
    QDialog(QWidget* = nullptr) {}
    virtual ~QDialog() = default;
    virtual int exec() { return 0; }
    virtual void show() {}
};

// ── QJson types ─────────────────────────────────────────────────────────────
class QJsonObject;
class QJsonArray;

class QJsonValue {
public:
    enum Type { Null, Bool, Double, String, Array, Object };
    QJsonValue() : m_type(Null), m_bool(false), m_double(0) {}
    explicit QJsonValue(bool v) : m_type(Bool), m_bool(v), m_double(0) {}
    explicit QJsonValue(double v) : m_type(Double), m_bool(false), m_double(v) {}
    explicit QJsonValue(const QString& v) : m_type(String), m_bool(false), m_double(0), m_string(v) {}
    QJsonValue(const QJsonArray& v);
    QJsonValue(const QJsonObject& v);

    Type type() const { return m_type; }
    bool isBool() const { return m_type == Bool; }
    bool isDouble() const { return m_type == Double; }
    bool isString() const { return m_type == String; }
    bool isArray() const { return m_type == Array; }
    bool isObject() const { return m_type == Object; }
    bool toBool(bool def = false) const { return m_type == Bool ? m_bool : def; }
    double toDouble(double def = 0) const { return m_type == Double ? m_double : def; }
    int toInt(int def = 0) const { return m_type == Double ? (int)m_double : def; }
    QString toString() const { return m_string; }
    QJsonArray toArray() const;
    QJsonObject toObject() const;

private:
    Type m_type;
    bool m_bool;
    double m_double;
    QString m_string;
    std::shared_ptr<QJsonArray> m_array;
    std::shared_ptr<QJsonObject> m_object;
    friend class QJsonObject;
    friend class QJsonArray;
    friend class QJsonDocument;
};

class QJsonObject {
public:
    void insert(const QString& key, const QJsonValue& val) { m_map[key.toStdString()] = val; }
    bool contains(const QString& key) const { return m_map.find(key.toStdString()) != m_map.end(); }
    QJsonValue value(const QString& key) const {
        auto it = m_map.find(key.toStdString());
        return it != m_map.end() ? it->second : QJsonValue();
    }
    QStringList keys() const {
        QStringList r;
        for (const auto& [k, v] : m_map) r.push_back(k);
        return r;
    }
    bool isEmpty() const { return m_map.empty(); }
    int size() const { return (int)m_map.size(); }
    QJsonValue operator[](const QString& key) const { return value(key); }

private:
    std::map<std::string, QJsonValue> m_map;
    friend class QJsonDocument;
    friend class QJsonValue;
};

class QJsonArray {
public:
    void append(const QJsonValue& v) { m_arr.push_back(v); }
    int size() const { return (int)m_arr.size(); }
    bool isEmpty() const { return m_arr.empty(); }
    QJsonValue at(int i) const { return i >= 0 && i < (int)m_arr.size() ? m_arr[i] : QJsonValue(); }
    QJsonValue operator[](int i) const { return at(i); }

    using iterator = std::vector<QJsonValue>::iterator;
    using const_iterator = std::vector<QJsonValue>::const_iterator;
    iterator begin() { return m_arr.begin(); }
    iterator end() { return m_arr.end(); }
    const_iterator begin() const { return m_arr.begin(); }
    const_iterator end() const { return m_arr.end(); }

private:
    std::vector<QJsonValue> m_arr;
    friend class QJsonDocument;
    friend class QJsonValue;
};

inline QJsonValue::QJsonValue(const QJsonArray& v) : m_type(Array), m_bool(false), m_double(0), m_array(std::make_shared<QJsonArray>(v)) {}
inline QJsonValue::QJsonValue(const QJsonObject& v) : m_type(Object), m_bool(false), m_double(0), m_object(std::make_shared<QJsonObject>(v)) {}
inline QJsonArray QJsonValue::toArray() const { return m_array ? *m_array : QJsonArray(); }
inline QJsonObject QJsonValue::toObject() const { return m_object ? *m_object : QJsonObject(); }

class QJsonParseError {
public:
    enum ParseError { NoError = 0, UnterminatedString, UnterminatedObject, UnterminatedArray };
    ParseError error = NoError;
    QString errorString() const { return ""; }
};

class QJsonDocument {
public:
    enum JsonFormat { Indented, Compact };

    static QJsonDocument fromJson(const QByteArray& data, QJsonParseError* err = nullptr) {
        QJsonDocument doc;
        // Simple state-machine JSON parser
        std::string s(data.begin(), data.end());
        size_t pos = 0;
        doc.m_root = parseValue(s, pos);
        return doc;
    }

    QJsonObject object() const { return m_root.isObject() ? m_root.toObject() : QJsonObject(); }
    QJsonArray array() const { return m_root.isArray() ? m_root.toArray() : QJsonArray(); }
    bool isObject() const { return m_root.isObject(); }
    bool isArray() const { return m_root.isArray(); }
    bool isEmpty() const { return m_root.type() == QJsonValue::Null; }
    QByteArray toJson(JsonFormat fmt = Indented) const { return QByteArray(); }

private:
    QJsonValue m_root;

    static void skipWS(const std::string& s, size_t& pos) {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
            pos++;
    }
    static QString parseString(const std::string& s, size_t& pos) {
        if (pos >= s.size() || s[pos] != '"') return {};
        pos++; // skip "
        std::string r;
        while (pos < s.size() && s[pos] != '"') {
            if (s[pos] == '\\') {
                pos++;
                if (pos >= s.size()) break;
                switch (s[pos]) {
                case '"': r += '"'; break;
                case '\\': r += '\\'; break;
                case 'n': r += '\n'; break;
                case 't': r += '\t'; break;
                case 'r': r += '\r'; break;
                default: r += s[pos];
                }
            } else {
                r += s[pos];
            }
            pos++;
        }
        if (pos < s.size()) pos++; // skip closing "
        return r;
    }
    static QJsonValue parseValue(const std::string& s, size_t& pos) {
        skipWS(s, pos);
        if (pos >= s.size()) return {};
        char c = s[pos];
        if (c == '"') {
            return QJsonValue(parseString(s, pos));
        }
        if (c == '{') {
            QJsonObject obj;
            pos++; // skip {
            skipWS(s, pos);
            if (pos < s.size() && s[pos] == '}') { pos++; return QJsonValue(obj); }
            while (pos < s.size()) {
                skipWS(s, pos);
                if (pos >= s.size() || s[pos] == '}') { pos++; break; }
                QString key = parseString(s, pos);
                skipWS(s, pos);
                if (pos < s.size() && s[pos] == ':') pos++;
                QJsonValue val = parseValue(s, pos);
                obj.insert(key, val);
                skipWS(s, pos);
                if (pos < s.size() && s[pos] == ',') pos++;
            }
            return QJsonValue(obj);
        }
        if (c == '[') {
            QJsonArray arr;
            pos++; // skip [
            skipWS(s, pos);
            if (pos < s.size() && s[pos] == ']') { pos++; return QJsonValue(arr); }
            while (pos < s.size()) {
                arr.append(parseValue(s, pos));
                skipWS(s, pos);
                if (pos < s.size() && s[pos] == ',') pos++;
                skipWS(s, pos);
                if (pos < s.size() && s[pos] == ']') { pos++; break; }
            }
            return QJsonValue(arr);
        }
        if (c == 't' && s.substr(pos, 4) == "true") { pos += 4; return QJsonValue(true); }
        if (c == 'f' && s.substr(pos, 5) == "false") { pos += 5; return QJsonValue(false); }
        if (c == 'n' && s.substr(pos, 4) == "null") { pos += 4; return QJsonValue(); }
        // Number
        size_t start = pos;
        if (s[pos] == '-') pos++;
        while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') pos++;
        if (pos < s.size() && s[pos] == '.') { pos++; while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') pos++; }
        if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) { pos++; if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) pos++; while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') pos++; }
        double val = std::stod(s.substr(start, pos - start));
        return QJsonValue(val);
    }
};

// ── QSettings ───────────────────────────────────────────────────────────────
// Replaced by core/Settings.h

// ── QPainter ────────────────────────────────────────────────────────────────
class QPainter {
public:
    explicit QPainter(QImage* img) : m_img(img) {}
    ~QPainter() { end(); }
    void begin(QImage* img) { m_img = img; }
    void end() {}
    void fillRect(const QRect&, const QColor&) {}
    void drawImage(const QRect&, const QImage&, const QRect&) {}
    void setCompositionMode(int) {}
    void setRenderHint(int, bool = false) {}
private:
    QImage* m_img = nullptr;
};



// ── QStringLiteral ──────────────────────────────────────────────────────────
inline QString QStringLiteral(const char* s) { return QString(s); }

// ── Q_OS macros ────────────────────────────────────────────────────────────
#ifdef _WIN32
#define Q_OS_WIN
#else
#define Q_OS_LINUX
#endif

// ── End of QtCompat.h ──────────────────────────────────────────────────────
