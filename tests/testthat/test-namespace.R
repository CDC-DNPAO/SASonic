# Other packages call SASonic::fread_sas() without library(SASonic). The other
# tests attach the package, so only a fresh R session can show whether this works.

test_that("functions work when the package is not attached", {
  skip_if_not_installed("callr")
  skip_if_not(testthat::is_checking(),
              "runs under R CMD check, against the installed package")
  res <- callr::r(function() {
    data.table::setDTthreads(2)          # CRAN allows at most 2 threads
    f <- system.file("extdata", c("nhanes_sample.sas7bdat", "nhanes_sample.xpt"),
                     package = "SASonic")
    c(nrow(SASonic::fread_sas(f[1])), nrow(SASonic::fread_xpt(f[2])),
      nrow(SASonic::sas_vars(f[1])))
  })
  expect_identical(res, c(500L, 500L, 7L))
})
