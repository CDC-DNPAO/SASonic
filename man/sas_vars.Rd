\name{sas_vars}
\alias{sas_vars}
\title{List the Variables in a SAS File}
\description{
\code{sas_vars} lists the variables in a SAS data file (\code{.sas7bdat}) or a SAS
transport file (\code{.xpt}) without reading the data into R: their names, types,
widths, formats and labels. It also gives the number of rows.

It is useful for choosing the variables to read from a large file, with the
\code{cols} argument of \code{\link{fread_sas}} or \code{\link{fread_xpt}}.
}
\usage{
sas_vars(file, member = NULL, trailing = TRUE)
}
\arguments{
  \item{file}{Path to a \code{.sas7bdat} file, a \code{.xpt} file, or a
    \code{.zip} file that holds one or more \code{.xpt} files.}
  \item{member}{Only for a \code{.zip} file that holds more than one
    \code{.xpt} file: the name of one of these, or \code{"all"} for a named list
    with the variables of each (see \code{\link{fread_xpt}}).}
  \item{trailing}{If \code{TRUE} (the default), blanks at the end of the file name
    do not matter (see \code{\link{fread_xpt}}).}
}
\details{
Names are listed as they are stored in the file. \code{fread_sas} and
\code{fread_xpt} add a leading \code{"."} to the few that are not valid in R, such
as \code{_TYPE_} (see Variable names, in the Details of \code{\link{fread_sas}}).
Either name can be used in \code{cols}.

Transport files: most of these do not state their number of rows, so
\code{sas_vars} looks through the whole file to count them. This can take a moment
for a very large file. A \code{.zip} file is first unzipped to R's temporary folder,
which takes longer.
}
\value{
A \code{data.frame} with one row per variable, in the order of the file, and the
columns
\item{name}{name of the variable}
\item{type}{\code{"double"} (numeric) or \code{"character"}}
\item{width}{number of bytes used for each value in the file. For a numeric
  variable this is 8, unless a SAS \code{LENGTH} statement made it shorter.}
\item{format}{SAS format, such as \code{"DATE"}, or \code{""} if there is none}
\item{label}{variable label, or \code{""} if there is none}

It also has these attributes, which can be seen with, for example,
\code{attr(sas_vars(file), "rows")}:
\item{rows}{number of rows}
\item{encoding}{text encoding stated in the file, such as \code{"UTF-8"};
  \code{"unknown"} for transport files, which do not state it}
\item{compression}{\code{"none"}, \code{"RLE"} (made with \code{COMPRESS=CHAR}) or
  \code{"RDC"} (\code{COMPRESS=BINARY})}
\item{unsupported}{only for a \code{.sas7bdat} file that \code{fread_sas} cannot
  decode, and passes to \code{haven::read_sas()}: the reason. Some of these files
  are recognized only when the data are read, and do not have this attribute.}

For a \code{.zip} file with \code{member = "all"}, a named list of these
data.frames.
}
\seealso{
\code{\link{fread_sas}} and \code{\link{fread_xpt}}, which read the data.
}
\examples{
f <- system.file("extdata", "nhanes_sample.sas7bdat", package = "SASonic")
v <- sas_vars(f)
v
attr(v, "rows")

# The same for a transport file
sas_vars(system.file("extdata", "nhanes_sample.xpt", package = "SASonic"))

# Read only the variables whose labels mention weight or height
fread_sas(f, cols = v$name[grepl("weight|height", v$label, ignore.case = TRUE)])
}
\keyword{IO}
\keyword{file}
