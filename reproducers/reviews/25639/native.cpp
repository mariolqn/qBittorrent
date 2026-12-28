#include <array>
#include <cstdlib>

#include <QApplication>
#include <QBitArray>
#include <QDateTime>
#include <QDebug>
#include <QDialogButtonBox>
#include <QDir>
#include <QFuture>
#include <QHeaderView>
#include <QKeyEvent>
#include <QPushButton>
#include <QSignalSpy>
#include <QStyle>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>
#include <QUrl>

#include "base/bittorrent/infohash.h"
#include "base/bittorrent/peeraddress.h"
#include "base/bittorrent/peerinfo.h"
#include "base/bittorrent/sslparameters.h"
#include "base/bittorrent/torrent.h"
#include "base/bittorrent/torrentinfo.h"
#include "base/bittorrent/trackerentry.h"
#include "base/bittorrent/trackerentrystatus.h"
#include "base/global.h"
#include "base/logger.h"
#include "base/path.h"
#include "base/preferences.h"
#include "base/profile.h"
#include "base/settingsstorage.h"
#include "gui/previewselectdialog.h"
#include "gui/uithememanager.h"

namespace BitTorrent
{
    // The real torrent interface, without a network session or files on disk.
    class Sample final : public Torrent
    {
    public:
        QString name() const override { return u"Preview review"_s; }
        int filesCount() const override { return 4; }
        Path filePath(int index) const override
        {
            const std::array names {u"Readme.txt"_s, u"A.mp4"_s, u"B.mp4"_s, u"C.mp4"_s};
            return Path(names.at(index));
        }
        qlonglong fileSize(int index) const override { return (index + 1) * 1024 * 1024; }
        QList<qreal> filesProgress() const override { return {1.0, 0.25, 0.75, 1.0}; }
        #include "unused-torrent-methods.inc"
    };
}

class Delivery final : public QObject
{
public:
    Delivery(QTreeView *list, PreviewSelectDialog *dialog)
        : m_list(list), m_dialog(dialog)
    {
        list->installEventFilter(this);
        dialog->installEventFilter(this);
    }

    int receivedByList = 0;
    int receivedByDialog = 0;

protected:
    bool eventFilter(QObject *obj, QEvent *event) override
    {
        if (event->type() == QEvent::KeyPress)
        {
            const int key = static_cast<QKeyEvent *>(event)->key();
            if ((key == Qt::Key_Enter) || (key == Qt::Key_Return))
            {
                receivedByList += (obj == m_list);
                receivedByDialog += (obj == m_dialog);
            }
        }
        return false;
    }

private:
    QTreeView *m_list;
    PreviewSelectDialog *m_dialog;
};

static int exercise(const bool sorted)
{
    const BitTorrent::Sample torrent;
    if (sorted)
    {
        PreviewSelectDialog prior(nullptr, &torrent);
        auto *list = prior.findChild<QTreeView *>(u"previewList"_s);
        list->sortByColumn(PreviewSelectDialog::PROGRESS, Qt::DescendingOrder);
    }

    PreviewSelectDialog dialog(nullptr, &torrent);
    auto *list = dialog.findChild<QTreeView *>(u"previewList"_s);
    auto *ok = dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
    dialog.show();
    dialog.activateWindow();
    list->setFocus(Qt::TabFocusReason);
    if (!QTest::qWaitFor([list] { return list->hasFocus() && (QApplication::focusWidget() == list); }, 3000))
    {
        qWarning() << "The native application could not focus the list.";
        return 20;
    }
    qInfo() << "Platform" << QGuiApplication::platformName() << "style" << dialog.style()->metaObject()->className()
            << "Qt" << qVersion() << "focus" << list->hasFocus() << "default" << ok->isDefault()
            << "editable" << list->currentIndex().flags().testFlag(Qt::ItemIsEditable)
            << "edit triggers" << list->editTriggers();
    if (!ok->isDefault() || !ok->isEnabled())
        return 21;

    int failures = 0;
    // Observe each event as it reaches the list and potentially its parent.
    for (const bool navigate : {false, true})
    {
        if (navigate)
            QTest::keyClick(list, Qt::Key_Down);
        const auto selected = list->selectionModel()->selectedRows(PreviewSelectDialog::FILE_INDEX);
        const int expectedFile = navigate ? 2 : (sorted ? 3 : 1);
        if ((selected.size() != 1) || (selected.first().data().toInt() != expectedFile)
            || (selected.first().row() != list->currentIndex().row()))
        {
            qWarning() << "Unexpected selection" << selected << list->currentIndex();
            return 22;
        }
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter})
        {
            Delivery delivery(list, &dialog);
            QSignalSpy previews(&dialog, &PreviewSelectDialog::fileSelected);
            QSignalSpy clicks(ok, &QPushButton::clicked);
            if (!list->hasFocus() || !dialog.isActiveWindow())
                return 23;
            QTest::keyClick(list->window()->windowHandle(), key,
                            (key == Qt::Key_Enter) ? Qt::KeypadModifier : Qt::NoModifier);
            QApplication::processEvents();
            const int actualFile = previews.isEmpty() ? -1 : previews.first().first().toInt();
            qInfo() << (navigate ? "down" : "initial") << (key == Qt::Key_Enter ? "keypad Enter" : "Return")
                    << "list" << delivery.receivedByList << "dialog" << delivery.receivedByDialog
                    << "button clicks" << clicks.size() << "fileSelected" << previews.size()
                    << "actual file" << actualFile << "expected" << expectedFile;
            if (delivery.receivedByList != 1)
                return 24;
            if ((clicks.size() != 1) || (previews.size() != 1) || (actualFile != expectedFile))
                ++failures;
        }
    }
    QSignalSpy clicks(&dialog, &PreviewSelectDialog::fileSelected);
    QTest::mouseClick(ok, Qt::LeftButton);
    if ((clicks.size() != 1) || (clicks.first().first().toInt() != 2))
        return 25;
    qInfo() << "Preview button control passed. Activation failures" << failures;
    return failures;
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(u"PreviewReview"_s);
    QTemporaryDir root(QCoreApplication::applicationDirPath() + u"/profile-XXXXXX"_s);
    if (!root.isValid())
        return 26;
    Logger::initInstance();
    Profile::initInstance(Path(root.path()), u"Test"_s, false);
    SettingsStorage::initInstance();
    Preferences::initInstance();
    UIThemeManager::initInstance();
    const int result = exercise(!app.arguments().contains(u"--default-order"_s));
    UIThemeManager::freeInstance();
    Preferences::freeInstance();
    SettingsStorage::freeInstance();
    Profile::freeInstance();
    Logger::freeInstance();
    return result;
}
