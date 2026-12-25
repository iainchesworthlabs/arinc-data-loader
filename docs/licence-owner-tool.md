# The owner's licence tool

*For the owner of the project and for developers. It is not part of what users install.*

`adl_licence_owner` is the program of the owner. The owner uses it to make a signing key, issue a licence file, check
a file and write a revocation list. The owner also uses it to sign the manifest of a companion and to keep the list of
the keys that sign companions. A licence is a signed file that says what a customer bought. It switches off no program
of this repository. The paid tools, which are not in this repository, request a licence that names their feature.
[Licensing](licensing.md) has the third-party inventory. The licence library is in [Architecture](architecture.md).

The tool is the other half of `libs/licence`. That library reads and judges a file, and this tool writes it.

The tool is public, as the library is, because the private key protects a licence and not the code. A program accepts a
file from the tool only if the file has the signature of a key. The public half of that key must be in
`libs/licence/src/trusted_keys.cpp`. The private half of that key is in no repository. A copy of the tool signs with
whatever key you give it, and a program refuses the result.

- The build makes it with the other tools. It is **not installed, packed or exported**, and no install rule names it.
  The release fails if a package holds it ([the package check](#the-package-check)).
- Its files are under `GPL-3.0-or-later OR BSD-2-Clause`, as the files of the library are. It includes nothing of this
  repository but `adl::licence`, and it gets its arguments and files through the standard library.
- It runs on a desktop only (Windows, Linux, macOS), as the library does.

## Building and running it

```sh
cmake --build build/<preset> --target adl_licence_owner
build/<preset>/bin/adl_licence_owner --help
```

The program is `adl_licence_owner` (`adl_licence_owner.exe` on Windows). Each command writes its result to the standard
output. It writes an error to the standard error as `adl_licence_owner: <sentence>`.

## The commands

```text
usage: adl_licence_owner <command> [options]

The owner's tool for ARINC Data Loader licence files. It is built with the tools and is never installed or shipped.

commands:
  inspect <file>   show what a licence file or a revocation list says
  verify <file>    judge a licence file as a program would, or check a revocation list
  issue            sign a licence request into a licence file
  revocations      sign a revocation list request into a revocation list file
  sign-manifest    sign the manifest of a companion into its companion.sig
  sign-keylist     sign a list of companion signing keys into its companion-keys.sig
  check-keylist    check a list of companion signing keys, and its signature
  new-keylist      write an empty list of companion signing keys
  add-key          write a new list that adds a signing key to a list (a rotation)
  revoke-key       write a new list that withdraws a signing key from a time
  keygen           make a key pair for signing

options:
  inspect <file> [--test] [--trust <file>]...
  verify <file> [--test] [--trust <file>]... [--now <time>] [--computer <name>]
                [--latest-seen <time>] [--build-time <time>] [--revocations <file>]
  issue --request <file> --out <file> (--test | --key-id <id> --key-file <file>) [--dry-run]
  revocations --request <file> --out <file> (--test | --key-id <id> --key-file <file>) [--dry-run]
  sign-manifest --manifest <file> --out <file> [--issued-at <time>] [--dry-run]
                (--test | --key-id <id> --key-file <file> --public-key <file>)
  sign-keylist --list <file> --out <file> [--dry-run]
               (--test | --key-id <id> --key-file <file> --public-key <file>)
  check-keylist --list <file> [--signature <file>] [--test] [--trust <file>]...
  new-keylist --out <file> [--issued-at <time>]
  add-key --list <file> --out <file> --public-key <file> [--not-before <time>] [--not-after <time>]
          [--note <text>] [--issued-at <time>]
  revoke-key --list <file> --out <file> --key-id <id> --from <time> [--issued-at <time>]
  keygen --key-id <id> --purpose licence|revocations|companion|companion-root --out <folder> [--seed-file <file>]

--test signs and checks with the throwaway key test-rfc8032-1, which no program accepts. For sign-manifest it is the
throwaway key test-companion, and for sign-keylist and check-keylist it is the throwaway key test-companion-root.
Times are written like 2026-11-13T02:10:00Z. File names and output are UTF-8.
Exit codes: 0 done, 1 could not be done, 2 the command line is wrong.
```

Each output is a list of `Name: value` lines, with one fact on each line, in the order below, so that a script can read
it. The names are part of the interface of the tool.

### inspect

Shows what a file says and how its signature stands, also if the signature is not correct. It exits 0 when it can read
the file, so it is for looking. `verify` is for deciding.

| Line | Value |
| --- | --- |
| `Format` | The envelope format, 1 |
| `Purpose` | `licence`, `revocations`, `companion` or `companion-keys` |
| `Key` | The id of the key that signed it |
| `Test key` | `yes` when the key id starts with `test-`. If not, the line is not there |
| `Signature` | `verifies`, `does not verify: <why>`, or `not checked: no key with this id and purpose is known` |
| `Key trusted by this build` | `yes` or `no`, when the signature verifies. It says if the key is in `trusted_keys.cpp` |

A licence file then has these lines: `Licence` (the licence number), `Product`, `Kind`, `Edition` and `Licensee`. `Contact`
and `Email` follow when the licence has them. Then come `Issued`, `Starts`, `Expires`, `Grace days`, `Seats`, `Features`
and `Computers`. `Seats` is `0 (site licence)` for no seat count. `Computers` is `any` when the licence names none. Last
come `Updates until`, `Replaces` and `Clock reset`, when the licence has them.

A revocation list has `Sequence`, `Issued`, `Licences withdrawn` and `Keys withdrawn`. Each entry has a
`Withdrawn licence` or `Withdrawn key` line.

The `companion-keys.sig` of a companion has `Serial`, `Issued` and `List SHA-512`. These are the payload of the
envelope, which identifies the list of signing keys by the hash of its bytes. `inspect` does not read the list:
[`check-keylist`](#check-keylist) does. The key that signs it has the purpose `companion-root`. `inspect` looks for it
in the root keys of this build. With `--test` it also looks at the test root, and with `--trust` at the public key
files that you name.

A companion's `companion.sig` has `Companion` (the id), `Version`, `Issued` and `Manifest SHA-512`: the payload of
the envelope, which names the manifest by the hash of its bytes. `inspect` does not read the manifest. [`sign-manifest`](#sign-manifest)
does, and `verify` is for licences.

The tool checks against three types of key. The first is the list of this build, which has the six public keys of ADL,
in `libs/licence/src/trusted_keys.cpp` (and, for a list of signing keys, its root keys, `root-a` and `root-b`). The
second is the test key, with `--test`. The third is each public key file that you give with `--trust`.

### verify

Judges a licence file as a program does, with the `evaluate` function of the library, and prints the answer. For a
revocation list, it checks and reads the list. It exits 0 when the licence is in force (`valid`, `expiring` or
`grace`) or the list verifies. If not, it exits 1.

| Option | Meaning |
| --- | --- |
| `--now <time>` | The time to judge at. The default is the clock. |
| `--computer <name>` | The computer's name, for a licence that names computers. The default is none. |
| `--latest-seen <time>` | The latest time the program has seen, for the clock check. |
| `--build-time <time>` | When the program was built, for the clock check. |
| `--revocations <file>` | A signed revocation list (`.adlrev`) that applies. |
| `--test`, `--trust <file>` | The keys, as for `inspect`. |

The output starts with `Purpose`, `Key`, `Test key` and `Signature`. When the signature verified, it also has
`Key trusted by this build`. Then come these lines:

- `State` is `none`, `valid`, `expiring`, `grace`, `expired`, `not_yet_valid`, `clock_suspect` or `invalid`.
- `Reason` is `ok`, `expired`, `not_yet_valid`, `clock_suspect`, `malformed`, `newer_version`, `bad_signature`, `revoked`,
  `wrong_computer` or `wrong_product`.
- `Why` is a clause. It is there when the reason is not `ok`.
- `Days left` is there while the licence is in force.
- `Edition` is `community` when the licence is not in force.

The lines of the licence itself follow.

### issue

```sh
adl_licence_owner issue --request requests/ADL-2026-000123.json --out issued/ADL-2026-000123.adllic \
    --key-id lic-2026-a --key-file <the private key file>
```

The **request** is the payload of the licence, in the form that the library reads (`adl::licence::parse_payload`). It is
a JSON object with these fields. The owner writes the request file. The tool does not make one up.

| Field | Meaning |
| --- | --- |
| `product` | `adl`. With `--test`, all product tokens are permitted, so that a test can make a licence for a different product. |
| `licence_id` | `ADL-<year>-<six digits>`, for example `ADL-2026-000123`. Six digits that start with 9 (900000 to 999999) are for test licences. The tool refuses them without `--test`. |
| `kind` | `trial`, `annual` or `enterprise` |
| `edition` | `pro` or `enterprise` |
| `licensee` | An object: `name`, and optionally `contact` and `email`. This is personal data. The tool writes it into the licence and nowhere else |
| `issued_at`, `starts_at`, `expires_at` | Times, `2026-11-13T02:10:00Z` |
| `grace_days` | Days of grace after the end, 0 to 366 |
| `seats` | 0 for a site licence, or the number of seats |
| `features` | Names, such as `support` and `data_packs`. A name that ends in `.*` covers everything below it |
| `machines` | Computer names. A trailing `*` agrees with a prefix. An empty list means all computers |
| `updates_until`, `replaces`, `clock_reset` | Optional. They are the version window, the licence that this one renews, and a token that resets the stored clock one time |
| `critical` | `[]`. If a name in it is not known to this version, the library refuses the file as made for a newer version |

`issue` reads the request with the library and writes the payload with `write_payload`. So the tool signs the form
that the library itself writes, and it refuses a request that the library cannot read back. Then it signs the payload and writes the file.

Next the tool **reads the file back through the library**. It checks the envelope, the signature against the public half
of the key that signed it, and that the payload is the same. If a check fails, the tool removes the file and the exit
code is 1. The tool does not overwrite a file that is there.

`--dry-run` checks the request and prints what the licence will say. It signs nothing, writes nothing and uses no
key. A run that signs a licence prints `Wrote`, `Bytes`, `Key`, `Test key`, `Signature` and
`Key trusted by this build`, and then the lines of the licence.

### revocations

This command works like `issue`, but for a revocation list. The request is the payload of a list. It has these fields:
`sequence` (1 or more), `issued_at`, `licences` (the numbers that it withdraws), `keys` and `critical`. A program keeps the
list with the highest sequence number.

Each entry of `keys` is an object with a `key_id` and an optional `from`. A program refuses a file that is signed at or
after that time. The tool writes the file with the extension `.adlrev`.

### sign-manifest

```sh
adl_licence_owner sign-manifest --manifest companion.json --out companion.sig \
    --key-id comp-2026-a --key-file <the private key file> --public-key <the public key file>
```

A companion is a folder of the Pro programs with two files that describe it. `companion.json` is the manifest. It lists
each file of the folder with its size and SHA-512. `companion.sig` is a signed file of the purpose `companion`. Its
payload names the manifest by the SHA-512 of the bytes of `companion.json`, and says its `id` and `version`. A
window checks the two before it starts a program of the folder. The format is in
`libs/licence/include/adl/licence/companion.hpp`, and the plan is `docs/plan/companion-seam.md`, section 5. The owner's
private repository writes `companion.json`. This command signs it.

The tool reads the manifest with the library's own reader (`adl::licence::companion::parse_manifest`) and refuses one that
a window would refuse, with the reason of the window: `manifest_invalid` or `needs_newer_window`, and what was compared.
Nothing is signed and nothing is written then. It does not look at the files of the folder. A window does that, and says
`files_differ`.

| Option | Meaning |
| --- | --- |
| `--manifest <file>` | The manifest, 64 KiB at most |
| `--out <file>` | The signed file. The tool does not overwrite a file that is there |
| `--key-id <id>`, `--key-file <file>` | The key that signs, as `issue` gets them |
| `--public-key <file>` | The `.adlownerpub` file that `keygen` wrote for that key. It says what the key is for |
| `--issued-at <time>` | The time written into the payload. The default is the clock. A window checks it against the dates of the key |
| `--test` | Signs with the throwaway key `test-companion` and accepts no other key option |
| `--dry-run` | Reads the manifest and prints what the file would say. It signs nothing, writes nothing and uses no key |

**A key for a different purpose is refused.** The private key file holds 32 bytes and nothing else, so it cannot say what
it is for. The public key file does. The tool reads it first. It refuses a key that does not have the purpose `companion`, and
it does so before it opens the private key file. It also refuses a public key file with a different key id. It refuses
a public half that is not that of the private key file. A key that signs licences does not sign manifests, and a key
that signs manifests does not sign licences. The signed data includes the purpose, and a program looks for a key with
that purpose.

As for `issue`, the tool reads the file back through the library. It checks the envelope, the signature against the
public half of the key and the payload. Then it checks the manifest and the file together as a window does. It does so
with this key as the only key of the purpose `companion`, and with the system that the manifest names. If a check fails,
the tool removes the file and the exit code is 1.

The output is `Wrote`, `Bytes`, `Key`, `Test key`, `Signature` and `Key trusted by this build`, as for `issue`. Then come
the lines of the manifest: `Companion`, `Name`, `Version`, `System`, `Seam`, `Tools`, `Files` (how many), `Issued` and
`Manifest SHA-512`. `Key trusted by this build` is `no` until the owner has put the public half of the key in
`libs/licence/src/trusted_keys.cpp`.

### sign-keylist

```sh
adl_licence_owner sign-keylist --list companion-keys.json --out companion-keys.sig \
    --key-id root-a --key-file <the private key file> --public-key <the public key file>
```

A window does not have the keys that sign companions built in. It has the public keys of the purpose `companion-root`, and
finds the signing keys in a list that one of them signed ([the list](#the-list-of-signing-keys)). This command signs the list.
`companion-keys.sig` is a signed file of the purpose `companion-keys`. Its payload names the list by the SHA-512 of the bytes of `companion-keys.json`, and repeats its `serial` and `issued_at`. The format is in
`libs/licence/include/adl/licence/companion_keys.hpp`, and the plan is `docs/plan/companion-seam.md`, section 5.6.

The tool reads the list with the library's own reader (`adl::licence::companion_keys::parse_key_list`) and refuses one that a
window would refuse, with the reason of the window: `list_invalid` or `needs_newer_window`, and what was compared. Nothing
is signed and nothing is written then.

| Option | Meaning |
| --- | --- |
| `--list <file>` | The list, 64 KiB at most |
| `--out <file>` | The signed file. The tool does not overwrite a file that is there |
| `--key-id <id>`, `--key-file <file>` | The key that signs, as `sign-manifest` gets them |
| `--public-key <file>` | The `.adlownerpub` file that `keygen` wrote for that key. It says what the key is for |
| `--test` | Signs with the throwaway key `test-companion-root` and accepts no other key option |
| `--dry-run` | Reads the list and prints what the file would say. It signs nothing, writes nothing and uses no key |

**A key that is not for `companion-root` is refused.** The tool reads the public key file first. If the key does not have the purpose `companion-root`, it refuses the key before it opens the private key file. A key that signs manifests (`companion`)
does not sign the list, and a key that signs the list does not sign manifests. The signed data includes the purpose,
and a window looks for a key with that purpose. A public key file of a different id or of a different key is refused
as for `sign-manifest`.

As for `sign-manifest`, the tool reads the file again through the library. It checks the envelope, the payload, and
the signature against the public half of the key. Then it checks the list and the signature together as a window does,
with this key as the only root key. If a check fails, the tool removes the file and the exit code is 1. A list that a
real root key signs cannot name a key with an id that starts with `test-`, and the read-back says so.

The output is `Wrote`, `Bytes`, `Key`, `Test key`, `Signature` and `Key trusted by this build`, as for `issue`. Then come the lines
of the list (`Serial`, `Issued`, `Signing keys` and a block for each key) and `Serial`, `Issued` and `List SHA-512` of the payload.
`Key trusted by this build` is `no` until the owner has put the public half of the key in `builtin_root_keys()` in
`libs/licence/src/trusted_keys.cpp`.

### check-keylist

```sh
adl_licence_owner check-keylist --list companion-keys.json
adl_licence_owner check-keylist --list companion-keys.json --signature companion-keys.sig --trust root-a.adlownerpub
```

Reads a list as a window does and prints what it says, so that a list written by hand can be held to the rules. With
`--signature`, it also checks the signature file as a window does. It uses the root keys of this build, the test root
(`--test`) and each public key file of `--trust`. Each of those files must have the purpose `companion-root`. The
signature must have one of them: with none, there is nothing to check it against. It exits 0 when the list reads and,
if a signature was given, the signature holds. A signature that does not hold prints
`Signature: does not verify: <the reason of a window>: <what was compared>` and exits 1.

The output is `List`, then the lines of the list: `Serial`, `Issued`, `Signing keys` and, for each key, `Signing key` with
`Public key`, `Not before`, `Not after`, `Withdrawn from` and `Note` on lines of their own below it. With a signature there is
`Signature file`, `Key`, `Test key`, `Signature`, `Key trusted by this build` and `List SHA-512`.

### new-keylist, add-key and revoke-key

```sh
adl_licence_owner new-keylist --out list-1.json
adl_licence_owner add-key --list list-1.json --out list-2.json --public-key comp-2026-a.adlownerpub --note "signs the Pro package"
adl_licence_owner revoke-key --list list-2.json --out list-3.json --key-id comp-2026-a --from 2027-03-01T00:00:00Z
```

These three write a list, and a new list from an old one, with the library's own writer. A list is plain JSON that you
can also write by hand: `check-keylist` is what holds it to what a window reads. Each command writes a new file and
does not overwrite a file. Before the command tells you that it is complete, it reads the file again as a window does.

- `new-keylist` writes a list of serial 1 with no key. `--issued-at` is the time written in it, and the clock's time when it is not
  given.
- `add-key` copies the list, adds the key of a `.adlownerpub` file (which must be for the purpose `companion`) and
  increases the serial by one. The id of the public key file is the id of the key, and it must not be in the list.
  `--not-before`, `--not-after` and `--note` are optional. `--issued-at` is the time written in the new list. This is a
  **rotation**.
- `revoke-key` copies the list, gives the key `--key-id` the time `--from` as `revoked_from`, and increases the serial by
  one. What the key signed before that time stays good. This is a **withdrawal**. The command does not remove a key
  from a list. If a key is not in the list, a window does not know it, and treats it as a key from a newer list.

The serial of the next list is one more than the serial of the old list. A window uses the highest serial that it
knows. Thus, if you make two lists from one old list, do not publish the two. The serial has an end, 1,000,000,000.

### keygen

```sh
adl_licence_owner keygen --key-id lic-2026-a --purpose licence --out <a folder on the drive that will keep the key>
adl_licence_owner keygen --key-id lic-2026-a --purpose licence --out <the same folder> --seed-file <32 bytes you made>
```

This command makes a key pair for one purpose, `licence`, `revocations`, `companion` or `companion-root`, and writes two
files into the folder. The folder must be there. It must not be in a git work tree (a folder above it holds
`.git`). Someone can commit a key made there by mistake. A key id is lower-case letters, digits and hyphens. A key id
that starts with `test-` is for `--test` only.

| File | What it holds | What to do with it |
| --- | --- | --- |
| `<key id>.adlownerkey` | The private key: 43 characters of base64url and a line end. Where the system has file permissions, only the owner can read the file. This is so from before the tool writes the key. | Keep it **offline**, with two encrypted copies on separate media. Do not put it in a repository, an email or a chat. A person who has it can make licences that programs accept. The tool does not print it and does not log it. |
| `<key id>.adlownerpub` | The public key: one line of JSON, `{"key_id":"lic-2026-a","purpose":"licence","public_key":"<43 characters>"}`. It is not secret. | Keep it with the licence records. `--trust` reads it. Add its key to `libs/licence/src/trusted_keys.cpp` and build a release. The programs of that release then accept the licences that the key signs. |

The extensions are not `.adlkey` and `.adlpub`. The Pro tool that writes the own site keys of a customer uses those
extensions, in a different format. Two formats with one extension cause mistakes, and one of them is the licence
key of the owner.

Make a standby key at the same time, with a different id. Put its public half in the same list. If the signing key
leaks, a newer release can withdraw it, and the programs trust the standby. A key that signs licences does not sign
revocation lists. Make one key for each purpose. The same is true for `companion`, the key that signs the manifests of
the Pro programs. It is also true for `companion-root`, the key that signs the list of those keys ([the
list](#the-list-of-signing-keys)). A leak of one key does not touch the others.

#### Where the 32 bytes of a key come from

A key is 32 bytes (an Ed25519 seed, RFC 8032). There are two procedures to give `keygen` these bytes.

**Without `--seed-file`** the tool draws the bytes from `std::random_device`. The rules of this repository do not let the
tool make an operating system call of its own. The source of the bytes is different for the standard library that built the
tool. The table is from the library sources, read on 2026-11-20. These are the sources: Microsoft's STL
`stl/src/xrngdev.cpp` and the documentation of `rand_s`, GCC 14's `libstdc++-v3/src/c++11/random.cc`, and LLVM's
`libcxx/src/random.cpp` and `libcxx/include/__config`:

| Built with | `std::random_device` draws from | If it cannot |
| --- | --- | --- |
| MSVC (Windows) | `rand_s` of the C runtime, which "uses the operating system to generate cryptographically secure random numbers" (it depends on `RtlGenRandom`) | It throws `std::out_of_range`. |
| libstdc++ (GCC, and Clang with libstdc++, on Linux) | The first of these that works. First comes the `RDSEED` instruction of the processor, on an Intel or AMD processor that has it (with `RDRAND` to give the bytes that `RDSEED` does not give). Then come `RDRAND`, the `getentropy` call of the kernel, and `/dev/urandom`. | It throws `std::system_error` or `std::runtime_error` ("device not available"). |
| libc++ (AppleClang on macOS) | `arc4random()`, the generator of the system on Apple platforms. The file name `/dev/urandom` in the library source is only a token there | It has no failure of its own to report. |

None of the three falls back to a fixed sequence. A failure is an exception, and `keygen` turns the exception into "this
computer gives no random numbers: no key was made". A libstdc++ for a target with none of those sources does use a fixed
generator, with seed 5489. The Linux and macOS systems that build this repository are not that type of target. Each has
`getentropy`, `/dev/urandom` or `arc4random`.

The tool also refuses a result that is all zeros or is the test key, because this means that the source does not work.
The tool does not ask `entropy()`. libc++ answers 0 for some sources that are good, so the answer does not have the same meaning
in all the libraries.

**With `--seed-file <file>`** the key is only the 32 bytes of that file, made with a generator that the owner selected.
The tool reads the file one time, does not print its content and does not change the file. The tool refuses a file of a
different size (a key written as text, for example). It also refuses 32 bytes that are all zero or are the test key. The
private key file holds the same key. Keep the seed file as carefully as that file, or destroy it.

**For the real keys, use `--seed-file`**. Use bytes that the owner drew on the offline computer that will keep the key. Draw them
from the generator of the operating system or from a hardware generator:

```sh
head -c 32 /dev/urandom > seed.bin                  # Linux and macOS
openssl rand -out seed.bin 32                       # anywhere with OpenSSL
```

```powershell
$seed = [byte[]]::new(32)
[System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($seed)     # Windows PowerShell and PowerShell 7
[IO.File]::WriteAllBytes('seed.bin', $seed)
```

There are three reasons. The owner names the source and can check it. The method is the same on each system. No
selection of standard library stands between the generator and the key. On Linux with an Intel or AMD processor, the
library of GCC asks the instructions of the processor before it asks the kernel.

The default is sound where the three rows of the table above hold, and this is why it is there. The tests of the tool
use it.

## Making the owner's keys

The owner did this on 2026-11-21, and `builtin_keys()` holds the four public keys. The steps stay here for a new set of
keys.

`builtin_keys()` also holds two keys for the shop, `adl-shop-2026-a` and its standby `adl-shop-2026-b`. They sign licences
only. This tool did not make them: they are in AWS KMS, in the region `ap-southeast-2`, with the same names as aliases.
KMS does not give out a private key. Do not delete these keys after a release contains their public halves.

Do this one time for a set of keys, as the owner, on the offline computer that will keep them. The licence key signs
licence files, and the revocation key signs revocation lists ([a key signs one purpose only](#keygen)). Each has a
standby, made, so that you can answer a leak of one key at the same time. That is four keys: `lic-2026-a`,
`lic-2026-b`, `rev-2026-a` and `rev-2026-b`.

**1. Build the tool** in a checkout of the repository, on the computer that will keep the keys. Or build it anywhere
and contain the program. The tool is a program of the build tree and is not installed:

```powershell
cmake --preset windows-msvc-release -DADL_BUILD_APP=OFF -DADL_BUILD_TESTS=OFF
cmake --build --preset windows-msvc-release --target adl_licence_owner
```

The two options do not include Qt and the tests (Catch2). These are the only parts of the repository that use a
package. The tool must have none, and vcpkg installs nothing for it. The configure command continues to find a vcpkg
checkout, as each configure of the repository does ([Building](building.md#clone) says how).

The program is `build\windows-msvc-release\bin\adl_licence_owner.exe`. On Linux and macOS, use the preset `linux-release` or
`macos-release`. The program is then `build/<preset>/bin/adl_licence_owner`.

**2. Select the folder that will keep the keys**, on the encrypted drive, not in a git work tree. No folder above it
holds a `.git`, so it is not a checkout of a repository. `keygen` refuses a folder in a work tree and
says so. Make the folder first, because `keygen` does not:

```powershell
$keys = 'F:\adl-keys'          # the drive that will keep the keys; change it to yours
New-Item -ItemType Directory -Path $keys
$tool = '.\build\windows-msvc-release\bin\adl_licence_owner.exe'
```

**3. Make the licence key**, from a seed file of 32 bytes that the generator of the system makes at this time
([why a seed file](#where-the-32-bytes-of-a-key-come-from)):

```powershell
$seed = [byte[]]::new(32)
[System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($seed)
[IO.File]::WriteAllBytes("$keys\lic-2026-a.seed", $seed)
& $tool keygen --key-id lic-2026-a --purpose licence --out $keys --seed-file "$keys\lic-2026-a.seed"
```

**4. Make the revocation key** in the same way, with its own seed, its own id and its own purpose:

```powershell
$seed = [byte[]]::new(32)
[System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($seed)
[IO.File]::WriteAllBytes("$keys\rev-2026-a.seed", $seed)
& $tool keygen --key-id rev-2026-a --purpose revocations --out $keys --seed-file "$keys\rev-2026-a.seed"
```

**5. Make the two standbys** with the same two commands, with the ids `lic-2026-b` and `rev-2026-b` (and the seed files
`lic-2026-b.seed` and `rev-2026-b.seed`).

On Linux and macOS, each of steps 3 to 5 is the same. Set `keys=/media/adl-keys` (a folder that is not in a work tree) and
`tool=build/linux-release/bin/adl_licence_owner`:

```sh
head -c 32 /dev/urandom > "$keys/lic-2026-a.seed"
"$tool" keygen --key-id lic-2026-a --purpose licence --out "$keys" --seed-file "$keys/lic-2026-a.seed"
head -c 32 /dev/urandom > "$keys/rev-2026-a.seed"
"$tool" keygen --key-id rev-2026-a --purpose revocations --out "$keys" --seed-file "$keys/rev-2026-a.seed"
```

Each `keygen` prints these lines:

- `Private key:` and `Public key file:`, the two files that it wrote.
- `Key:` and `Purpose:`.
- `Key source:`, the seed file, read and not changed.
- `Public key:`, 43 characters of base64url.
- `Public key (hex):`, 64 characters.

It does not print the private key. It reads the two files back before it says anything. If it cannot, it removes them
and exits 1. At this time, the folder holds, for each key, a `.adlownerkey`, an `.adlownerpub` and the `.seed` that made it.

**6. Destroy the seed files.** They are the keys again, because the `.adlownerkey` holds the same 32 bytes. Or keep them
as carefully as the `.adlownerkey` files:

```powershell
Remove-Item "$keys\*.seed"
```

**7. Keep the private halves.** Copy the four `*.adlownerkey` files onto **two encrypted copies on separate media** and
keep the media apart. Do not put one in a repository, an email or a chat. The package check of the release fails a
package that holds a file with that name. The four `*.adlownerpub` files are not secret. Keep them with the licence
records.

**8. Give the public halves to the programs.** Add one entry for each of the four keys to `builtin_keys()` in
`libs/licence/src/trusted_keys.cpp`. Each entry has the key id (`lic-2026-a`), the purpose (`licence` or `revocations`)
and the 32 bytes of the public key. Get the bytes from the `Public key (hex)` line (two characters to a byte) or from the
`.adlownerpub` file. Add the entries in a pull request, and release.

A program of that release accepts a licence signed with `lic-2026-a` and a revocation list signed with `rev-2026-a`. A
program of an earlier release does not know these keys and does not accept their files.

**9. Check it** with the first licence that you issue ([`issue`](#issue) has the request). Sign it with the private key of
`lic-2026-a`, and run `verify` with its public key file:

```powershell
& $tool issue --request .\request.json --out .\licence.adllic --key-id lic-2026-a --key-file "$keys\lic-2026-a.adlownerkey"
& $tool verify .\licence.adllic --trust "$keys\lic-2026-a.adlownerpub"
```

`Signature: verifies` says that the key of that public file signed the file. `Key trusted by this build: yes` says that
the source of the tool holds that key in `builtin_keys()`, as a program of that release does. A tool built before step 8
says `no`. Without `--trust`, that tool says `State: invalid` and `Reason: newer_version`. The library reads a key that
it does not know as a key of a newer release. A program built before step 8 says the same of the file.

## The list of signing keys

The keys that sign the manifests of the Pro programs are not in `builtin_keys()` and will not be. A release holds
two things that the owner makes. The first is the public keys of the purpose `companion-root`, which are in
`builtin_root_keys()`. The second is a list, not in the code, that names the keys of the purpose `companion`. A
window uses the list with the highest serial that a root key signed. To add, withdraw or replace a signing key, the
owner makes a new list. A new release of the programs is not necessary for it. Only a root key that leaks, or a move to the
reserve root, must have one. The plan page is `docs/plan/companion-seam.md`, section 5.6.

| What | Purpose | Where it is | How it changes |
| --- | --- | --- | --- |
| The root keys, `root-a` to sign with and `root-b` in reserve | `companion-root` | The public halves in `libs/licence/src/trusted_keys.cpp`, in `builtin_root_keys()`. The private halves are the owner's alone | A release |
| The signing keys, one in use and one in reserve | `companion` | In the list, `companion-keys.json`. The private halves are the owner's alone | A new list |
| The list and its signature | `companion-keys` | `companion-keys.json` and `companion-keys.sig`, in the Pro package (listed by its manifest) and in the user's data folder | A new list, with a higher serial |

### Making the keys, once

On the offline computer that keeps the other keys, as [the steps above](#making-the-owners-keys) say, with `--seed-file`:

```sh
"$tool" keygen --key-id root-a --purpose companion-root --out "$keys" --seed-file "$keys/root-a.seed"
"$tool" keygen --key-id root-b --purpose companion-root --out "$keys" --seed-file "$keys/root-b.seed"
"$tool" keygen --key-id comp-2026-a --purpose companion --out "$keys" --seed-file "$keys/comp-2026-a.seed"
"$tool" keygen --key-id comp-2026-b --purpose companion --out "$keys" --seed-file "$keys/comp-2026-b.seed"
```

The public halves of the two root keys go into `builtin_root_keys()`, in a pull request, in the form that the comment there shows. The release 1.0.0-rc.1 holds `root-a` and `root-b`.
The two signing keys are not compiled in: they go into the first list. Destroy the seed files, and keep the private halves as the
others are kept.

### Writing and signing a list

```sh
"$tool" new-keylist --out list-1.json
"$tool" add-key --list list-1.json --out list-2.json --public-key "$keys/comp-2026-a.adlownerpub" --note "signs the Pro package"
"$tool" add-key --list list-2.json --out list-3.json --public-key "$keys/comp-2026-b.adlownerpub" --note "in reserve"
"$tool" check-keylist --list list-3.json
cp list-3.json companion-keys.json
"$tool" sign-keylist --list companion-keys.json --out companion-keys.sig \
    --key-id root-a --key-file "$keys/root-a.adlownerkey" --public-key "$keys/root-a.adlownerpub"
"$tool" check-keylist --list companion-keys.json --signature companion-keys.sig --trust "$keys/root-a.adlownerpub"
```

The last command says `Signature: verifies`. After the public half of `root-a` is in `builtin_root_keys()`,
`Key trusted by this build` says `yes`. The Pro package contains `companion-keys.json` and `companion-keys.sig`, and the
manifest of the package lists them like its other files. The private repository's package step copies the two files into
the package and lists them, and the package is then signed:

```sh
"$tool" sign-manifest --manifest <the package>/companion.json --out <the package>/companion.sig \
    --key-id comp-2026-a --key-file "$keys/comp-2026-a.adlownerkey" --public-key "$keys/comp-2026-a.adlownerpub"
```

### Rotating a key, and withdrawing one

A **rotation** is a new list that adds a key, with a higher serial. Make the key (`keygen --purpose companion`), add
it, check the list, sign it and send out the two files. A window with the old list finds the new list in a package or
in its user's data folder. Then it uses the new list and accepts a manifest that the new key signed. A package that
the new key signed contains the new list. Thus it works in a window that does not know the new key.

```sh
"$tool" keygen --key-id comp-2027-a --purpose companion --out "$keys" --seed-file "$keys/comp-2027-a.seed"
"$tool" add-key --list companion-keys.json --out list-4.json --public-key "$keys/comp-2027-a.adlownerpub"
```

A **withdrawal** is a new list with `revoked_from` on a key. A window refuses a manifest that the key signed at or
after that time (`key_withdrawn`), and what it signed before stays good. To withdraw a key that leaked, give the time
of the first manifest that you do not trust. To withdraw the key from all manifests, give a time at or before its
`not_before`. You can also give the earliest time that the file accepts, `2000-01-01T00:00:00Z`.

```sh
"$tool" revoke-key --list list-4.json --out list-5.json --key-id comp-2026-a --from 2027-03-01T00:00:00Z
```

Sign each new list with `sign-keylist`, and publish the pair of files with the others. If a window has an older list,
a user or an administrator puts the newer list in the user's data folder. A window ignores a list with a serial lower
than one that it used. Thus an old copy cannot get a list that you withdrew. A window does not fetch a list or looks
for one on a network.

### A root key

A release is necessary only for a change of the root key. This occurs when a root key leaks, or when you move to `root-b`.
The release gives `root-a` a `revoked_from` in `builtin_root_keys()`, and `root-b` signs a new list. Set
`revoked_from` to a time that is equal to or before the time of the first list that you do not trust. A window of an earlier release
continues to trust `root-a` until the user replaces it. For this reason, `root-b` is in the list of root keys from the
start. A leaked root key can sign a list with all possible keys, so it is the most important key to keep safely.

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | The command did its work. For `verify`, the licence is in force or the list verifies. |
| 1 | The command could not be done. A file cannot be read or written. Or the tool refuses a request or a key. Or the signature does not verify. Or the licence is not in force. Or the tool cannot read back the file that it wrote. Nothing is left behind that is not a good file. |
| 2 | The command line is incorrect. There is no command, or the command is unknown. Or the command does not accept an option that is given. Or a value is missing, or an option is given two times. Or a time or a key id is in a form that the tool does not read. |

## What it says

Each sentence of the tool is here. `%1` and `%2` stand for what the command fills in: a file name, a reason or a
licence number. `tools/ci/check_messages.py` compares this page with `tools/licence/src/messages.hpp`. A sentence that
someone adds to the code fails the check until this page describes it.

**All commands**

| Sentence | When |
| --- | --- |
| `NOTE: --test uses the throwaway key test-rfc8032-1 of RFC 8032. No ARINC Data Loader program accepts what it signs.` | The first line of the output of each command given `--test`, but not `sign-manifest`. The private half of the key is the one that RFC 8032 prints, so it gives no protection. `signed_file::product_trust_list` does not return it. |
| `NOTE: --test uses the throwaway key test-companion of RFC 8032. No ARINC Data Loader program accepts what it signs.` | The first line of the output of `sign-manifest --test`. The key is the one of test vector 2 of RFC 8032, and `signed_file::product_trust_list` also does not return it. |
| `NOTE: --test uses the throwaway key test-companion-root of RFC 8032. No ARINC Data Loader program accepts what it signs.` | The first line of the output of `sign-keylist --test` and `check-keylist --test`. The key is the one of test vector 3 of RFC 8032, and `signed_file::product_root_keys` does not return it. |
| `Run adl_licence_owner --help for the commands.` | After a usage error |
| `give a command` | No command was given |
| `unknown command %1` | The first word is not one of the eleven |
| `unknown option %1 for %2` | An option the command does not accept |
| `%1 needs a value` | An option that accepts a value was last |
| `%1 was given twice` | An option that you can give one time was given two times |
| `%1 needs %2` | A necessary option is missing |
| `%1 needs one file` | `inspect` or `verify` was given no file, or two |
| `%1 takes no file name` | A word that is not an option, for a command that accepts none |
| `--test cannot be used with --key-id or --key-file` | The two procedures to name a key |
| `%1 needs --test, or --key-id and --key-file` | No key was named |
| `%1 is not a time like 2026-11-13T02:10:00Z` | A time option that is not one |
| `%1 is not a key id: use lower-case letters, digits and hyphens, 64 characters at most` | A key id in a different form |
| `%1 is not a purpose: use licence, revocations, companion or companion-root` | `keygen --purpose` |
| `an argument is not text that can be used as a file name` | Windows only: an argument has half of a surrogate pair in it, which is not text |
| `unexpected failure: %1` | The standard library threw an exception (for example, memory ran out). The code does not handle other exceptions. |

**Reading and writing files**

| Sentence | When |
| --- | --- |
| `cannot read %1: %2` | A file could not be read. `%2` is one of the reasons below, or a reason of the library: the file is damaged or is not a signed file |
| `cannot write %1: %2` | A file could not be written |
| `it does not exist` | A reason |
| `it is not a file` | A reason |
| `it could not be read` | A reason |
| `it is larger than %1 bytes` | A reason: 64 KiB for a licence file, a request or a list |
| `it exists already, and the tool never writes over a file` | A reason: the output or a key file is there |
| `it could not be written` | A reason |

**inspect and verify**

| Sentence | When |
| --- | --- |
| `verifies` | The value of `Signature` |
| `not checked: no key with this id and purpose is known` | The value of `Signature`: no key was given or built in for it |
| `does not verify: %1` | The value of `Signature`. `%1` says why (the signature, the purpose, the window of the key) |
| `not readable: %1` | The value of `Payload`: the signature was looked at, and the payload is not one this version reads |
| `this tool does not know what a file for the purpose %1 holds` | A signed file that is not a licence or a revocation list |
| `the revocation list %1 is refused: %2` | `verify --revocations` was given a list that does not verify |
| `the public key file %1 is refused: %2` | `--trust` was given a file that is not one |
| `it is not a public key file as keygen writes it (one line with key_id, purpose and public_key)` | A reason for the sentence above |

**issue and revocations**

| Sentence | When |
| --- | --- |
| `the request %1 is refused: %2` | The request cannot be signed. `%2` is one of the reasons below |
| `the library does not read it as a request (%1)` | The library's reason: the file is damaged, a field is missing, a date is not one, a name in `critical` is not known |
| `the product is %1, and a licence from this tool is for adl` | Without `--test`, a product other than `adl` |
| `the licence number %1 is not of the form ADL-2026-000123` | A number in a different form |
| `the licence number %1 is in the range 900000 to 999999, which is kept for test licences` | Without `--test` |
| `the sequence number is 0, which is the empty list every release carries: use 1 or more` | A revocation list |
| `the request could not be written as a signed file: %1` | The library refused to write the payload |
| `the key id %1 begins with test-, which is only for --test` | A key named `test-...` |
| `the key file %1 is refused: %2` | The key file could not be read, or is not a key |
| `it does not hold a key as keygen writes it` | A reason for the sentence above. The tool does not show the content of the file |
| `Dry run: nothing was signed and nothing was written.` | The last line of `--dry-run` |
| `Wrote: %1` | The file was written and read back |
| `the file written to %1 was removed, because reading it back failed: %2` | The check after signing failed |
| `it does not say what the request says` | A reason for the sentence above |

**sign-manifest**

| Sentence | When |
| --- | --- |
| `--test cannot be used with --key-id, --key-file or --public-key` | A usage error |
| `%1 needs --test, or --key-id, --key-file and --public-key (the file that keygen wrote for the key, which says what the key is for)` | No key was named, or the public key file is missing |
| `the manifest %1 is refused: %2` | The manifest cannot be signed. `%2` is the reason of a window (`manifest_invalid`, `needs_newer_window`) and what was compared |
| `the key %1 is for the purpose %2, and a manifest is signed only with a key for the purpose companion` | The public key file says a different purpose. The private key file was not read |
| `the public key file %1 is for the key %2, and the key file is for %3` | The key ids are different |
| `the public key file %1 does not hold the public half of the key file` | The two files are not one key |
| `a window would not accept it (%1)` | A reason for `the file written to %1 was removed, because reading it back failed: %2`. The file was written, and the check that a window makes of it, with this key alone, failed |

**The list of signing keys: sign-keylist, check-keylist, new-keylist, add-key and revoke-key**

| Sentence | When |
| --- | --- |
| `the key %1 is for the purpose %2, and a list of signing keys is signed only with a key for the purpose companion-root` | `sign-keylist`: the public key file says a different purpose. The private key file was not read |
| `the list %1 is refused: %2` | The list cannot be read or written. `%2` is the reason of a window (`list_invalid`, `needs_newer_window`) and what was compared |
| `the key %1 is for the purpose %2, and a list holds keys for the purpose companion only` | `add-key`: the public key file is for a root key, a licence key or a revocation key |
| `the key %1 is in the list already: withdraw it with revoke-key, or give the new key another id` | `add-key` |
| `the key %1 is not in the list` | `revoke-key` |
| `the list holds %1 keys already, which is the most a window reads` | `add-key`: a list holds 16 keys |
| `the serial is %1, the highest there is: no list can follow it` | `add-key` and `revoke-key`: the serial of the old list is 1,000,000,000 |
| `revoke-key needs --from, the time from which the key is withdrawn` | A usage error |
| `check-keylist --signature needs --test or --trust <public key file of a companion-root key>` | A usage error: there is nothing to check the signature against |
| `List: %1` | A line of the output of `check-keylist` |
| `Signature file: %1` | A line of the output of `check-keylist --signature` |
| `not checked: no signature file was given` | The value of `Signature` of `check-keylist` with no `--signature` |

**keygen**

| Sentence | When |
| --- | --- |
| `the folder %1 does not exist: make it first, on the drive that will keep the key` | |
| `the folder %1 is inside a git repository: a key made there could be committed by mistake. Choose a folder that no repository holds` | |
| `this computer gives no random numbers: no key was made` | |
| `the random numbers were not usable: no key was made` | The 32 bytes were all zero or were the test key |
| `the seed file %1 is refused: %2` | `--seed-file` named a file that could not be read, or that holds the incorrect thing |
| `it is not exactly 32 bytes: the key is those 32 bytes and nothing else, as a generator of your own makes them` | A reason for the sentence above |
| `the 32 bytes are all zero or are the test key, which no real key may be: no key was made` | A reason for the sentence above |
| `Key source: the system's random numbers (std::random_device)` | A line of the output, when there is no `--seed-file` |
| `Key source: the seed file %1, which was read and not changed` | A line of the output, with `--seed-file` |
| `The seed file is the same key as the private key file. Keep it as carefully, or destroy it.` | Said after it |
| `the key files were removed, because %1` | A file could not be written or read back |
| `the key file written could not be read back` | A reason for the sentence above |
| `Private key: %1` | Where the private half is |
| `It is not shown here and is never logged. Keep it offline, with two encrypted copies on separate media.` | Said after it |
| `Never put it in a repository, an email or a chat. Whoever holds it can make licences that programs accept.` | Said after it |
| `Public key file: %1` | Where the public half is |
| `It is not secret. Keep it with the licence records.` | Said after it |
| `To make programs accept licences signed with this key, add its public half to builtin_keys() in` | The three lines that follow the key's `Key`, `Purpose`, `Public key` and `Public key (hex)` lines |
| `libs/licence/src/trusted_keys.cpp, with this key id, this purpose and the public key above, and build a release.` | |
| `To make programs accept lists of signing keys signed with this key, add its public half to builtin_root_keys() in` | The first line of the same advice for a key of the purpose `companion-root` |
| `libs/licence/src/trusted_keys.cpp, with this key id, this purpose and the public key above, and build a release.` | The second line of the same |
| `This key is not compiled into a program. To make programs accept manifests signed with it, add it to the list of` | The first line of the advice for a key of the purpose `companion` |
| `signing keys (add-key), sign the list with a companion-root key (sign-keylist), and put the list where it is read.` | The second line of the same |
| `Make a standby key now with the same command and another id, and add its public half to the same list, so that a leak of this key can be answered at once.` | |

## The test key and the test licences

`--test` signs and checks with the key of test vector 1 of RFC 8032. The RFC prints the private half of this key, and it
is also in `libs/licence/src/test_keys.cpp`. The key id is `test-rfc8032-1`. The key gives no protection on purpose,
because the tests of this repository and of the Pro tools must have a key. `signed_file::product_trust_list` does not return
a key with an id that starts with `test-`, so no program accepts a file that the key signs.

Each output of a command run with `--test` says so in its first line. A file that the key signs also shows this:
`inspect` prints `Test key: yes` for each such file.

The tool is the same program with and without `--test`. The option is not a build switch.

`sign-manifest --test` signs with a different key, the key of test vector 2 of RFC 8032. Its id is `test-companion`
and its purpose is `companion`. The library holds it as `test_keys::companion_trusted()`, apart from the first key,
which `test_keys::trusted()` holds. It is a different key for the same reason that the product has a different key for
companions. A test can sign a manifest with the licence key, or a licence with this key. The result shows that the
purpose keeps the keys apart. `tests/golden/golden_companion.hpp` holds a manifest, its envelope and the files of two
companions that `tests/golden/make_golden_companion.py` signs with it.

`sign-keylist --test` and `check-keylist --test` use a third key, the key of test vector 3 of RFC 8032. Its id is
`test-companion-root` and its purpose is `companion-root`. The library holds it as
`test_keys::companion_root_trusted()`. A list that it signs can name a test key (`test-companion`), which a list that
a real root signs cannot. `tests/golden/golden_companion_keys.hpp` holds three lists and their envelopes, which
`tests/golden/make_golden_companion_keys.py` signs with it. It also holds one that a key made from fixed text signs
with the id `root-golden`, to show the rule.

**A licence for each state.** `tests/licence/data/requests` holds a request for each test licence. `tests/licence/data/licences`
holds the files that the tool makes from the requests: `.adllic` for a licence and `.adlrev` for a revocation list. The
licence numbers are in the test range (`ADL-2026-9000NN`).

`manifest.txt` there gives, for each case, the file to judge, the time and the place. It also says the state of the case
and the reason for it. It holds a row for each of the eight states. Subsequent tests read it, and `licence.owner_tool`
judges each row with `verify`.

| File | What it is |
| --- | --- |
| `valid`, `expiring`, `grace`, `expired`, `not_yet_valid` | An annual Pro licence in each position against its term. |
| `clock_suspect` | A valid licence judged when the clock is months behind the latest time seen. |
| `trial` | 14 days, no grace. It is in the state "ends soon" for its last 3. |
| `enterprise` | Enterprise, a site licence, with `data_packs`, a version window and a licensee with a name that is not in ASCII. |
| `clock_reset`, `renewal` | A licence with a clock reset token, and one that replaces a different licence. |
| `machines` | A licence for named computers, with a name that ends in `*`. |
| `revoked`, `revocations_1`, `revocations_2` | A licence and two revocation lists, the second with a higher sequence number and a withdrawn key. |
| `wrong_product` | Signed for the product `vss`, which a program of this product refuses. |
| `bad_signature`, `malformed`, `newer_version`, `unknown_key` | `valid` with one fault in each. The faults, in this order, are a changed signature character, a file cut short, an envelope with format 2 and an unknown key id. |

Ed25519 signing is deterministic, so the same request gives the same file, byte for byte, on each system. To make the
files again after a request changes, run this command:

```sh
cmake --build build/<preset> --target licence_test_licences
```

The command runs `python3 tests/licence/make_test_licences.py --tool <adl_licence_owner>`. The test `licence.owner_tool`
runs the same script with `--check`. It makes the files in a scratch folder and compares them with the committed files.
So a request or a change of the tool that changes a byte fails the test, until you write the files again and commit
them. `.gitattributes` marks the files `-text`, so that no checkout changes a line end.

## Arguments and file names are UTF-8

On Windows, the C runtime gives a program its command line as UTF-16. A `main(int, char**)` gets the line in the
code page. The code page cannot hold each name. The entry point of the tool there is `wmain`
(`tools/licence/os/windows/entry.cpp`). It converts each argument to UTF-8 and refuses half of a surrogate pair. On
Linux and macOS, the entry point is `main` (`tools/licence/os/posix/entry.cpp`), and it passes the bytes on.

CMake picks the file by the name of the platform (`tools/licence/os/<platform>.cmake`), as it picks
`libs/platform/<name>/`. The tool has no preprocessor conditional and no operating system header ([Platform
isolation](platform-isolation.md)). The tool builds paths from `std::u8string`, so they are UTF-8 on each system. What
the tool prints is UTF-8. A Windows console that is not set to UTF-8 shows it in its own code page. A pipe or a file
gets the bytes.

## The package check

`tools/release/check_package_contents.py` fails a package that holds the tool, a library that it signs with, or a key file:

```sh
python3 tools/release/check_package_contents.py arinc-data-loader-0.1.0-linux-x86_64.tar.gz
python3 tools/release/check_package_contents.py --directory <an unpacked package>
```

It looks at each file of a `.zip`, a `.tar.gz` or a folder, for these items:

- The **names** of these files:
    - `adl_licence_owner`, `adl_licence_owner_core`, `adl_licence_sign` and `adl_licence_test_keys`, with all extensions,
      with or without `lib`, or as a macOS bundle.
    - The test programs that contain the test key: `adl_licence_owner_tests`, `adl_licence_test_program`,
      `adl_licence_cli_unit_tests` and `adl_licence_cli_integration_tests`. (The command that a customer runs,
      `adl_licence`, is not one of the names.)
    - The headers `adl/licence/sign.hpp` and `adl/licence/test_keys.hpp`.
    - Key files: `*.adlownerkey` and `*.adlownerpub` (what `keygen` writes), and `*.adlkey`. A different tool
      writes `*.adlkey` for the own site key of a customer.
    - Other key files: `*.key`, `*.pem`, `*.p12`, `*.pfx`, `*.priv`, `id_ed25519` and the like.
- The **bytes**, whatever the name:
    - The text `adl_licence_owner` (a renamed copy of the tool).
    - The private half of one of the three RFC 8032 test keys. This is the key for licences, for companion manifests
      or for the list of signing keys. The check looks for the raw form, hexadecimal, base64 and base64url.
    - A file that is nothing but 43 characters of base64url, which is what `keygen` writes.

The check exits 1 and names each file that it found. It exits 2 for a package that it cannot read. It passes nothing
that it did not read. It exits 0 for a clean package. `tools/release/Test-Package.ps1` runs it on each package that it
unpacks, and the release workflow runs that script. So a release with one of these items in a package fails
([Releasing](releasing.md)).

The tests of the check are in `tests/licence/test_package_check.py`. They fail each type of finding as a `.zip`, a
`.tar.gz` and a folder, and they pass a clean package. `tests/packaging/check_install.cmake` also checks the development
package of a Release build after the install step.

## Tests

| Test | What it holds |
| --- | --- |
| `tests/licence/owner_test.cpp` (`adl_licence_owner_tests`, `unit`) | UTF-16 to UTF-8: pairs, the edges and each condition in which a surrogate can be alone. Paths and files with names not in the code page. The form of a licence number, a key id and a public key file, with each reason why the tool refuses it. The options and the placeholders of the sentences. The git work tree check. A signed file that the tool reads back and removes when the check fails. The commands, run against streams: help, issue, verify, a request that is not a licence, and a key file that is not a key. The refusals of keygen: a folder in a work tree, a seed file of the incorrect size, zeros or the test key. `sign-manifest` in process, with the test key and with a key of the owner's. A window with the test key accepts the file, and a release does not. The tests also cover `--dry-run`, `inspect` of the file, each manifest that a window refuses, and each usage error. A key for a different purpose is refused before the tool reads its private half. A public key file that does not agree with the key file is also refused |
| `tests/licence/test_owner_tool.py` (`licence.owner_tool`, `system`) | The built program as a process: each command and each usage error. The test note and the `Test key` line. The manifest of test licences (a row for each of the eight states), judged by `verify`. The revocation lists. Each refusal of `issue`, which keeps no file. The tool does not overwrite a file. A key made from the random numbers of the system and from a seed file. The tool refuses a seed file that is not 32 bytes of a key. The key signs a licence, and its public file checks the licence. The incorrect purpose. A public key file in each incorrect form. Names not in the code page for a key folder, a request and a licence. The private half of the test key is not in the output. `sign-manifest` with the test key: a payload that has the SHA-512 of the manifest, and the same bytes each time. A key from `keygen --purpose companion` signs, and its public file checks the file. The tool refuses a licence key, a revocation key and a public key file of a different key. After each refusal, there is no file. The tests also use names not in the code page |
| `tests/licence/owner_test.cpp`, the commands of the list | `new-keylist`, `add-key` and `revoke-key` in process: a replacement, a withdrawal, each refusal, a full list and the end of the serials. `sign-keylist` with the test root and with a root key of the owner's. A window with the test root accepts the files, and a release does not. The tool refuses a key without the purpose `companion-root` before it reads the private half. `check-keylist` with and without a signature, and `inspect` of the file |
| `tests/licence/test_owner_tool.py`, `KeyLists` | The same as a process, with keys from `keygen`. The test makes, changes, signs and checks a list, and Python reads the list independently. It also covers the test root, each type of key and list that is refused, the usage errors, and names not in the code page |
| `tests/licence/test_package_check.py` (`licence.package_check`, `system`) | The package check, given above |
| `tools/licence/fuzz/owner.cpp` (`fuzz.regress.owner`, `fuzz`) | What the tool reads that is not a licence file. These are a public key file, the words of a command line, UTF-16, a licence number and a key id. The tool accepts what the writer writes, and reads it back the same. `tools/fuzz/make_seeds.py` makes the seeds ([Fuzzing](fuzzing.md)) |

A test makes a key only in a scratch folder that it makes and removes, not in a git work tree. CTest points `TEMP` at
the build folder, which is in the checkout, so the test looks for a different temporary folder. No real key is there in
the repository, and no test writes one anywhere else.
