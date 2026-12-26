#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>
#include <QTreeView>
#include <QVBoxLayout>

#include "fixtures.h"
#include "previewselectdialog.h"

using Dialog = PreviewSelectDialog;

namespace
{
    QTreeView *showDialog(Dialog &dialog)
    {
        auto *list = dialog.findChild<QTreeView *>(u"previewList"_s);
        Q_ASSERT(list);
        dialog.show();
        dialog.activateWindow();
        list->setFocus(Qt::TabFocusReason);
        QApplication::processEvents();
        return list;
    }

    void saveOrder(const BitTorrent::Torrent &torrent, int column, Qt::SortOrder order, bool moveName)
    {
        Dialog dialog(nullptr, &torrent);
        dialog.resize(620, 200);
        auto *list = showDialog(dialog);
        if (moveName)
            list->header()->moveSection(0, 1);
        list->setColumnWidth(Dialog::NAME, 270);
        list->setColumnWidth(Dialog::SIZE, 120);
        list->sortByColumn(column, order);
        QApplication::processEvents();
    }

    int selectedFile(const QTreeView *list)
    {
        const auto selected = list->selectionModel()->selectedRows(Dialog::FILE_INDEX);
        if (selected.size() != 1)
            return -1;
        return selected.first().data().toInt();
    }

    void expectPreview(Dialog &dialog, QTreeView *list, Qt::Key key, int expected)
    {
        QSignalSpy preview(&dialog, &Dialog::fileSelected);
        QTest::keyClick(list, key, (key == Qt::Key_Enter) ? Qt::KeypadModifier : Qt::NoModifier);
        QCOMPARE(preview.size(), 1);
        QCOMPARE(preview.first().first().toInt(), expected);
    }
}

