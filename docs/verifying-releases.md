# Verifying a release

*For persons who download ARINC Data Loader. [Releasing](releasing.md) tells you how the project builds
and signs the release.*

Each GitHub release has the packages and these items:

- `SHA512SUMS` has the SHA-512 of each file in the release but not the signatures and itself.
- A detached PGP signature `<file>.asc` is there for **each** file, `SHA512SUMS` included. The organisation's
  release key makes the signature.
- A GitHub **build-provenance attestation** is there for each file but not the signatures. It says that the
  release workflow of this repository built the file from this commit on GitHub's runners.
- The software bill of materials is `arinc-data-loader-<version>.spdx.json` (SPDX 2.3) and
  `arinc-data-loader-<version>.cdx.json` (CycloneDX 1.6). The release also has the SPDX documents of the Qt
  modules that the software bill of materials refers to.

Each check answers a different question. Use the checks that you can:

| Check | What it shows | What it does not |
| --- | --- | --- |
| SHA-512 | The file that you have is the file that the list names | Who made the list |
| PGP signature | The holder of the release key signed this file | That the build was sound |
| Attestation | GitHub's runner built this file from this repository's workflow at that commit | Anything about the key |

## The release key

| | |
| --- | --- |
| User ID | `Iain Chesworth Labs Releases <iain.chesworth@gmail.com>` |
| Fingerprint | `FD13 CB8C AC83 1664 8CD9  74D0 8149 254C 4189 4DBE` |
| Long key ID | `8149254C41894DBE` |
| Made | 2026-10-22 |
| Expires | 2028-10-21 |

The public key is [`docs/signing-key.asc`](signing-key.asc) in this repository. The same file is in each
release as `arinc-data-loader-release-key.pgp`. The project signed release 0.1.0 with an earlier key, `C6B4 AD93 067E B501 F450  5BCF 3FF3 6825 5329 8A53`. That release lists
`SHA256SUMS`. For that release, use `SHA256SUMS` and `sha256sum` in the steps below. A different workflow made its
attestation, so do not use `--signer-workflow` in step 3. The key is **not** on a keyserver.

Do not trust a key because it came with the download. Compare the fingerprint above with
the fingerprint in [SECURITY.md](../SECURITY.md), which is a separate file. Also compare it with the
repository on GitHub, as you see it.

## 1. Check the signatures

You must have [GnuPG](https://gnupg.org/) (`gpg`). Download the files of the release into one directory. Then run these commands:

```sh
gpg --import arinc-data-loader-release-key.pgp     # or docs/signing-key.asc from the repository
gpg --fingerprint 8149254C41894DBE       # compare with the table above, character by character

gpg --verify SHA512SUMS.asc SHA512SUMS
gpg --verify arinc-data-loader-1.0.0-rc.2-linux-x86_64.tar.gz.asc arinc-data-loader-1.0.0-rc.2-linux-x86_64.tar.gz
```

A good signature says `Good signature from "Iain Chesworth Labs Releases <...>"`. gpg also prints
`WARNING: This key is not certified with a trusted signature!` unless you signed the key. This warning is usual. The fingerprint comparison above is the check.

## 2. Check the checksums

```sh
sha512sum --check --ignore-missing SHA512SUMS     # Linux; --ignore-missing if you fetched only some files
shasum -a 512 --check SHA512SUMS                  # macOS
```

```powershell
# Windows: compare by eye with the line in SHA512SUMS
Get-FileHash -Algorithm SHA512 .\arinc-data-loader-1.0.0-rc.2-windows-x86_64-testsigned.zip
```

A signature on `SHA512SUMS` covers each file that it lists. A good signature on `SHA512SUMS` and a sum
that agrees are equivalent to a signature on the file.

## 3. Check the attestation

Use the [GitHub CLI](https://cli.github.com/) (`gh`). Run `gh auth login` first. Then run:

```sh
gh attestation verify arinc-data-loader-1.0.0-rc.2-linux-x86_64.tar.gz \
    --repo iainchesworthlabs/arinc-data-loader \
    --signer-workflow iainchesworthlabs/icl-common-infra/.github/workflows/release-publish.yml
```

It prints the commit and the workflow run that the file came from. The option `--source-ref refs/tags/v1.0.0-rc.2`
also pins the tag. If you do not have `gh`, find the attestation on the
[attestations page](https://github.com/iainchesworthlabs/arinc-data-loader/attestations) of the release.

The attestation of the SPDX SBOM is a statement about the packages. To verify it, run `gh attestation verify <package> --repo
iainchesworthlabs/arinc-data-loader --predicate-type https://spdx.dev/Document/v2.3`.

## All of it at once

[`tools/release/verify_release.sh`](../tools/release/verify_release.sh) does steps 1 to 3 on a directory of downloaded
files. It must have `gpg`, `sha512sum` and `gh`. If the machine does not have `sha512sum`, do the steps by hand. This
can be the case on macOS, where step 2 uses `shasum`. The release workflow runs the script on its own output before it
drafts the release:

```sh
tools/release/verify_release.sh ./downloaded-release docs/signing-key.asc
```

## What the packages are, and what they are not

- **The packages are not code-signed by a certificate that operating systems trust.** The
  Windows programs and the Windows installer have an Authenticode signature from the organisation's test certificate. The name of the package includes
  `-testsigned`. The name of a build without signing includes `-unsigned`. On macOS, there is no Developer ID signature and no notarisation. The PGP signature above is the
  project's own. The system will show a warning the first time:
  - *Windows* (SmartScreen): the message is "Windows protected your PC". Verify the file first. Then select
    **More info** and then **Run anyway**. Windows trusts the test signature only on a machine that has the
    test CA installed
    ([how](https://github.com/iainchesworthlabs/icl-common-infra/blob/develop/docs/test-signing.md)).
  - *macOS* (Gatekeeper): the bundles have an ad hoc signature, not a signature of an identified developer.
    An Apple-silicon Mac must have an ad hoc signature to run them at all. First verify the disk image.
    Then open the application with a right click and **Open**, or approve it in *System Settings, Privacy
    & Security*. A file that you download with a browser has a quarantine flag. The command
    `xattr -dr com.apple.quarantine adl_app.app` removes the flag from a copy that you verified.
  - *Linux*: the system shows no prompt. The tar.gz unpacks into a directory of its own. The `.deb` and the `.rpm` have no signature in the
    package. `SHA512SUMS` and the `.asc` file are the check.
- **Qt is in the packages as separate shared libraries**, under the LGPL. The
  [notices](../notices/README.md) in `NOTICES.txt` say this. `NOTICES.txt` is in each package, and in each
  program in About, Licences. You can replace the libraries with a different build of the same Qt
  version.
- **Reproducibility.** GitHub's hosted runners make the builds from a pinned toolchain
  ([CI](ci.md), "What CI pins"). The builds are not bit-for-bit reproducible. The attestation tells you
  where a file came from. It does not tell you that you will get the same bytes.

## If a check fails

Do not run the file. A mismatch can be a damaged download, so download the file again and compare. If a file has a bad signature but its sum agrees with `SHA512SUMS`, then `SHA512SUMS` or the signature is not what the project published. In the
two cases, report it privately, as [SECURITY.md](../SECURITY.md) describes. If the project revokes or replaces the release
key itself, it will announce this. The announcement will be in `SECURITY.md` and in the release notes of the first
release that the project signs with the new key.
