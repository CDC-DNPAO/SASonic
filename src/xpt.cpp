// Compiled code for fread_xpt() (R/fread_xpt.R). The rows of a transport file
// are decoded by C_sas7bdat_decode() in sas7bdat.cpp; the routines here look
// for another dataset, and unzip and check data from a zip file. The zlib library
// does the last two if the configure script found that it works, and defined
// SASONIC_ZLIB. If not, R unzips the files, and the checksum is computed here.

#include <cstring>
#include <cstdint>
#include <cstdlib>
#ifdef SASONIC_ZLIB
#include <zlib.h>
#endif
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

// Can C_xpt_inflate be used?
extern "C" SEXP C_xpt_has_zlib() {
#ifdef SASONIC_ZLIB
  return Rf_ScalarLogical(TRUE);
#else
  return Rf_ScalarLogical(FALSE);
#endif
}

#ifdef SASONIC_ZLIB
// The most bytes given to zlib at once, which counts them in an unsigned int.
static const R_xlen_t ZLIB_MAX = (R_xlen_t) 1 << 30;

static uint32_t checksum(uint32_t c0, const unsigned char *b, R_xlen_t n) {
  uLong c = c0;
  for (R_xlen_t i = 0; i < n; i += ZLIB_MAX)
    c = crc32(c, b + i, (uInt) (n - i < ZLIB_MAX ? n - i : ZLIB_MAX));
  return (uint32_t) (c & 0xFFFFFFFFUL);
}
#else
// The bytes are handled 8 at a time ("slicing-by-8"), which is about 4 times
// as fast as one at a time: table[k][v] is the effect of a byte v that has k
// more bytes after it in the group, and the 8 effects are combined with XOR.
// The bytes are taken one by one from the block, so the result does not depend
// on the machine's byte order.
static uint32_t checksum(uint32_t c0, const unsigned char *b, R_xlen_t n) {
  uint32_t table[8][256];
  for (uint32_t i = 0; i < 256; i++) {
    uint32_t t = i;
    for (int j = 0; j < 8; j++) t = (t & 1) ? 0xEDB88320u ^ (t >> 1) : t >> 1;
    table[0][i] = t;
  }
  for (int k = 1; k < 8; k++)
    for (int i = 0; i < 256; i++)
      table[k][i] = (table[k - 1][i] >> 8) ^ table[0][table[k - 1][i] & 0xFF];
  uint32_t c = ~c0;
  R_xlen_t i = 0;
  for (; n - i >= 8; i += 8)
    c = table[7][b[i] ^ (c & 0xFF)] ^ table[6][b[i + 1] ^ ((c >> 8) & 0xFF)] ^
        table[5][b[i + 2] ^ ((c >> 16) & 0xFF)] ^ table[4][b[i + 3] ^ (c >> 24)] ^
        table[3][b[i + 4]] ^ table[2][b[i + 5]] ^ table[1][b[i + 6]] ^ table[0][b[i + 7]];
  for (; i < n; i++) c = table[0][b[i] ^ (c & 0xFF)] ^ (c >> 8);   // the last few
  return ~c;
}
#endif

// The checksum (CRC-32) used in zip files.
//   block  raw: the next bytes
//   crc    double: the checksum of the bytes before these, 0 at the start
// Returns the checksum of all the bytes so far.
extern "C" SEXP C_xpt_crc32(SEXP block, SEXP crc) {
  if (TYPEOF(block) != RAWSXP || TYPEOF(crc) != REALSXP || XLENGTH(crc) != 1)
    Rf_error("internal error: invalid arguments in C_xpt_crc32");
  const double c0 = REAL(crc)[0];
  if (!(c0 >= 0 && c0 <= 4294967295.0))
    Rf_error("internal error: invalid checksum in C_xpt_crc32");
  return Rf_ScalarReal((double) checksum((uint32_t) c0, RAW(block), XLENGTH(block)));
}

#ifdef SASONIC_ZLIB

// Unzipping one file, piece by piece. C_xpt_inflate_new() starts it and returns
// an external pointer to an `inflater`, for C_xpt_inflate(). R frees it, also
// after an error or an interrupt, when the pointer is garbage collected.
struct inflater {
  z_stream s;
  bool ended;          // the end of the data, or an error, was reached
};

static SEXP inflater_tag() { return Rf_install("SASonic_inflater"); }

static void inflater_free(SEXP ptr) {
  if (TYPEOF(ptr) != EXTPTRSXP) return;
  inflater *z = (inflater *) R_ExternalPtrAddr(ptr);
  if (!z) return;
  R_ClearExternalPtr(ptr);             // so that it cannot be used or freed again
  inflateEnd(&z->s);
  std::free(z);
}

