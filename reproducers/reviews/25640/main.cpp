#include <boost/asio/ip/address_v4.hpp>
#include <cstdio>

#include <QApplication>
#include <QBitArray>
#include <QHeaderView>
#include <QLocale>
#include <QStandardItemModel>

#include "fixtures.h"
#include "peerlistwidget.h"
#include "peerlistsortmodel.h"
#include "base/utils/net.h"
#include "base/utils/string.h"

bool Utils::Net::lessThan(const QHostAddress &left, const QHostAddress &right)
{
    return left.toIPv4Address() < right.toIPv4Address();
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (argc != 3) return 2;
    const bool baseline = QString::fromLocal8Bit(argv[1]) == u"base";
    const QString screenshot = QString::fromLocal8Bit(argv[2]);
    PropertiesWidget parent;
    PeerListWidget widget(&parent);
    using View = PeerListWidget;
    constexpr int size = 102417;
    constexpr int missing = 250;
    QBitArray local(size, true);
    local.fill(false, 0, missing);

    for (const int held : {0, missing / 2, missing})
    {
        lt::peer_info peer {};
        peer.client = "Test peer (" + std::to_string(held) + " of 250)";
        peer.pieces.resize(size, false);
        for (int index = 0; index < held; ++index)
            peer.pieces.set_bit(lt::piece_index_t {index});
        if (held == missing)
            peer.pieces.set_all();
        peer.progress = (held == missing) ? 1.0f : static_cast<float>(held) / size;
        peer.flags = {};
        peer.source = {};
        peer.payload_up_speed = peer.payload_down_speed = 0;
        peer.total_upload = peer.total_download = 0;
        peer.downloading_piece_index = lt::piece_index_t {-1};
        peer.connection_type = lt::peer_info::standard_bittorrent;
        peer.set_endpoints({}, {boost::asio::ip::address_v4(0xc0000201u + (held / 125)), 6881});
        parent.torrent.peers.append(BitTorrent::PeerInfo(peer, local));
    }
    for (int col = 0; col < View::COL_COUNT; ++col)
        widget.setColumnHidden(col, col != View::IP && col != View::CLIENT && col != View::RELEVANCE);
    widget.setColumnWidth(View::IP, 133);
    widget.setColumnWidth(View::CLIENT, 230);
    widget.setColumnWidth(View::RELEVANCE, 126);
    widget.sortByColumn(View::RELEVANCE, Qt::DescendingOrder);
    widget.setAlternatingRowColors(true);
    widget.setFocusPolicy(Qt::NoFocus);
    widget.setGeometry(0, 0, 491, 126);
    parent.resize(widget.size());
    parent.show();
    widget.loadPeers(&parent.torrent);
    QApplication::processEvents();
    if (widget.model()->rowCount() != 3) return 3;
    const int height = widget.header()->height() + 3 * widget.sizeHintForRow(0) + 2 * widget.frameWidth();
    widget.resize(491, height + 2);
    parent.resize(widget.size());
    QApplication::processEvents();
    for (int row = 0; row < 3; ++row)
    {
        const QModelIndex index = widget.model()->index(row, View::RELEVANCE);
        const qreal ratio = index.data(PeerListSortModel::UnderlyingDataRole).toReal();
        const QString text = index.data().toString();
        const int hits = 250 - 125 * row;
        const qreal expected = (hits + (baseline ? 4 : 0)) / 250.0;
        std::printf("hits=%d missing=250 ratio=%.3f display=%s\n", hits, ratio, qPrintable(text));
        if ((ratio != expected) || (text != (Utils::String::fromDouble(expected * 100, 1) + u'%')))
            return 4;
    }
    // The IP order matches the tested relevance order. Keep the header arrow
    // clear of the right-aligned label in the narrow screenshot.
    widget.sortByColumn(View::IP, Qt::DescendingOrder);
    QApplication::processEvents();
    return widget.grab().save(screenshot) ? 0 : 5;
}
