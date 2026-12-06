# SPDX-License-Identifier: GPL-3.0-or-later
# The image ClusterFuzzLite builds the libFuzzer harnesses in (docs/fuzzing.md). The base image is
# pinned by digest; Dependabot's docker ecosystem moves it.
FROM gcr.io/oss-fuzz-base/base-builder@sha256:f39f16806b3f1ef94e42d6866abdcc7ff6f5038225b9cc4c8054fadc91f9a77a

COPY . $SRC/arinc-data-loader
COPY .clusterfuzzlite/build.sh $SRC/build.sh
WORKDIR $SRC/arinc-data-loader
