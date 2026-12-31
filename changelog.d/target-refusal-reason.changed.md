**A target can say why it did not store a file.** `IoFailure` has a new `reason`, and the data loader's
operator sees it in place of "could not store a file of the load". A store that gives no reason works as
before. See [the ARINC 615A target](docs/arinc615a-target.md).
