#ifndef QCOMPRESSOR_H
#define QCOMPRESSOR_H

#include <QByteArray>
#include <QDataStream>
#include <QIODevice>
#include <QtGlobal>
#include <QList>

#define GZIP_WINDOWS_BIT 15 + 16
#define GZIP_CHUNK_SIZE 32 * 1024

class QCompressor
{
public:
    QCompressor();

    static bool gzipDecompress(QByteArray input, QByteArray &output);

    static QByteArray gzipCompress(const QByteArray& data);

private:
    static inline quint32 crc32buf(const QByteArray& data);
    static QList<quint32> make_crc_table() {
        QList<quint32> crcTable;
        quint32 polynomial = 0xEDB88320;
        quint32 remainder;
        quint8 b = 0;
        do {
            remainder = b;
            for (quint32 bit = 8; bit > 0; --bit) {
                if (remainder & 1)
                    remainder = (remainder >> 1) ^ polynomial;
                else
                    remainder = (remainder >> 1);
            }
            crcTable.append(remainder);
        } while(0 != ++b);
        return crcTable;
    }
};

#endif // QCOMPRESSOR_H
