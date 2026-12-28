#include <QRandomGenerator>
#include <QSignalSpy>
#include <QTest>

#include "fixture.h"
#include "gui/rss/articlelistwidget.h"

namespace
{
    QStringList titles(const ArticleListWidget &view)
    {
        QStringList result;
        for (int row = 0; row < view.count(); ++row)
            result.append(view.item(row)->text());
        return result;
    }
}

class RssLiveFilter final : public QObject
{
    Q_OBJECT

private slots:
    void unrelatedArrivalDoesNotChangeSelection()
    {
        RSS::Feed feed;
        auto *original = feed.publish(u"Kernel 6.1"_s);
        feed.publish(u"Desktop release"_s);
        ArticleListWidget list(nullptr);
        list.setRSSItem(&feed, false, u"kernel"_s);
        QCOMPARE(titles(list), QStringList {u"Kernel 6.1"_s});
        list.setCurrentRow(0);
        QSignalSpy inserts(list.model(), &QAbstractItemModel::rowsInserted);
        QSignalSpy changes(&list, &QListWidget::currentItemChanged);
        auto *ignored = feed.publish(u"Desktop update"_s);
        QCOMPARE(titles(list), QStringList {u"Kernel 6.1"_s});
        QCOMPARE(inserts.count(), 0);
        QVERIFY(!list.mapRSSArticle(ignored));
        QCOMPARE(list.currentItem(), list.mapRSSArticle(original));
        auto *match = feed.publish(u"New KERNEL release"_s);
        QCOMPARE(titles(list), (QStringList {u"New KERNEL release"_s, u"Kernel 6.1"_s}));
        QCOMPARE(list.mapRSSArticle(match), list.item(0));
        QCOMPARE(list.currentItem(), list.mapRSSArticle(original));
        QCOMPARE(list.selectedItems().size(), 1);
        QCOMPARE(inserts.count(), 1);
        QCOMPARE(changes.count(), 0);
        QCOMPARE(feed.unreadCount(), 4);
        list.setRSSItem(&feed, false, {});
        QCOMPARE(list.count(), 4);
        QCOMPARE(list.getRSSArticle(list.item(1)), ignored);
    }

    void initialAndLiveResultsAgree_data()
    {
        QTest::addColumn<QString>("filter");
        QTest::addColumn<bool>("unreadOnly");
        QTest::newRow("empty") << QString() << false;
        QTest::newRow("empty-unread") << u""_s << true;
        QTest::newRow("mixed-case") << u"KeRnEl"_s << false;
        QTest::newRow("combined") << u"kernel"_s << true;
        QTest::newRow("unicode") << u"ÉTÉ"_s << false;
        QTest::newRow("literal") << u"[v2]"_s << false;
        QTest::newRow("spaces") << u" kernel "_s << false;
        QTest::newRow("no-match") << u"missing"_s << true;
    }

    void initialAndLiveResultsAgree()
    {
        QFETCH(QString, filter);
        QFETCH(bool, unreadOnly);
        RSS::Feed feed;
        ArticleListWidget live(nullptr);
        live.setRSSItem(&feed, unreadOnly, filter);
        for (const auto &name : {u"Kernel"_s, u"New kernel release"_s, u"été [v2]"_s,
                                 u"Other package"_s, u""_s, u"kernel [v2]"_s})
        {
            for (const bool alreadyRead : {false, true})
            {
                feed.publish(name, alreadyRead);
                ArticleListWidget rebuilt(nullptr);
                rebuilt.setRSSItem(&feed, unreadOnly, filter);
                QCOMPARE(titles(live), titles(rebuilt));
                for (int row = 0; row < live.count(); ++row)
                {
                    auto *article = live.getRSSArticle(live.item(row));
                    QCOMPARE(article, rebuilt.getRSSArticle(rebuilt.item(row)));
                    QCOMPARE(live.mapRSSArticle(article), live.item(row));
                    QVERIFY(article->title().contains(filter, Qt::CaseInsensitive));
                    QVERIFY(!unreadOnly || !article->isRead());
                }
            }
        }
    }

