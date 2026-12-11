/*
 * TLS ClientHello SNI extractor. See tls_sni.h for the contract.
 */
#include <string.h>
#include "tls_sni.h"

static unsigned int get_be16(const unsigned char *p)
{
    return ((unsigned int)p[0] << 8) | (unsigned int)p[1];
}

static unsigned int get_be24(const unsigned char *p)
{
    return ((unsigned int)p[0] << 16) | ((unsigned int)p[1] << 8) |
           (unsigned int)p[2];
}

static int hostname_valid(const unsigned char *name, unsigned int len)
{
    unsigned int i;

    if (len < 3 || len > TLS_SNI_MAXLEN)
        return 0;
    for (i = 0; i < len; i++) {
        unsigned char c = name[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
              c == '.' || c == '-'))
            return 0;
    }
    return 1;
}

int tls_extract_sni(const unsigned char *data, unsigned int len,
                    const unsigned char **name_out,
                    unsigned int *name_len_out)
{
    unsigned int rec_end, hs_end, pos, ext_total, ext_end, p;

    if (!data || !name_out || !name_len_out)
        return 0;
    *name_out = NULL;
    *name_len_out = 0;

    /* TLS record header: type(1) version(2) length(2) */
    if (len < 5 + 4 + 2 + 32 + 1)
        return 0;
    if (data[0] != 0x16 || data[1] != 0x03)
        return 0;
    if (5u + get_be16(data + 3) > len)
        return 0;
    rec_end = 5u + get_be16(data + 3);

    /* Handshake header: type(1) length(3); must be a ClientHello */
    if (data[5] != 0x01)
        return 0;
    if (4u + get_be24(data + 6) > rec_end - 5u)
        return 0;
    hs_end = 5u + 4u + get_be24(data + 6);

    /* ClientHello body: version(2) random(32) session_id(len+data) */
    pos = 9u + 2u + 32u;
    if (pos >= hs_end)
        return 0;
    pos += 1u + data[pos];
    if (pos + 2u > hs_end)
        return 0;
    pos += 2u + get_be16(data + pos);
    if (pos >= hs_end)
        return 0;
    pos += 1u + data[pos];
    if (pos + 2u > hs_end)
        return 0;
    ext_total = get_be16(data + pos);
    pos += 2u;
    ext_end = pos + ext_total;
    if (ext_end > hs_end)
        return 0;

    for (p = pos; p + 4u <= ext_end;) {
        unsigned int ext_type = get_be16(data + p);
        unsigned int ext_len = get_be16(data + p + 2);
        const unsigned char *val = data + p + 4;
        unsigned int val_end = p + 4u + ext_len;

        if (val_end > ext_end)
            return 0;
        if (ext_type == 0x0000) {
            /* server_name: list_length(2), then entries of
             * type(1) name_length(2) name */
            unsigned int q, list_end;
            if (ext_len < 2u)
                return 0;
            list_end = p + 4u + 2u + get_be16(val);
            if (list_end > val_end)
                return 0;
            for (q = p + 6u; q + 3u <= list_end;) {
                unsigned int name_type = data[q];
                unsigned int name_len = get_be16(data + q + 1);
                q += 3u;
                if (q + name_len > list_end)
                    return 0;
                if (name_type == 0x00) {
                    if (!hostname_valid(data + q, name_len))
                        return 0;
                    *name_out = data + q;
                    *name_len_out = name_len;
                    return 1;
                }
                q += name_len;
            }
            return 0;
        }
        p = val_end;
    }
    return 0;
}
