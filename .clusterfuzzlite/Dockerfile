# SPDX-License-Identifier: GPL-3.0-or-later
# The image ClusterFuzzLite builds the libFuzzer harnesses in (docs/fuzzing.md). The base image is
# pinned by digest; Dependabot's docker ecosystem moves it.
FROM gcr.io/oss-fuzz-base/base-builder@sha256:ea5306822b4d2cb1981372838767e831cd9d7ea399473c135952adcf06303a27

COPY . $SRC/arinc-data-loader
COPY .clusterfuzzlite/build.sh $SRC/build.sh
WORKDIR $SRC/arinc-data-loader
