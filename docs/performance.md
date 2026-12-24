# Performance

*For developers. What CI runs is [CI](ci.md). The tests for correct operation are in [Testing](testing.md).*

Some parts run on each byte of a load or each packet of a transfer. Catch2's `BENCHMARK` measures their speed, so that
you see immediately when a change makes one of them slower:

| Library | Benchmarks |
| --- | --- |
| `libs/arinc665/bench` | The CRC-16, CRC-32, MD5 and SHA-1 of 1 MiB. Decoding a load's header file. Building and reading back the sample media set |
| `libs/arinc615a/bench` | Encoding and decoding TFTP data packets of 512 and 8192 bytes. Decoding a read request with the checksum option and a FIND answer |

The benchmarks are not part of the ordinary build or test run. The `linux-perf` preset builds the
libraries and the benchmarks only, in Release:

```sh
cmake --preset linux-perf
cmake --build --preset linux-perf
ctest --preset linux-perf        # runs them, about ten seconds; reports go to build/linux-perf/perf/*.xml
python3 tools/ci/perf_compare.py --results build/linux-perf/perf
```

## The budget

`perf-budget.json` holds three values for each benchmark. The first is the mean time in nanoseconds on one runner
class. The second is the percentage that a result can be more than it (`threshold_percent`). The third is a tolerance of some nanoseconds (`slack_ns`), for a benchmark that is too short for the clock.

`tools/ci/perf_compare.py` prints the table and adds it to the job summary. It fails when a result is more than its limit,
when a benchmark has no entry, or when an entry has no benchmark. While `enforce` is `false`, which is how the file
starts, it reports and does not fail.

You can compare times only on the same type of computer. For this reason, the budget comes from a run on the CI runner
and not from a developer's computer. The job's `benchmark-results` artifact holds the reports and a note of the
runner:

1. Run the `Benchmarks (Linux, GCC)` job some times on `develop` (`gh workflow run ci.yml --ref develop -f legs=perf`).
2. Get the reports from the artifact into a directory and run
   `python3 tools/ci/perf_compare.py --results <directory> --update`.
3. Read the diff of `perf-budget.json`, set `enforce` to `true`, and commit it.

If a change makes something slower on purpose, run `--update` in the same way, in the same pull request. The reviewer
reads the diff of the budget.

## In CI

The `Benchmarks (Linux, GCC)` job of `ci.yml` runs in the merge queue and on a push to `develop`, not on a pull
request. It must have a runner that other jobs of the same pull request do not use. Thus a slower result belongs to
one merge. It is part of `CI Status`.
