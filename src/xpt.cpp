// Compiled code for fread_xpt() (R/fread_xpt.R). The rows of a transport file
// are decoded by C_sas7bdat_decode() in sas7bdat.cpp; the only other routines
// needed look for another dataset, and check data read from a zip file.

#include <cstring>
#include <cstdint>
#define R_NO_REMAP
#include <R.h>
#include <Rinternals.h>

// Look for the start of another dataset. A transport file can hold several,
// one after another, and nothing before the rows says so. Each one begins with
// a MEMBER header record followed by a DSCRPTR header record; records are 80
// bytes, counted from the start of the file.
//   block   raw: consecutive bytes of the file
//   first   double: 0-based position in block of the first record's start
//   limit   double: look only at records that start before this position
// Returns the 0-based position in block of the first MEMBER record, or -1.
// Only records lying completely inside block are looked at.
extern "C" SEXP C_xpt_member(SEXP block, SEXP first, SEXP limit) {
  if (TYPEOF(block) != RAWSXP || TYPEOF(first) != REALSXP || XLENGTH(first) != 1 ||
      TYPEOF(limit) != REALSXP || XLENGTH(limit) != 1)
    Rf_error("internal error: invalid arguments in C_xpt_member");
  const double f = REAL(first)[0], l = REAL(limit)[0];
  if (!(f >= 0 && f <= 1e15) || !(l >= 0 && l <= 1e15))
    Rf_error("internal error: invalid position in C_xpt_member");
  const int64_t n = (int64_t) XLENGTH(block), lim = (int64_t) l;
  const unsigned char *b = RAW(block);
  static const char m5[] = "HEADER RECORD*******MEMBER  HEADER RECORD!!!!!!!",
                    m8[] = "HEADER RECORD*******MEMBV8  HEADER RECORD!!!!!!!",
                    d5[] = "HEADER RECORD*******DSCRPTR HEADER RECORD!!!!!!!",
                    d8[] = "HEADER RECORD*******DSCPTV8 HEADER RECORD!!!!!!!";
  for (int64_t i = (int64_t) f; i < lim && i + 160 <= n; i += 80) {
    if (b[i] != 'H') continue;
    if ((std::memcmp(b + i, m5, 48) == 0 && std::memcmp(b + i + 80, d5, 48) == 0) ||
        (std::memcmp(b + i, m8, 48) == 0 && std::memcmp(b + i + 80, d8, 48) == 0))
      return Rf_ScalarReal((double) i);
  }
  return Rf_ScalarReal(-1);
}

// The checksum used in zip files (CRC-32), which R's unzip() does not check.
//   block  raw: the next bytes of the data
//   crc    double: the checksum of the bytes before these (0 at the start)
// Returns the checksum of all the bytes so far.
//
// The bytes are handled 8 at a time ("slicing-by-8"), which is about 4 times
// as fast as one at a time: table[k][v] is the effect of a byte v that has k
// more bytes after it in the group, and the 8 effects are combined with XOR.
// The bytes are taken one by one from the block, so the result does not depend
// on the machine's byte order.
extern "C" SEXP C_xpt_crc32(SEXP block, SEXP crc) {
  if (TYPEOF(block) != RAWSXP || TYPEOF(crc) != REALSXP || XLENGTH(crc) != 1)
    Rf_error("internal error: invalid arguments in C_xpt_crc32");
  const double c0 = REAL(crc)[0];
  if (!(c0 >= 0 && c0 <= 4294967295.0))
    Rf_error("internal error: invalid checksum in C_xpt_crc32");
  uint32_t table[8][256];
  for (uint32_t i = 0; i < 256; i++) {
    uint32_t t = i;
    for (int j = 0; j < 8; j++) t = (t & 1) ? 0xEDB88320u ^ (t >> 1) : t >> 1;
    table[0][i] = t;
  }
  for (int k = 1; k < 8; k++)
    for (int i = 0; i < 256; i++)
      table[k][i] = (table[k - 1][i] >> 8) ^ table[0][table[k - 1][i] & 0xFF];
  uint32_t c = ~(uint32_t) c0;
  const unsigned char *b = RAW(block);
  const R_xlen_t n = XLENGTH(block);
  R_xlen_t i = 0;
  for (; n - i >= 8; i += 8)
    c = table[7][b[i] ^ (c & 0xFF)] ^ table[6][b[i + 1] ^ ((c >> 8) & 0xFF)] ^
        table[5][b[i + 2] ^ ((c >> 16) & 0xFF)] ^ table[4][b[i + 3] ^ (c >> 24)] ^
        table[3][b[i + 4]] ^ table[2][b[i + 5]] ^ table[1][b[i + 6]] ^ table[0][b[i + 7]];
  for (; i < n; i++) c = table[0][b[i] ^ (c & 0xFF)] ^ (c >> 8);   // the last few
  return Rf_ScalarReal((double) (uint32_t) ~c);
}