class CheckPreview final : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        settings.clear();
    }

    void selection_data()
    {
        QTest::addColumn<int>("column");
        QTest::addColumn<Qt::SortOrder>("order");
        QTest::addColumn<bool>("moveName");
        QTest::addColumn<int>("firstFile");
        QTest::addColumn<int>("secondFile");
        QTest::newRow("default") << -1 << Qt::AscendingOrder << false << 1 << 2;
        QTest::newRow("name-asc") << int(Dialog::NAME) << Qt::AscendingOrder << false << 1 << 2;
        QTest::newRow("name-desc") << int(Dialog::NAME) << Qt::DescendingOrder << false << 5 << 4;
        QTest::newRow("size-asc") << int(Dialog::SIZE) << Qt::AscendingOrder << false << 5 << 1;
        QTest::newRow("size-desc") << int(Dialog::SIZE) << Qt::DescendingOrder << false << 3 << 2;
        QTest::newRow("progress-asc") << int(Dialog::PROGRESS) << Qt::AscendingOrder << false << 5 << 1;
        QTest::newRow("progress-desc") << int(Dialog::PROGRESS) << Qt::DescendingOrder << false << 3 << 2;
        QTest::newRow("moved-name") << int(Dialog::PROGRESS) << Qt::DescendingOrder << true << 3 << 2;
    }

    void selection()
    {
        QFETCH(int, column);
        QFETCH(Qt::SortOrder, order);
        QFETCH(bool, moveName);
        QFETCH(int, firstFile);
        QFETCH(int, secondFile);
        const BitTorrent::Torrent torrent;
        if (column >= 0)
            saveOrder(torrent, column, order, moveName);

        Dialog dialog(nullptr, &torrent);
        auto *list = showDialog(dialog);
        QCOMPARE(list->hasFocus(), true);
        QCOMPARE(list->isColumnHidden(Dialog::FILE_INDEX), true);
        QCOMPARE(list->header()->visualIndex(Dialog::NAME), moveName ? 1 : 0);
        QCOMPARE(list->header()->sortIndicatorSection(), column >= 0 ? column : int(Dialog::NAME));
        QCOMPARE(list->header()->sortIndicatorOrder(), order);
        QCOMPARE(list->model()->index(0, Dialog::FILE_INDEX).data().toInt(), firstFile);

        if ((column == Dialog::PROGRESS) && (order == Qt::DescendingOrder) && !moveName)
        {
            const QString image = qEnvironmentVariable("PREVIEW_PNG");
            if (!image.isEmpty())
                QVERIFY(dialog.grab().save(image));
            QCOMPARE(list->selectionModel()->selectedRows().size(), 1);
            qInfo() << "Current row" << list->currentIndex().row()
                    << "selected row" << list->selectionModel()->selectedRows().first().row()
                    << "selected file index" << selectedFile(list);
        }

        QCOMPARE(list->currentIndex().row(), 0);
        QCOMPARE(list->currentIndex().column(), int(Dialog::NAME));
        QCOMPARE(selectedFile(list), firstFile);
        QTest::keyClick(list, Qt::Key_Down);
        QCOMPARE(list->currentIndex().row(), 1);
        QCOMPARE(selectedFile(list), secondFile);
        QTest::keyClick(list, Qt::Key_Up);
        QCOMPARE(list->currentIndex().row(), 0);
        QCOMPARE(selectedFile(list), firstFile);
        QTest::keyClick(list, Qt::Key_End);
        QCOMPARE(list->currentIndex().row(), 4);
        QCOMPARE(selectedFile(list), list->model()->index(4, Dialog::FILE_INDEX).data().toInt());
        QTest::keyClick(list, Qt::Key_Home);
        QCOMPARE(list->currentIndex().row(), 0);
        QCOMPARE(selectedFile(list), firstFile);
        QTest::keyClick(list, Qt::Key_PageDown);
        QVERIFY(list->currentIndex().row() > 0);
        QCOMPARE(selectedFile(list), list->currentIndex().siblingAtColumn(Dialog::FILE_INDEX).data().toInt());
        QTest::keyClick(list, Qt::Key_PageUp);
        QCOMPARE(list->currentIndex().row(), 0);
        QCOMPARE(selectedFile(list), firstFile);
    }

    void sortWhileOpen()
    {
        const BitTorrent::Torrent torrent;
        Dialog dialog(nullptr, &torrent);
        auto *list = showDialog(dialog);
        QTest::keyClick(list, Qt::Key_Down);
        QCOMPARE(selectedFile(list), 2);
        list->sortByColumn(Dialog::NAME, Qt::DescendingOrder);
        QApplication::processEvents();
        QCOMPARE(list->currentIndex().row(), 3);
        QCOMPARE(selectedFile(list), 2);
        QTest::keyClick(list, Qt::Key_Up);
        QCOMPARE(list->currentIndex().row(), 2);
        QCOMPARE(selectedFile(list), 3);
    }

    void activation_data()
    {
        QTest::addColumn<int>("key");
        QTest::addColumn<bool>("moveDown");
        QTest::newRow("return") << int(Qt::Key_Return) << false;
        QTest::newRow("enter") << int(Qt::Key_Enter) << false;
        QTest::newRow("down-return") << int(Qt::Key_Return) << true;
        QTest::newRow("down-enter") << int(Qt::Key_Enter) << true;
    }

    void activation()
    {
        QFETCH(int, key);
        QFETCH(bool, moveDown);
        const BitTorrent::Torrent torrent;
        saveOrder(torrent, Dialog::PROGRESS, Qt::DescendingOrder, false);
        Dialog dialog(nullptr, &torrent);
        auto *list = showDialog(dialog);
        if (moveDown)
            QTest::keyClick(list, Qt::Key_Down);
        expectPreview(dialog, list, static_cast<Qt::Key>(key), moveDown ? 2 : 3);
    }

    void previewButton()
    {
        const BitTorrent::Torrent torrent;
        saveOrder(torrent, Dialog::PROGRESS, Qt::DescendingOrder, false);
        Dialog dialog(nullptr, &torrent);
        showDialog(dialog);
        QSignalSpy preview(&dialog, &Dialog::fileSelected);
        auto *box = dialog.findChild<QDialogButtonBox *>();
        QVERIFY(box);
        QTest::mouseClick(box->button(QDialogButtonBox::Ok), Qt::LeftButton);
        QCOMPARE(preview.size(), 1);
        QCOMPARE(preview.first().first().toInt(), 3);
    }

    void cancel()
    {
        const BitTorrent::Torrent torrent;
        Dialog dialog(nullptr, &torrent);
        showDialog(dialog);
        QSignalSpy preview(&dialog, &Dialog::fileSelected);
        QSignalSpy cancel(&dialog, &QDialog::rejected);
        auto *box = dialog.findChild<QDialogButtonBox *>();
        QVERIFY(box);
        QTest::mouseClick(box->button(QDialogButtonBox::Cancel), Qt::LeftButton);
        QCOMPARE(preview.size(), 0);
        QCOMPARE(cancel.size(), 1);
    }

    void doubleClick()
    {
        const BitTorrent::Torrent torrent;
        Dialog dialog(nullptr, &torrent);
        auto *list = showDialog(dialog);
        QSignalSpy preview(&dialog, &Dialog::fileSelected);
        const auto pos = list->visualRect(list->model()->index(2, Dialog::NAME)).center();
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::mouseDClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QCOMPARE(preview.size(), 1);
        QCOMPARE(preview.first().first().toInt(), 3);
    }

    void noPreviewableFiles()
    {
        BitTorrent::Torrent torrent;
        torrent.files.resize(1);
        Dialog dialog(nullptr, &torrent);
        const auto *list = showDialog(dialog);
        QVERIFY(!list->currentIndex().isValid());
        QCOMPARE(selectedFile(list), -1);
        QSignalSpy preview(&dialog, &Dialog::fileSelected);
        dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->click();
        QCOMPARE(preview.size(), 0);
    }

    // Standard keyboard control. Mirrors the default editable combo and
    // button-box wiring. This is deliberately not a claim about physical keys.
    void keypadProbe_data()
    {
        QTest::addColumn<int>("key");
        QTest::addColumn<bool>("enabled");
        QTest::addColumn<bool>("focusCancel");
        QTest::newRow("return") << int(Qt::Key_Return) << true << false;
        QTest::newRow("keypad") << int(Qt::Key_Enter) << true << false;
        QTest::newRow("disabled") << int(Qt::Key_Enter) << false << false;
        QTest::newRow("cancel") << int(Qt::Key_Enter) << true << true;
    }

    void keypadProbe()
    {
        QFETCH(int, key);
        QFETCH(bool, enabled);
        QFETCH(bool, focusCancel);
        QDialog dialog;
        QVBoxLayout layout(&dialog);
        QComboBox combo;
        combo.setEditable(true);
        combo.addItem(u"Sample"_s);
        layout.addWidget(&combo);
        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        layout.addWidget(&buttons);
        connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        QSignalSpy accepted(&dialog, &QDialog::accepted);
        QSignalSpy rejected(&dialog, &QDialog::rejected);
        buttons.button(QDialogButtonBox::Ok)->setEnabled(enabled);
        dialog.show();
        dialog.activateWindow();
        auto *focus = focusCancel ? static_cast<QWidget *>(buttons.button(QDialogButtonBox::Cancel)) : &combo;
        focus->setFocus(Qt::TabFocusReason);
        QApplication::processEvents();
        QVERIFY(focus->hasFocus());
        QTest::keyClick(focus, static_cast<Qt::Key>(key), (key == Qt::Key_Enter) ? Qt::KeypadModifier : Qt::NoModifier);
        QCOMPARE(accepted.size(), (enabled && !focusCancel) ? 1 : 0);
        QCOMPARE(rejected.size(), focusCancel ? 1 : 0);
    }
};

QTEST_MAIN(CheckPreview)
#include "check.moc"
