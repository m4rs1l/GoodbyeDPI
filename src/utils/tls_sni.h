/*
 * TLS ClientHello Server Name Indication (SNI) extractor.
 *
 * Parses the record, handshake and extension structure instead of
 * scanning for a byte pattern, so extraction also works when large
 * extensions (for example post-quantum key shares) precede the
 * server_name extension, and does not produce false positives from
 * lookalike byte sequences inside other extensions.
 */

#ifndef TLS_SNI_H
#define TLS_SNI_H

#define TLS_SNI_MAXLEN 253

/*
 * Extract the host_name from the server_name extension of a TLS
 * ClientHello in data[0..len). On success returns 1 and points
 * name_out and name_len_out into data. Returns 0 on any parse failure
 * or invalid hostname; callers may fall back to a heuristic scan.
 */
int tls_extract_sni(const unsigned char *data, unsigned int len,
                    const unsigned char **name_out,
                    unsigned int *name_len_out);

#endif
