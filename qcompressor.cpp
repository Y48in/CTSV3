#include "qcompressor.h"
#include "zlib.h"

QCompressor::QCompressor()
{

}

bool QCompressor::gzipDecompress(QByteArray input, QByteArray &output)
{
    // Prepare output
    output.clear();

    // Is there something to do?
    if(input.length() > 0)
    {
        // Prepare inflater status
        z_stream strm;
        strm.zalloc = Z_NULL;
        strm.zfree = Z_NULL;
        strm.opaque = Z_NULL;
        strm.avail_in = 0;
        strm.next_in = Z_NULL;

        // Initialize inflater
        int ret = inflateInit2(&strm, GZIP_WINDOWS_BIT);

        if (ret != Z_OK)
            return(false);

        // Extract pointer to input data
        char *input_data = input.data();
        int input_data_left = input.length();

        // Decompress data until available
        do {
            // Determine current chunk size
            int chunk_size = qMin(GZIP_CHUNK_SIZE, input_data_left);

            // Check for termination
            if(chunk_size <= 0)
                break;

            // Set inflater references
            strm.next_in = (unsigned char*)input_data;
            strm.avail_in = chunk_size;

            // Update interval variables
            input_data += chunk_size;
            input_data_left -= chunk_size;

            // Inflate chunk and cumulate output
            do {

                // Declare vars
                char out[GZIP_CHUNK_SIZE];

                // Set inflater references
                strm.next_out = (unsigned char*)out;
                strm.avail_out = GZIP_CHUNK_SIZE;

                // Try to inflate chunk
                ret = inflate(&strm, Z_NO_FLUSH);

                switch (ret) {
                case Z_NEED_DICT:
                    ret = Z_DATA_ERROR;
                case Z_DATA_ERROR:
                case Z_MEM_ERROR:
                case Z_STREAM_ERROR:
                    // Clean-up
                    inflateEnd(&strm);

                    // Return
                    return(false);
                }

                // Determine decompressed size
                int have = (GZIP_CHUNK_SIZE - strm.avail_out);

                // Cumulate result
                if(have > 0)
                    output.append((char*)out, have);

            } while (strm.avail_out == 0);

        } while (ret != Z_STREAM_END);

        // Clean-up
        inflateEnd(&strm);

        // Return
        return (ret == Z_STREAM_END);
    }
    else
        return(true);
}

QByteArray QCompressor::gzipCompress(const QByteArray &data)
{
    // Compress the data using qCompress
    QByteArray compressedData = qCompress(data);

    // Strip the first six bytes (a 4-byte length put on by qCompress and a 2-byte zlib header)
    // and the last four bytes (a zlib integrity check).
    compressedData.remove(0, 6);
    compressedData.chop(4);

    // Create a QByteArray for the header and footer
    QByteArray header, footer;

    // Use QDataStream to write data into the header and footer
    QDataStream ds1(&header, QIODevice::WriteOnly);
    QDataStream ds2(&footer, QIODevice::WriteOnly);

    // Prepend a generic 10-byte gzip header (see RFC 1952)
    ds1 << quint16(0x1f8b) << quint16(0x0800) << quint16(0x0000)
        << quint16(0x0000) << quint16(0x000b);

    // Append a four-byte CRC-32 of the uncompressed data
    // Append 4 bytes uncompressed input size modulo 2^32
    ds2.setByteOrder(QDataStream::LittleEndian);
    ds2 << crc32buf(data) << quint32(data.size());

    // Return the header, compressed data, and footer concatenated together
    return header + compressedData + footer;
}

quint32 QCompressor::crc32buf(const QByteArray &data)
{
    // Define the CRC table
    static const QList<quint32> crc_32_tab = make_crc_table();

    // Function to update CRC
    auto updateCRC32 = [](unsigned char ch, quint32 crc) {
        return (crc_32_tab[((crc) ^ ((quint8)ch)) & 0xff] ^ ((crc) >> 8));
    };

    // Calculate the CRC-32
    return ~std::accumulate(
        data.begin(),
        data.end(),
        quint32(0xFFFFFFFF),
        updateCRC32);
}
