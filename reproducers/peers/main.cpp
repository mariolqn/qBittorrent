#include <cstdio>
#include <cstdlib>

#include <QBitArray>
#include <QtGlobal>

int main()
{
    std::printf("Qt %s\n", qVersion());
    std::puts("bits  set bits by index  (~local).count(true)  (peer & ~local).count(true)");
    bool matched = true;
    for (const int size : {16, 17, 24, 25, 48, 49, 56, 57})
    {
        QBitArray local(size, true);
        local.clearBit(0);
        const QBitArray peer(size, true);
        const QBitArray missing = ~local;

        qsizetype indexed = 0;
        for (qsizetype i = 0; i < missing.size(); ++i)
        {
            if (missing.testBit(i))
                ++indexed;
        }

        const qsizetype inverted = missing.count(true);
        const qsizetype overlap = (peer & ~local).count(true);
        std::printf("%4d %18lld %21lld %27lld\n", size, static_cast<long long>(indexed),
            static_cast<long long>(inverted), static_cast<long long>(overlap));
        if ((indexed != 1) || (inverted != indexed) || (overlap != indexed))
            matched = false;
    }
    return matched ? EXIT_SUCCESS : EXIT_FAILURE;
}
