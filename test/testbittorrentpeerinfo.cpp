/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  qBittorrent contributors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include <libtorrent/peer_info.hpp>

#include <QBitArray>
#include <QObject>
#include <QTest>

#include "base/bittorrent/peerinfo.h"

class TestBittorrentPeerInfo final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestBittorrentPeerInfo)

public:
    TestBittorrentPeerInfo() = default;

private slots:
    void testRelevance() const
    {
        // Exercise both a partial byte and a full byte at the end of the bitfield.
        for (const int pieceCount : {17, 56})
        {
            QBitArray localPieces(pieceCount, true);
            lt::peer_info peer;
            peer.pieces.resize(pieceCount, true);
            QCOMPARE(BitTorrent::PeerInfo(peer, localPieces).relevance(), 0.0);

            localPieces.clearBit(0);
            localPieces.clearBit(pieceCount - 1);
            QCOMPARE(BitTorrent::PeerInfo(peer, localPieces).relevance(), 1.0);

            peer.pieces.clear_bit(lt::piece_index_t {pieceCount - 1});
            QCOMPARE(BitTorrent::PeerInfo(peer, localPieces).relevance(), 0.5);

            peer.pieces.clear_bit(lt::piece_index_t {0});
            QCOMPARE(BitTorrent::PeerInfo(peer, localPieces).relevance(), 0.0);
        }
    }

    void testRelevanceWithDifferentPieceCounts() const
    {
        const QBitArray localPieces(4);
        lt::peer_info peer;
        QCOMPARE(BitTorrent::PeerInfo(peer, localPieces).relevance(), 0.0);

        peer.pieces.resize(2, true);
        QCOMPARE(BitTorrent::PeerInfo(peer, localPieces).relevance(), 0.5);

        peer.pieces.resize(8, true);
        QCOMPARE(BitTorrent::PeerInfo(peer, localPieces).relevance(), 1.0);
    }
};

QTEST_APPLESS_MAIN(TestBittorrentPeerInfo)
#include "testbittorrentpeerinfo.moc"
