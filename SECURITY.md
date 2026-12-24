# Security policy

## Reporting a vulnerability

Report a security vulnerability **privately**. Do not use a public issue or a pull request. In the repository, open the
**Security** tab and select **Report a vulnerability**. GitHub opens a private advisory. Only you and the maintainer can
see it.

Tell us these things:

- What the problem affects: the version or the commit, the platform, and the library or the program.
- How to see the problem again. Give the smallest load, header file or message that shows it. Also give the command
  line or the test that uses it. A hex dump is sufficient.
- What a person could do with it.

Do not attach a load, a media set or a capture from a real aircraft or from the equipment of a customer.

If you cannot use the form (for example, you have no GitHub account), open an issue. Write only that you have a security matter, and give no
details. The maintainer will reply there and give you a private channel.

### What counts

The code reads and makes ARINC 665 data. It speaks ARINC 615A to a target (TFTP over UDP, and FIND by broadcast). It reads and writes media
sets and downloaded files on a disk. The project also supplies programs with a window and command-line programs. These problems count:

- A crash, a hang, an out-of-bounds read or a different memory-safety fault that crafted load, header or media data can cause.
- The same fault from a message that a target sends. This includes a message from a different sender that can send UDP
  to the control port of the loader. Each datagram, status file, file list and file name from a target is untrusted
  input.
- A file name or a path (from a target or a media set) that makes the loader read or write in a different folder from
  the one that you gave it.
- A fault in the build files and the workflow files in this repository, or in the files that the release process publishes.

The programs do not authenticate a target and do not encrypt data, because ARINC 615A over TFTP does neither. The programs do not protect
you against a hostile network. If a report is about this, it describes a limit of the protocol. It is not a vulnerability in this code.

### What to expect

One person maintains ARINC Data Loader, so there is no guaranteed response time and no promised schedule for a fix. Give the maintainer time
before you publish the details. Use the advisory to agree on the date.

## Supported versions

| Version | Receives fixes |
| --- | --- |
| 1.0.x (the latest release) | Yes |
| anything older | No |

Only the latest release receives fixes. Version 1.0.0-rc.1 is a preliminary release.

## Signed releases

The project signs the files of a release with the organisation's release key. `SHA512SUMS` has the checksum of each file, and GitHub attests
the files. [Verifying a release](docs/verifying-releases.md) tells you how to check them. The key is:

```text
Iain Chesworth Labs Releases <iain.chesworth@gmail.com>
Fingerprint: FD13 CB8C AC83 1664 8CD9  74D0 8149 254C 4189 4DBE
```

The public key is [`docs/signing-key.asc`](docs/signing-key.asc). It is not on a keyserver. If a key has a different fingerprint, it did not
sign a release of this project. If you see such a key with this name, report it as above. If the project revokes or replaces the key, this
section will tell you and will give the new fingerprint.
