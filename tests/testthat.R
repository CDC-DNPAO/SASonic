library(testthat)
library(SASonic)

# CRAN allows at most 2 threads
data.table::setDTthreads(2)

test_check("SASonic")