extern "C" SEXP C_xpt_inflate_new() {
  // The pointer and its finalizer come first: these can fail (no memory), and
  // R would then not know about anything allocated before
  SEXP ptr = PROTECT(R_MakeExternalPtr(NULL, inflater_tag(), R_NilValue));
  R_RegisterCFinalizerEx(ptr, inflater_free, TRUE);
  inflater *z = (inflater *) std::calloc(1, sizeof(inflater));   // all 0, as zlib wants
  if (!z) Rf_error("not enough memory to unzip");
  // -15: the data are stored without the header that zlib expects otherwise
  if (inflateInit2(&z->s, -15) != Z_OK) {
    std::free(z);
    Rf_error("not enough memory to unzip");
  }
  R_SetExternalPtrAddr(ptr, z);
  UNPROTECT(1);
  return ptr;
}

// Unzip the next piece.
//   ptr    from C_xpt_inflate_new()
//   block  raw: compressed bytes, that follow those of the call before
//   from   double: number of bytes at the start of block that were already used
//   n_out  double: the most bytes to return
// Returns list(bytes, used, ended): the unzipped bytes; how many bytes of block
// were used so far, including `from`; and TRUE if the end of the compressed data
// was reached. If fewer than n_out bytes are returned and the end was not
// reached, the next block is needed. Returns NULL if the data are not valid.
//
// zlib does not write more than it is told there is room for, or read more than
// it is given, whatever the data hold.
extern "C" SEXP C_xpt_inflate(SEXP ptr, SEXP block, SEXP from, SEXP n_out) {
  if (TYPEOF(ptr) != EXTPTRSXP || R_ExternalPtrTag(ptr) != inflater_tag() ||
      TYPEOF(block) != RAWSXP || TYPEOF(from) != REALSXP || XLENGTH(from) != 1 ||
      TYPEOF(n_out) != REALSXP || XLENGTH(n_out) != 1)
    Rf_error("internal error: invalid arguments in C_xpt_inflate");
  inflater *z = (inflater *) R_ExternalPtrAddr(ptr);
  if (!z || z->ended) Rf_error("internal error: nothing left to unzip");
  const R_xlen_t n = XLENGTH(block);
  const double f = REAL(from)[0], m = REAL(n_out)[0];
  if (n > ZLIB_MAX || !(f >= 0 && f <= (double) n) || !(m >= 1 && m <= (double) ZLIB_MAX))
    Rf_error("internal error: invalid sizes in C_xpt_inflate");

  SEXP res = PROTECT(Rf_allocVector(VECSXP, 3));
  SEXP out = PROTECT(Rf_allocVector(RAWSXP, (R_xlen_t) m));
  // No R functions are called while zlib holds pointers to these
  z->s.next_in = RAW(block) + (R_xlen_t) f;
  z->s.avail_in = (uInt) (n - (R_xlen_t) f);
  z->s.next_out = RAW(out);
  z->s.avail_out = (uInt) m;
  const int status = inflate(&z->s, Z_NO_FLUSH);
  const R_xlen_t left = z->s.avail_in, got = (R_xlen_t) m - (R_xlen_t) z->s.avail_out;
  z->s.next_in = NULL;
  z->s.next_out = NULL;
  z->s.avail_in = z->s.avail_out = 0;

  // Z_BUF_ERROR only means that nothing could be done without more input
  z->ended = status != Z_OK && status != Z_BUF_ERROR;
  if (status == Z_MEM_ERROR) Rf_error("not enough memory to unzip");
  if (z->ended && status != Z_STREAM_END) {
    UNPROTECT(2);
    return R_NilValue;
  }
  if (got == (R_xlen_t) m) {
    SET_VECTOR_ELT(res, 0, out);
  } else {
    SEXP part = Rf_allocVector(RAWSXP, got);
    SET_VECTOR_ELT(res, 0, part);
    if (got > 0) std::memcpy(RAW(part), RAW(out), (size_t) got);
  }
  SET_VECTOR_ELT(res, 1, Rf_ScalarReal((double) (n - left)));
  SET_VECTOR_ELT(res, 2, Rf_ScalarLogical(z->ended));
  UNPROTECT(2);
  return res;
}

#else   // without zlib: xpt_unzip() in R/fread_xpt.R does not call these
extern "C" SEXP C_xpt_inflate_new() {
  Rf_error("internal error: SASonic was built without zlib");
}
extern "C" SEXP C_xpt_inflate(SEXP, SEXP, SEXP, SEXP) {
  Rf_error("internal error: SASonic was built without zlib");
}
#endif
