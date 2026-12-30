# SASonic 0.1.0

First release. The functions were written as part of the cdcanthro package, but
were never in a CRAN release of it.

* fread_sas() reads SAS data files (.sas7bdat) into a data.table, including
  files compressed with COMPRESS=CHAR or COMPRESS=BINARY, from any platform.
* fread_xpt() reads SAS transport files (.xpt), such as NHANES and BRFSS data
  files, also from a .zip file.
* fread_sas() and fread_xpt() are much faster than the corresponding haven functions
  for SAS datasets
* sas_vars() lists the variables in either kind of file: names, types, labels
  and formats.
* A vignette shows how to convert many SAS files to Parquet.
* Dates and datetimes after February 4000 are converted correctly: SAS does not
  treat the years 4000 and 8000 as leap years, so 31DEC9999, often used for "no
  end date", needs a correction of two days. haven makes it from version 2.6.0.
