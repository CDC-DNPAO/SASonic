\docType{package}
\name{SASonic-package}
\alias{SASonic-package}
\alias{SASonic}
\title{SASonic: Fast Readers for SAS Data Files and Transport Files}
\description{
SASonic reads SAS files into R, as a \code{data.table}. SAS is not needed.
\itemize{
  \item \code{\link{fread_sas}} reads SAS data files (\code{.sas7bdat}),
  including compressed ones.
  \item \code{\link{fread_xpt}} reads SAS transport files (\code{.xpt}), such as
  NHANES and BRFSS data files, also from a \code{.zip} file.
  \item \code{\link{sas_vars}} lists the variables in either kind of file.
}
Whole pages of rows are decoded at once in compiled code, using several threads,
which makes these functions several times faster than those in the haven package.
See the help page of each function for timings.

SAS is a registered trademark of SAS Institute Inc., which is not connected with
this package.
}
\section{Threads}{
The number of threads follows \code{data.table::getDTthreads()}, and can be
changed with \code{data.table::setDTthreads()} or the argument \code{nthreads}.
The results are the same for any number of threads.

Multithreading needs OpenMP. It works without any setup on Windows and Linux,
and on macOS with R 4.3 or later and packages from CRAN. On a Mac, SASonic uses
one thread if R is not CRAN's build (for example, R installed with Homebrew or
conda), if R is older than 4.3.0, or, possibly, if the package comes from a
repository other than CRAN. The README file has more on this.
}
\author{
David S Freedman

Maintainer: David S Freedman <DavidSFreedman@gmail.com>

Other contributors: Evan Miller (author of ReadStat), the haven authors, and the
pandas contributors [contributors, copyright holders]; see the file COPYRIGHTS in
the installed package.
}
\seealso{
\code{\link{fread_sas}}, \code{\link{fread_xpt}}, \code{\link{sas_vars}}
}
\keyword{package}
