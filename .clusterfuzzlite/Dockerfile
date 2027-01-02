# SPDX-License-Identifier: GPL-3.0-or-later
# The image ClusterFuzzLite builds the libFuzzer harnesses in (docs/fuzzing.md). The base image is
# pinned by digest; Dependabot's docker ecosystem moves it.
FROM gcr.io/oss-fuzz-base/base-builder@sha256:a8afac76d8d4c0a9df880108400a35421ba02a94fe6fe8bd6a11ce17bad5600f

COPY . $SRC/arinc-data-loader
COPY .clusterfuzzlite/build.sh $SRC/build.sh
WORKDIR $SRC/arinc-data-loader
