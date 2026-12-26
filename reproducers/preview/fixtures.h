#pragma once

#include <QColor>
#include <QHash>
#include <QList>
#include <QObject>
#include <QSize>
#include <QString>
#include <QVariant>

using namespace Qt::Literals::StringLiterals;

// Persist into memory only. Closing and reopening each real dialog exercises
// its own saveWindowState()/loadWindowState() code.
inline QHash<QString, QVariant> settings;

template<typename T>
class SettingValue
{
public:
    explicit SettingValue(const QString &key) : m_key {key} {}
    operator T() const { return settings.value(m_key).template value<T>(); }
    SettingValue &operator=(const T &value)
    {
        settings.insert(m_key, QVariant::fromValue(value));
        return *this;
    }

private:
    QString m_key;
};

class Preferences
{
public:
    static Preferences *instance()
    {
        static Preferences instance;
        return &instance;
    }
    bool useAlternatingRowColors() const { return false; }
};

class UIThemeManager : public QObject
{
    Q_OBJECT
public:
    static UIThemeManager *instance()
    {
        static UIThemeManager instance;
        return &instance;
    }
    QColor getColor(const QString &) const { return {}; }

signals:
    void themeChanged();
};

struct Path
{
    QString name;
    QString filename() const { return name; }
};

namespace BitTorrent
{
    class Torrent
    {
    public:
        struct File
        {
            QString name;
            qint64 mebibytes;
            qreal progress;
        };

        QList<File> files {
            {u"Readme.txt"_s, 1, 1.0},
            {u"01 - Trailer.mp4"_s, 48, 0.25},
            {u"02 - Interview.mp4"_s, 192, 0.75},
            {u"03 - Feature.mp4"_s, 860, 1.0},
            {u"04 - Outtakes.mp4"_s, 80, 0.50},
            {u"05 - Credits.mp4"_s, 16, 0.125}
        };
        QString name() const { return u"Film collection"_s; }
        int filesCount() const { return static_cast<int>(files.size()); }
        Path filePath(int i) const { return {files.at(i).name}; }
        qint64 fileSize(int i) const { return files.at(i).mebibytes * 1024 * 1024; }
        QList<qreal> filesProgress() const
        {
            QList<qreal> result;
            for (const File &file : files)
                result.append(file.progress);
            return result;
        }
    };
}

namespace Utils::Misc
{
    inline bool isPreviewable(const Path &path) { return path.name.endsWith(u".mp4"_s); }
    inline QString friendlyUnit(qint64 bytes)
    {
        return QString::number(bytes / (1024.0 * 1024.0), 'f', 1) + u"\u00a0MiB"_s;
    }
}

namespace Utils::String
{
    inline QString fromDouble(double value, int precision)
    {
        return QString::number(value, 'f', precision);
    }
}