    void changingFiltersAndFeeds()
    {
        RSS::Feed first;
        RSS::Feed second;
        ArticleListWidget list(nullptr);
        QString filter = u"alpha"_s;
        list.setRSSItem(&first, false, filter);
        filter = u"beta"_s;
        first.publish(u"Beta"_s);
        first.publish(u"Alpha"_s);
        QCOMPARE(titles(list), QStringList {u"Alpha"_s});
        list.setRSSItem(&first, false, filter);
        first.publish(u"Alpha 2"_s);
        first.publish(u"Beta 2"_s);
        QCOMPARE(titles(list), (QStringList {u"Beta 2"_s, u"Beta"_s}));
        list.setRSSItem(&second, true, u"gamma"_s);
        first.publish(u"Gamma old feed"_s);
        second.publish(u"Beta 3"_s);
        second.publish(u"Gamma read"_s, true);
        second.publish(u"Gamma new feed"_s);
        QCOMPARE(titles(list), QStringList {u"Gamma new feed"_s});
        list.setRSSItem(nullptr, false, {});
        second.publish(u"Gamma detached"_s);
        QCOMPARE(list.count(), 0);
        list.setRSSItem(&second, false, {});
        QCOMPARE(list.count(), 4);
        second.publish(u"Any title"_s);
        QCOMPARE(list.count(), 5);
    }

    void folderReplaysAndForwardsOnlyMatches()
    {
        RSS::Session session;
        ArticleListWidget list(nullptr);
        list.setRSSItem(&session.root, true, u"debian"_s);
        auto *child = new RSS::Feed;
        auto *oldMatch = child->publish(u"Debian stable"_s);
        child->publish(u"Fedora"_s);
        child->publish(u"Debian old release"_s, true);
        session.attach(child);
        QCOMPARE(titles(list), QStringList {u"Debian stable"_s});
        list.setCurrentRow(0);
        child->publish(u"Ubuntu"_s);
        child->publish(u"DEBIAN testing"_s);
        QCOMPARE(titles(list), (QStringList {u"DEBIAN testing"_s, u"Debian stable"_s}));
        QCOMPARE(list.currentItem(), list.mapRSSArticle(oldMatch));
        QCOMPARE(session.root.unreadCount(), 4);
        session.detach(child);
        QCOMPARE(list.count(), 0);
        child->publish(u"Debian detached"_s);
        QCOMPARE(list.count(), 0);
        delete child;
    }

    void interleavedUpdates()
    {
        RSS::Feed feed;
        ArticleListWidget list(nullptr);
        const QStringList filters {u""_s, u"alpha"_s, u"ÉTÉ"_s, u"2"_s, u"[x]"_s, u"neither"_s};
        const QStringList names {u"Alpha"_s, u"ALPHA beta"_s, u"été"_s, u"Release 2"_s, u"[x]"_s, u""_s};
        QRandomGenerator random(23278);
        QString filter;
        bool unreadOnly = false;
        list.setRSSItem(&feed, unreadOnly, filter);
        for (int step = 0; step < 1000; ++step)
        {
            const int action = random.bounded(6);
            if (action == 0)
            {
                filter = filters.at(random.bounded(static_cast<int>(filters.size())));
                unreadOnly = random.bounded(2) != 0;
                list.setRSSItem(&feed, unreadOnly, filter);
            }
            else if ((action <= 2) && !feed.articles().isEmpty())
            {
                const auto articles = feed.articles();
                feed.remove(articles.at(random.bounded(static_cast<int>(articles.size()))));
            }
            else
            {
                feed.publish(names.at(random.bounded(static_cast<int>(names.size()))), random.bounded(2) != 0);
            }

            int row = 0;
            for (auto *article : asConst(feed.articles()))
            {
                if ((unreadOnly && article->isRead()) || (article->title().indexOf(filter, 0, Qt::CaseInsensitive) < 0))
                {
                    QVERIFY(!list.mapRSSArticle(article));
                    continue;
                }
                QVERIFY(row < list.count());
                QCOMPARE(list.getRSSArticle(list.item(row)), article);
                QCOMPARE(list.mapRSSArticle(article), list.item(row));
                ++row;
            }
            QCOMPARE(list.count(), row);
        }
    }

    void removingHiddenAndVisibleArticles()
    {
        RSS::Feed feed;
        ArticleListWidget list(nullptr);
        list.setRSSItem(&feed, false, u"visible"_s);
        auto *hidden = feed.publish(u"Other"_s);
        auto *shown = feed.publish(u"Visible"_s);
        auto *theme = UIThemeManager::instance();
        theme->enableColors(true);
        QVERIFY(list.mapRSSArticle(shown));
        QCOMPARE(list.mapRSSArticle(shown)->foreground().color(), QColor(Qt::blue));
        hidden->markAsRead();
        shown->markAsRead();
        QCOMPARE(list.mapRSSArticle(shown)->foreground().color(), QColor(Qt::darkGray));
        theme->enableColors(false);
        QCOMPARE(list.count(), 1);
        feed.remove(hidden);
        QCOMPARE(list.count(), 1);
        QCOMPARE(list.getRSSArticle(list.item(0)), shown);
        feed.remove(shown);
        QCOMPARE(list.count(), 0);
    }
};

QTEST_MAIN(RssLiveFilter)
#include "rss-test.moc"
