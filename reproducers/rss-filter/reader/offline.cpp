// A deterministic in-memory replacement for the download boundary.
// Every response comes from local literals. No URL or file is fetched.
#include <QNetworkCookie>
#include <QTimer>
#include <QUrl>

#include "base/global.h"
#include "base/net/downloadmanager.h"

namespace
{
    constexpr char first[] = R"rss(
      <item><title>Debian stable installer</title><guid>stable</guid>
        <pubDate>Mon, 14 Dec 2026 12:00:00 +0000</pubDate>
        <description>A small installation image for 64-bit PCs.</description></item>
      <item><title>Fedora Workstation</title><guid>workstation</guid>
        <pubDate>Sun, 13 Dec 2026 12:00:00 +0000</pubDate></item>
      <item><title>Debian live desktop</title><guid>live</guid>
        <pubDate>Sat, 12 Dec 2026 12:00:00 +0000</pubDate></item>
    )rss";

    constexpr char added[] = R"rss(
      <item><title>Ubuntu Desktop</title><guid>desktop</guid>
        <pubDate>Wed, 16 Dec 2026 12:00:00 +0000</pubDate></item>
      <item><title>Debian testing installer</title><guid>testing</guid>
        <pubDate>Tue, 15 Dec 2026 12:00:00 +0000</pubDate></item>
    )rss";

    class LocalResponse final : public Net::DownloadHandler
    {
    public:
        using Net::DownloadHandler::DownloadHandler;
        void cancel() override { deleteLater(); }
    };

    int updates = 0;
}

Net::DownloadManager *Net::DownloadManager::m_instance = nullptr;

Net::DownloadManager::DownloadManager(QObject *parent)
    : QObject(parent)
{
}

void Net::DownloadManager::initInstance()
{
    m_instance = new DownloadManager;
}

void Net::DownloadManager::freeInstance()
{
    delete m_instance;
    m_instance = nullptr;
}

Net::DownloadManager *Net::DownloadManager::instance()
{
    return m_instance;
}

Net::DownloadHandler *Net::DownloadManager::download(const Net::DownloadRequest &request, bool)
{
    auto *handler = new LocalResponse(this);
    Net::DownloadResult result;
    result.url = request.url();
    if (result.url == u"https://feed.invalid/images.xml")
    {
        if (updates >= 2)
            qFatal("Unexpected third refresh");
        ++updates;
        result.status = Net::DownloadStatus::Success;
        result.data = QByteArrayLiteral("<rss version='2.0'><channel><title>Linux images</title>");
        if (updates == 2)
            result.data += added;
        result.data += first;
        result.data += QByteArrayLiteral("</channel></rss>");
        qInfo() << "Returning in-memory XML release" << updates;
    }
    else if (result.url != u"https://feed.invalid/favicon.ico")
        qFatal("Unexpected URL");
    QTimer::singleShot(0, handler, [handler, result]
    {
        emit handler->finished(result);
        handler->deleteLater();
    });
    return handler;
}

void Net::DownloadManager::registerSequentialService(const Net::ServiceID &, std::chrono::seconds) {}
bool Net::DownloadManager::hasSupportedScheme(QStringView) { return false; }
QList<QNetworkCookie> Net::DownloadManager::cookiesForUrl(const QUrl &) const { return {}; }
bool Net::DownloadManager::setCookiesFromUrl(const QList<QNetworkCookie> &, const QUrl &) { return false; }
QList<QNetworkCookie> Net::DownloadManager::allCookies() const { return {}; }
void Net::DownloadManager::setAllCookies(const QList<QNetworkCookie> &) {}
bool Net::DownloadManager::deleteCookie(const QNetworkCookie &) { return false; }

// Only the value object getters used by RSS::Feed are needed by the fixture.
Net::DownloadRequest::DownloadRequest(const QString &url) : m_url(url) {}
QString Net::DownloadRequest::url() const { return m_url; }
Net::DownloadRequest &Net::DownloadRequest::saveToFile(bool value) { m_saveToFile = value; return *this; }
Net::DownloadRequest &Net::DownloadRequest::destFileName(const Path &value) { m_destFileName = value; return *this; }
Net::ServiceID Net::ServiceID::fromURL(const QUrl &url) { return {url.host(), url.port(80)}; }
std::size_t Net::qHash(const ServiceID &service, const std::size_t seed) { return qHashMulti(seed, service.hostName, service.port); }
bool Net::operator==(const ServiceID &a, const ServiceID &b) { return (a.hostName == b.hostName) && (a.port == b.port); }
Net::DownloadRequest &Net::DownloadRequest::url(const QString &value) { m_url = value; return *this; }
QString Net::DownloadRequest::userAgent() const { return m_userAgent; }
Net::DownloadRequest &Net::DownloadRequest::userAgent(const QString &value) { m_userAgent = value; return *this; }
qint64 Net::DownloadRequest::limit() const { return m_limit; }
Net::DownloadRequest &Net::DownloadRequest::limit(qint64 value) { m_limit = value; return *this; }
bool Net::DownloadRequest::saveToFile() const { return m_saveToFile; }
Path Net::DownloadRequest::destFileName() const { return m_destFileName; }
bool Net::DownloadRequest::allowInsecureRedirect() const { return m_allowInsecureRedirect; }
Net::DownloadRequest &Net::DownloadRequest::allowInsecureRedirect(bool value) { m_allowInsecureRedirect = value; return *this; }
