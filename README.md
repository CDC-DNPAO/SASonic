# SASonic: fast readers for SAS files in R <img src="man/figures/logo.png" align="right" height="138" alt="SASonic logo: a speedometer made of histogram bars, with the needle past the last bar" />

<!-- badges: start -->
[![License: GPL-3](https://img.shields.io/badge/license-GPL--3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)
<!-- badges: end -->

`SASonic` reads SAS files into R quickly, as a `data.table`. You don't need SAS.

| Function | Reads |
|:---------|:------|
| `fread_sas()` | SAS data files (`.sas7bdat`), including compressed files |
| `fread_xpt()` | SAS transport files (`.xpt`), such as NHANES and BRFSS data files, also from a `.zip` file |
| `sas_vars()` | the names, types, labels and formats of the variables in either kind of file |

## Speed

Seconds to read a SAS data file (`.sas7bdat`) with 2.6 million rows and 116
variables on an M5 Pro Mac mini (medians of 3 runs):

| Reader | 60 numeric | 56 character | All 116 |
|:-------|--------:|----------:|----:|
| `haven::read_sas()` | 5.87 | 46.32 | 58.15 |
| `fread_sas()`, 1 thread, `factor_levels = 0` | 0.91 | 2.14 | 3.32 |
| `fread_sas()`, 1 thread, `factor_levels = 10` | 0.90 | 1.79 | 2.82 |
| `fread_sas()`, 8 threads, `factor_levels = 10` | 0.27 | 1.43 | 1.76 |
| `fread_sas()`, 8 threads, `factor_levels = 100` | 0.27 | 1.36 | 1.61 |

With `factor_levels = 10`, the default, `fread_sas()` read the whole file 21 times
faster than haven with one thread, and 33 times faster with 8 threads. With
`factor_levels = 0`, which returns all character variables as character, as haven
does, it was 17 times faster with one thread. The file was already in memory; the
first time a file is read, getting it from the disk takes extra time with either
function.

The gain depends on the file. It is smallest for character variables in which
nearly every value is different, such as IDs.

Transport files are also read quickly: the NHANES physical activity monitor file
for 2005-2006 has 75 million rows and 9 numeric columns. On the same Mac,
`fread_xpt()` read the unzipped `.xpt` file in 0.6 seconds with 8 threads, 45 times
faster than `haven::read_xpt()` (28 seconds). Reading it straight from the `.zip`
file, which haven cannot do, took 2.4 seconds, most of it for unzipping.


To convert a folder of SAS files to Parquet, several files at once, see
`vignette("convert-to-parquet", package = "SASonic")`.

## Installation

```r
install.packages("SASonic")
```

Or, for the development version on GitHub:

```r
install.packages("remotes")
remotes::install_github("CDC-DNPAO/SASonic")
```

The GitHub version needs a C++ compiler: Rtools on Windows, or Apple's command-line tools
(`xcode-select --install`) on macOS. On Linux, also install zlib's development
files (`zlib1g-dev` on Ubuntu, `zlib-devel` on Fedora) to read zipped files faster.

The GitHub version is installed without the vignette, which shows how to convert many
SAS files to Parquet. To include it, install the packages it uses first. Building it
also needs pandoc, which comes with RStudio.

```r
install.packages(c("arrow", "knitr", "rmarkdown"))
remotes::install_github("CDC-DNPAO/SASonic", build_vignettes = TRUE)
```

## Usage

```r
library(SASonic)

sas_vars("mydata.sas7bdat")            # list the variables
d <- fread_sas("mydata.sas7bdat")      # read everything
d <- fread_sas("mydata.sas7bdat", cols = c("id", "sex", "wt"))   # some variables

d <- fread_xpt("DEMO_L.xpt")           # a transport file
d <- fread_xpt("LLCP2025XPT.zip")      # a zipped one
l <- fread_xpt("several.zip", member = "all")   # several in one zip file: a list
```

Notes:

* The result is a `data.table`, not a tibble.
* Character variables with 10 or fewer distinct values become factors. Use
  `factor_levels = 0` to keep them all as character.
* Variables with SAS date, datetime and time formats are converted, as in haven.
* Variable labels are kept, as the `"label"` attribute.
* Names that are not valid in R get a leading ".", so `_STATE` becomes `._STATE`.
* SAS's special missing values (`.A` to `.Z`, `._`) all become `NA`.
* Format catalogs (`.sas7bcat`) and files made with PROC CPORT are not read.

If a large file needs more memory than your computer has, read only the
variables you need (`cols`), and raise `factor_levels` to, for example, 100. See
`?fread_sas` and `?fread_xpt` for details.


## Accuracy

Results are tested against `haven::read_sas()`, `haven::read_xpt()` and the
values published with the test files of the pandas library. Every count and
position read from a file is checked before it is used, so that a damaged file
gives an error and not a crash. `fread_sas()` decodes only what the open-source
readers ReadStat, pandas and Parso agree on; other files are passed to haven, if
it is installed, with a message.

## Multi-threading

The functions use several threads to read the file and to decode the variables.
Only text that has not been seen before is handled by a single thread. Results
are identical for any number of threads. The number follows `data.table::getDTthreads()` and can be changed with
`data.table::setDTthreads()`.

When SASonic is installed, a `configure` script tests whether OpenMP works and
turns it on if it does:

- **Windows and Linux:** OpenMP is used automatically.
- **macOS:** OpenMP is used with R 4.3.0 or later from CRAN, which includes the
  OpenMP runtime (`libomp.dylib`). Homebrew is not needed.

SASonic uses one thread on a Mac if R is not CRAN's build (for example, R
installed with Homebrew or conda) or is older than 4.3.0.

To check whether your installed copy uses OpenMP, run this in Terminal. It
prints `___kmpc_fork_call` on a Mac (or names beginning with `GOMP_` on Linux)
if OpenMP is in use, and nothing otherwise:

```sh
nm -u "$(Rscript -e 'cat(system.file("libs", "SASonic.so", package = "SASonic"))')" | grep -E "kmpc_fork_call|GOMP_parallel"
```

## Credits

SAS does not publish the `.sas7bdat` format. SASonic relies on what the authors
of [ReadStat](https://github.com/WizardMac/ReadStat) (Evan Miller),
[haven](https://github.com/tidyverse/haven),
[pandas](https://github.com/pandas-dev/pandas) and
[Parso](https://github.com/epam/parso) worked out; see `inst/COPYRIGHTS`.

Use of AI. Claude, an AI model from Anthropic, wrote all the code under the
supervision of David Freedman, who is responsible for the package.

SAS is a registered trademark of SAS Institute Inc., which is not connected with
this package.

## Bug reports

Please use the [issue tracker](https://github.com/CDC-DNPAO/SASonic/issues).
