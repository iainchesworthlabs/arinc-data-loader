---
template: marketing.html
title: FAQ
title_tag: "FAQ: ARINC Data Loader"
description: Short answers about what ARINC Data Loader is, the standards it implements, what it has been tested against, the platforms, the editions and the licence.
layout: prose
---
# FAQ

Short answers. Each one links to the page that has more. The guide has [a longer list of questions](user-guide/faq.md).

## The product

**What is it?**
: The [ADL Library](products/library.md) is a C++23 library for the ARINC 615A loading protocol and ARINC 665 media sets. It has the data loader side and the target side of the protocol. 3 tools use it: the [Data Loader](products/data-loader.md), the [Media Set Generator](products/media-set-generator.md) and the [Mock Target](products/mock-target.md). [Products](products/index.md) shows how they fit.

**Which standards, and which editions of them?**
: For media sets, the standard is ARINC Report 665-3, *Loadable Software Standards* (published 12 August 2005). For the loading protocol, the standard is ARINC Report 615A-3, *Software Data Loader Using Ethernet Interface* (published 30 June 2007). TFTP follows RFC 1350 with the options of RFCs 2347 to 2349. The code cites the standards by section. The project wrote the code from these editions. See [Where the standards go](specs/README.md).

**Do I need the standards to use it?**
: No. The guide tells you about the words that you will see ([Glossary](glossary.md)). The standards are the publisher's documents. They are not in this repository.

**Is it independent of the people who publish the standards?**
: Yes. ARINC is the name of the standards' publisher. Iain Chesworth Labs wrote this project from the standards. The project is not affiliated with the publisher. <!-- OWNER DECISION: confirm the wording about the name ARINC, and whether a trademark line should be added. -->

**Does it include software for the target?**
: Yes. The library `adl::arinc615a_target` is the target side of ARINC 615A. You put it in your equipment. [The command `adl_target`](target-command.md) is an example target on a desktop, and the source has examples for Zephyr, FreeRTOS and [ESP32 boards](esp32.md). The development package has the library, from release 1.0.0-alpha.2. The command and the examples are in the source only. [The ARINC 615A target](arinc615a-target.md) says how to use them.

    The Mock Target is a different thing. It stands in for a target on the bench and in tests, and it fails when you ask it to.

## Testing and evidence

**What did the project test it against?**
: The project tested it against its own test targets. One is a simulated target on a fake platform. The other is the Mock Target, through real sockets on Windows, Linux and macOS. The project also tested the engines on FreeRTOS and Zephyr simulators. We compare the files that the library writes with the files of a second implementation that we wrote.

    We also ran our programs against Thomas Vogt's open-source ARINC 665 and ARINC 615A tools, in the two directions. The first run found faults in our code. We fixed them, and each operation that we tried then passed. The fixes are in release 1.0.0-alpha.2 and newer.

    A test against real equipment is on the roadmap. [What has been checked](status.md) has the detail.

**Can I use it in a certification project?**
: Your project decides if a tool must have qualification, and at what level. The [qualification kit](qualification-kit.md) of the Enterprise edition is the evidence for that. We built its generator. The items that persons write are templates. [Assurance](assurance.md) says how we verify the tools.

## Using it

**Can I try it with no hardware?**
: Yes. Make a media set with the generator. Start the Mock Target. Load the set from the Data Loader. Do all of this on one computer. [How to use](how-to-use.md) has the 3 steps.

**Which systems does it run on?**
: The tools run on Windows (x86-64), Linux (x86-64, glibc 2.38 or newer) and macOS (Apple silicon, 14.4 or newer). The library runs on them too. It also runs on FreeRTOS, Zephyr and [ESP32 boards](esp32.md) as experimental ports. [Platforms](platforms.md) lists each port and what ran on it.

**Why does FIND find nothing?**
: FIND is a broadcast on the local network. It does not find a target on the same computer or go through routers. It cannot work on a network with no broadcast. A firewall can block it. Type the target's address. See [Troubleshooting](user-guide/troubleshooting.md#find-finds-nothing).

**How do I check a download?**
: Each release has checksums, a signature for each file and a build attestation. [Verifying a release](verifying-releases.md) says how.

## Editions and licence

**What does each edition include?**
: The Community edition is free and has the programs, the libraries and the source. Pro has support, and tools to load many targets unattended and to keep the record. Enterprise has a site licence, the qualification kit, a conformance kit, a platform pack and platform work. See [Pricing](pricing.md).

**How much does Pro cost?**
: Pro costs $499 USD per seat, per year. One seat is two computers. Any number of people in your organisation can use them, one person at a time on each computer. The price of Enterprise is on request. See [Pricing](pricing.md).

**What is the licence?**
: The programs and libraries are under the GNU General Public License, version 3 or later, in each edition. The paid tools of Pro and Enterprise are separate programs, with licence terms of their own. See [Licensing](editions.md).

**What does it send on the network?**
: See [Privacy](privacy.md).

**Where do I report a problem?**
: See [Support](support.md). Report a security problem privately.
