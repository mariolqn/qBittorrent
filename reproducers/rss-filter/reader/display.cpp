#include <QApplication>
#include <QDebug>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSplitter>
#include <QTemporaryDir>
#include <QTest>

#include "base/global.h"
#include "base/logger.h"
#include "base/net/downloadmanager.h"
#include "base/path.h"
#include "base/preferences.h"
#include "base/profile.h"
#include "base/rss/rss_article.h"
#include "base/rss/rss_feed.h"
#include "base/rss/rss_session.h"
#include "base/settingsstorage.h"
#include "gui/lineedit.h"
#include "gui/rss/articlelistwidget.h"
#include "gui/rss/feedlistwidget.h"
#include "gui/rss/rsswidget.h"
#include "gui/uithememanager.h"

namespace
{
    QStringList visibleTitles(const ArticleListWidget &list)
    {
        QStringList titles;
        for (int i = 0; i < list.count(); ++i)
            titles << list.item(i)->text();
        return titles;
    }

    bool waitForArticleCount(RSS::Feed *feed, const int count)
    {
        return QTest::qWaitFor([feed, count]
        {
            return !feed->isLoading() && !feed->hasError() && (feed->articles().size() == count);
        }, 5000);
    }
}

// RSS::Session grants creator access to Application. This test only creates
// an RSS session. It never starts qBittorrent's application or BitTorrent session.
class Application
{
public:
    static int exercise(const QString &capture, const QString &view)
    {
        RSS::Session session;
        session.setProcessingEnabled(true);
        const auto result = session.addFeed(u"https://feed.invalid/images.xml"_s, u"Linux images"_s);
        if (!result || !waitForArticleCount(result.value(), 3))
            return 11;
        auto *feed = result.value();

        RSSWidget widget(nullptr);
        widget.resize(790, 212);
        widget.show();
        auto *list = widget.findChild<ArticleListWidget *>();
        auto *feeds = widget.findChild<FeedListWidget *>();
        auto *edit = widget.findChild<LineEdit *>();
        auto *refresh = widget.findChild<QPushButton *>(u"updateAllButton"_s);
        if (!list || !feeds || !edit || !refresh || (edit->placeholderText() != u"Filter feed items..."))
            return 12;
        widget.findChild<QSplitter *>(u"splitterSide"_s)->setSizes({160, 610});
        widget.findChild<QSplitter *>(u"splitterMain"_s)->setSizes({290, 320});
        if (view == u"feed")
            feeds->setCurrentItem(feeds->mapRSSItem(feed));
        else if (view == u"all")
            feeds->setCurrentItem(feeds->stickyItemAllArticles());
        else if (view == u"unread")
            feeds->setCurrentItem(feeds->stickyItemUnreadArticles());
        else
            return 22;
        qInfo() << "RSS view" << view << "Qt" << qVersion() << "platform" << QApplication::platformName();
        QApplication::processEvents();
        if (list->count() != 3)
            return 13;

        edit->setFocus();
        QTest::keyClicks(edit, u"debian"_s);
        QApplication::processEvents();
        qInfo() << "Before refresh" << edit->text() << visibleTitles(*list);
        const QStringList initial {u"Debian stable installer"_s, u"Debian live desktop"_s};
        if ((edit->text() != u"debian") || (visibleTitles(*list) != initial))
            return 14;
        list->setCurrentRow(0);
        const auto *selected = list->currentItem();
        QSignalSpy selectionChanges(list, &QListWidget::currentItemChanged);

        QSignalSpy newArticles(feed, &RSS::Item::newArticle);
        QSignalSpy changes(edit, &QLineEdit::textChanged);
        QTest::mouseClick(refresh, Qt::LeftButton);
        if (!waitForArticleCount(feed, 5) || (newArticles.size() != 2))
            return 15;
        QApplication::processEvents();
        if (changes.size() || (edit->text() != u"debian") || !edit->isVisible() || !list->isVisible())
            return 16;

        const QStringList titles = visibleTitles(*list);
        qInfo() << "After Update all" << edit->text() << titles;
        qInfo() << "Underlying feed size" << feed->articles().size()
                << "newArticle signals" << newArticles.size() << "filter edits during refresh" << changes.size();
        const QStringList expected {u"Debian testing installer"_s, u"Debian stable installer"_s, u"Debian live desktop"_s};
        const bool correct = (titles == expected);
        if (!correct && (titles != (QStringList{u"Ubuntu Desktop"_s} + expected)))
            return 17;
        // Let the clear-button fade finish so the two captures are comparable.
        QTest::qWait(400);
        if (!selected || (list->currentItem() != selected) || !selected->isSelected()
                || !selectionChanges.isEmpty() || (feed->unreadCount() != 5))
            return 23;
        qInfo() << "Selection preserved, unread articles" << feed->unreadCount();
        if (!widget.grab().save(capture))
            return 18;

        // A rebuilt list should always agree with the live list.
        feeds->setCurrentItem((view == u"all") ? feeds->mapRSSItem(feed) : feeds->stickyItemAllArticles());
        if (visibleTitles(*list) != expected)
            return 19;
        feeds->setCurrentItem(feeds->mapRSSItem(feed));
        if (visibleTitles(*list) != expected)
            return 20;
        edit->setFocus();
        QTest::keyClick(edit, Qt::Key_Escape);
        qInfo() << "After clearing filter" << visibleTitles(*list);
        if (!edit->text().isEmpty() || (list->count() != 5) || !visibleTitles(*list).contains(u"Ubuntu Desktop"_s))
            return 21;
        qInfo() << "Live results equal rebuilt results:" << correct;
        return correct ? 0 : 1;
    }
};

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_STYLE_OVERRIDE", "Fusion");
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(u"RssDisplayFixture"_s);
    QTemporaryDir root(QCoreApplication::applicationDirPath() + u"/profile-XXXXXX"_s);
    if (!root.isValid() || ((argc != 2) && (argc != 3)))
        return 10;

    Logger::initInstance();
    Profile::initInstance(Path(root.path()), u"Test"_s, false);
    SettingsStorage::initInstance();
    Preferences::initInstance();
    UIThemeManager::initInstance();
    Net::DownloadManager::initInstance();
    const int result = Application::exercise(QString::fromLocal8Bit(argv[1]),
            (argc == 3) ? QString::fromLocal8Bit(argv[2]) : u"feed"_s);
    Net::DownloadManager::freeInstance();
    UIThemeManager::freeInstance();
    Preferences::freeInstance();
    SettingsStorage::freeInstance();
    Profile::freeInstance();
    Logger::freeInstance();
    return result;
}
