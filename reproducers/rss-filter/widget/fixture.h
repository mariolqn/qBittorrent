#pragma once

#include <algorithm>
#include <optional>

#include <QColor>
#include <QIcon>
#include <QJsonValue>
#include <QSize>

#include "base/global.h"
#include "base/rss/rss_article.h"
#include "base/rss/rss_item.h"
#include "base/rss/rss_folder.h"

namespace RSS
{
    // Provide only the ownership operations needed by the production Folder.
    class Session final
    {
    public:
        Folder root;
        void attach(Item *item) { root.addItem(item); }
        void detach(Item *item) { root.removeItem(item); }
    };

    class Feed final : public Item
    {
    public:
        Feed() : Item(u"Test feed"_s) {}

        Article *publish(const QString &title, const bool read = false)
        {
            auto *article = new Article(this, {{Article::KeyId, QString::number(++m_id)},
                                               {Article::KeyTitle, title}, {Article::KeyIsRead, read}});
            m_items.prepend(article);
            connect(article, &Article::read, this, &Item::articleRead);
            emit newArticle(article);
            return article;
        }

        void remove(Article *article)
        {
            emit articleAboutToBeRemoved(article);
            m_items.removeOne(article);
            delete article;
        }

        QList<Article *> articles() const override { return m_items; }
        int unreadCount() const override
        {
            return std::ranges::count_if(m_items, [](const Article *a) { return !a->isRead(); });
        }

        void markAsRead() override
        {
            for (auto *article : asConst(m_items))
                article->markAsRead();
        }

        void refresh() override {}
        void updateFetchDelay() override {}
        QJsonValue toJsonValue(bool) const override { return {}; }

    private:
        void cleanup() override {}
        QList<Article *> m_items;
        int m_id = 0;
    };
}

class UIThemeManager final : public QObject
{
    Q_OBJECT

public:
    static UIThemeManager *instance()
    {
        static UIThemeManager manager;
        return &manager;
    }

    QColor getColor(const QString &key) const
    {
        if (!m_colorsEnabled)
            return {};
        return key == u"RSS.ReadArticle" ? QColor(Qt::darkGray) : QColor(Qt::blue);
    }

    void enableColors(bool enabled)
    {
        m_colorsEnabled = enabled;
        emit themeChanged();
    }

    QIcon getIcon(const QString &, const QString &) const { return {}; }

signals:
    void themeChanged();

private:
    bool m_colorsEnabled = false;
};

namespace Utils::Gui
{
    inline QSize smallIconSize() { return {16, 16}; }
}

namespace BitTorrent
{
    struct TorrentDescriptor
    {
        static std::optional<TorrentDescriptor> parse(const QString &)
        {
            qFatal("Unexpected torrent parsing in a UI test");
        }
    };
}
