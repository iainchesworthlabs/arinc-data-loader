# SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
# The libFuzzer harnesses for what this library parses (docs/fuzzing.md). Built only with ADL_ENABLE_FUZZING
# (cmake/Fuzzing.cmake); each has a seed corpus and a directory of past crashes. They link the test keys, so
# that what they are given can reach the payload readers and the manifest reader past the signature check.
#
#   licence    the signed envelope, the licence payload, a revocation list, the clock file and the dates
#   companion  the manifest of a companion (companion.json) and the file that signs it (companion.sig)
#   companion_keys  the list of the keys that sign companions (companion-keys.json), the file that signs it
#              (companion-keys.sig) and the file of the highest serial seen
adl_add_fuzz_target(licence adl::licence_test_keys)
adl_add_fuzz_target(companion adl::licence_test_keys)
adl_add_fuzz_target(companion_keys adl::licence_test_keys)
