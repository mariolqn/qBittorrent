#pragma once

#include <QFuture>
#include <QHostAddress>
#include <QIcon>
#include <QKeySequence>
#include <QWidget>

#include "base/bittorrent/peeraddress.h"
#include "base/bittorrent/peerinfo.h"
#include "base/global.h"
#include "base/path.h"

namespace BitTorrent
{
    struct TorrentInfo
    {
        PathList filesForPiece(int) const { return {}; }
    };

    class Torrent final : public QObject
    {
    public:
        QList<PeerInfo> peers;
        QFuture<QList<PeerInfo>> fetchPeerInfo() const { return QtFuture::makeReadyValueFuture(peers); }
        TorrentInfo info() const { return {}; }
        qint64 totalSize() const { return 0; }
        bool connectPeer(const PeerAddress &) const { return false; }
        bool isPrivate() const { return true; }
        bool isChecking() const { return false; }
        bool isQueued() const { return false; }
    };

    class Session
    {
    public:
        static Session *instance() { qFatal("No network session"); }
        void banIP(const QString &) {}
    };
}

class PropertiesWidget final : public QWidget
{
public:
    BitTorrent::Torrent torrent;
    BitTorrent::Torrent *getCurrentTorrent() { return &torrent; }
};

class Preferences
{
public:
    static Preferences *instance() { static Preferences p; return &p; }
    QByteArray getPeerListState() const { return {}; }
    void setPeerListState(const QByteArray &) {}
    bool resolvePeerCountries() const { return false; }
    bool resolvePeerHostNames() const { return false; }
    bool getHideZeroValues() const { return true; }
    int getHideZeroComboValues() const { return 0; }
};

class UIThemeManager
{
public:
    static UIThemeManager *instance() { qFatal("Unused theme manager"); }
    QIcon getIcon(const QString &) const { return {}; }
    QIcon getFlagIcon(const QString &) const { return {}; }
};

class PeersAdditionDialog
{
public:
    static QList<BitTorrent::PeerAddress> askForPeers(QWidget *) { return {}; }
};

namespace Net
{
    class GeoIPManager
    {
    public:
        static GeoIPManager *instance() { qFatal("No GeoIP"); }
        QString lookup(const QHostAddress &) const { return {}; }
        static QString CountryName(const QString &) { return {}; }
    };

    class ReverseResolution : public QObject
    {
        Q_OBJECT
    public:
        static ReverseResolution *instance() { qFatal("No DNS"); }
        QString resolve(const QHostAddress &) const { return {}; }

    signals:
        void ipResolved(const QHostAddress &ip, const QString &hostname);
    };
}

namespace Utils::Misc
{
    inline QString friendlyUnit(qint64, bool = false) { return {}; }
}

namespace Utils::KeySequence
{
    inline QKeySequence deleteItem() { return QKeySequence::Delete; }
}

inline void LogMsg(const QString &) {}
