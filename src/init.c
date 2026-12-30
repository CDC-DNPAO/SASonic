// Register the package's compiled routines with R (required by CRAN).
#include <R.h>
#include <Rinternals.h>
#include <R_ext/Rdynload.h>

extern SEXP C_sas7bdat_decode(SEXP pages, SEXP page_size, SEXP page_idx,
                              SEXP row_start, SEXP row_count, SEXP keep,
                              SEXP row_len, SEXP col_offset, SEXP col_width,
                              SEXP col_numeric, SEXP big_endian,
                              SEXP max_rows, SEXP out, SEXP out_start,
                              SEXP nthreads, SEXP lev, SEXP nlev, SEXP fmax,
                              SEXP seen);
extern SEXP C_sas7bdat_text(SEXP out, SEXP j, SEXP strings);
extern SEXP C_xpt_member(SEXP block, SEXP first, SEXP limit);
extern SEXP C_xpt_crc32(SEXP block, SEXP crc);
extern SEXP C_xpt_has_zlib(void);
extern SEXP C_xpt_inflate_new(void);
extern SEXP C_xpt_inflate(SEXP ptr, SEXP block, SEXP from, SEXP n_out);
extern SEXP C_sas7bdat_levels(SEXP lev, SEXP n, SEXP w);
extern SEXP C_sas7bdat_recode(SEXP cols, SEXP maps, SEXP nthreads);
extern SEXP C_sas7bdat_pread(SEXP path, SEXP offset, SEXP nbytes,
                             SEXP nthreads);
extern SEXP C_sas7bdat_inflate(SEXP pages, SEXP page_size, SEXP fmt,
                               SEXP row_len, SEXP method, SEXP max_rows,
                               SEXP started, SEXP rows_per_vpage,
                               SEXP nthreads);

static const R_CallMethodDef CallEntries[] = {
  {"C_sas7bdat_decode", (DL_FUNC) &C_sas7bdat_decode, 19},
  {"C_sas7bdat_text", (DL_FUNC) &C_sas7bdat_text, 3},
  {"C_xpt_member", (DL_FUNC) &C_xpt_member, 3},
  {"C_xpt_crc32", (DL_FUNC) &C_xpt_crc32, 2},
  {"C_xpt_has_zlib", (DL_FUNC) &C_xpt_has_zlib, 0},
  {"C_xpt_inflate_new", (DL_FUNC) &C_xpt_inflate_new, 0},
  {"C_xpt_inflate", (DL_FUNC) &C_xpt_inflate, 4},
  {"C_sas7bdat_levels", (DL_FUNC) &C_sas7bdat_levels, 3},
  {"C_sas7bdat_recode", (DL_FUNC) &C_sas7bdat_recode, 3},
  {"C_sas7bdat_pread",  (DL_FUNC) &C_sas7bdat_pread,   4},
  {"C_sas7bdat_inflate", (DL_FUNC) &C_sas7bdat_inflate, 9},
  {NULL, NULL, 0}
};

void R_init_SASonic(DllInfo *dll) {
  R_registerRoutines(dll, NULL, CallEntries, NULL, NULL);
  R_useDynamicSymbols(dll, FALSE);
}
