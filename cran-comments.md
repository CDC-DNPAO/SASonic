## New submission

This is the first submission of SASonic.

* fread_sas() and sas_vars() read SAS data files (.sas7bdat), and fread_xpt()
  reads SAS transport files (.xpt). The decoding is in C++, using the R C API
  (no Rcpp), with optional OpenMP multithreading. The configure script tests
  whether OpenMP works; without it the package is built single-threaded.
* fread_sas() and fread_xpt() are many times faster than the corresponding functions
  in the haven package.
* The layout of .sas7bdat files follows the open-source readers ReadStat, pandas
  and Parso, and the lists of SAS date formats come from haven. The authors of
  ReadStat, haven and pandas are in Authors@R; Parso was only consulted. All four
  are described in inst/COPYRIGHTS, with the license texts of the first three; the
  Copyright field in DESCRIPTION refers to this file. The SAS test files in
  tests/testthat/fixtures come from pandas (BSD 3-Clause License); the README
  files there list the few that do not.
* Files with anything fread_sas() does not recognize are passed to
  haven::read_sas(). haven is a suggested package, and the tests that need it are
  skipped when it is not installed.
* The compiled code was also run on Linux on randomly damaged files: 12,000 SAS
  data files (half of them compressed) and 12,000 transport files under
  AddressSanitizer and UndefinedBehaviorSanitizer, and 800 and 400 under
  ThreadSanitizer. No errors were detected.
* The tests use at most 2 threads.

<!-- TO DO BEFORE SUBMISSION: these checks have NOT been run yet on this version.
Run each one, correct the R versions, fill in the results below, remove any
environment that was not used, and then delete the "[to be checked]" marks and this
comment. -->

## Test environments

* [to be checked] local macOS (Apple silicon), R 4.6.2: devtools::check()
* [to be checked] win-builder, R-devel: devtools::check_win_devel()
* [to be checked] macOS builder: devtools::check_mac_release()
* [to be checked] R-hub, Linux, Windows and macOS: rhub::rhub_check()

## R CMD check results

[to be checked] _ errors | _ warnings | _ notes

(Explain any notes here. "New submission" is expected, and win-builder may note that
there is a configure script.)
