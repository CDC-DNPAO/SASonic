## New submission

This is the first submission of SASonic.

* fread_sas() and sas_vars() read SAS data files (.sas7bdat), and fread_xpt()
  reads SAS transport files (.xpt). The decoding is in C++, using the R C API
  (no Rcpp), with optional OpenMP multithreading. The configure script tests
  whether OpenMP works; without it the package is built single-threaded.
* The layout of .sas7bdat files follows the open-source readers ReadStat, pandas
  and Parso. Their authors are listed in Authors@R, and their notices are in
  inst/COPYRIGHTS, referenced by the Copyright field in DESCRIPTION. The test
  files in tests/testthat/fixtures come from pandas (BSD 3-Clause License; see
  the README in fixtures/sas7bdat).
* Files with anything fread_sas() does not recognize are passed to
  haven::read_sas(). haven is a suggested package, and the tests that need it are
  skipped when it is not installed.
* The compiled code was also run on Linux on randomly damaged files: 12,000 SAS
  data files (half of them compressed) and 12,000 transport files under
  AddressSanitizer and UndefinedBehaviorSanitizer, and 800 and 400 under
  ThreadSanitizer. No errors were detected.
* The tests use at most 2 threads.

## Test environments

(to be filled in before submission)

## R CMD check results

(to be filled in before submission)
