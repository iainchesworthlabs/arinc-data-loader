---
template: marketing.html
title: Licensing
title_tag: "Licensing: ARINC Data Loader"
description: The Community edition of ARINC Data Loader is free software under the GNU General Public License, version 3 or later. What that gives you, what the paid editions add, and the licences of the parts it carries.
layout: prose
---
<!-- OWNER DECISION: the paid editions' terms (support, supported versions, updates, warranty and liability) are not decided.
     docs/plan/editions.md and docs/plan/licensing.md hold the open questions. We built the Pro tools, the conformance kit, the qualification kit
     generator and the platform pack. We have delivered nothing yet. Section 10 of docs/design/qualkit.md of the private repository holds
     the open decisions about the qualification kit. They are: who writes and reviews the items, who holds the signing key, and whether
     we build a kit for a version that has ended. -->

# Licensing

The Community edition of ARINC Data Loader is the programs, the libraries and the source. It is free software under the GNU General Public License, version 3 or later. The same programs and libraries are in each edition, under the same licence. The paid editions add support, evidence and tools. The paid tools are separate programs, with licence terms of their own. A paid edition removes nothing from the free software. [Pricing](pricing.md) compares the editions.

## What the licence gives you

- You can use, study, change and share the programs and the libraries. The licence text is in the file `LICENSE` in the repository, and in `LICENSE.txt` in each package.
- If you distribute a program that includes the libraries, or a changed version of them, the licence's terms apply to what you distribute. One term is that you must offer its source under the same licence. Get your own advice for your case.
- Under the licence, the programs and the libraries have no warranty. The About dialog of each program with a window says this.

## The editions

| Edition | What it adds |
| --- | --- |
| Community | The programs, the libraries and the source, under the licence. Help from other users on GitHub. Fixes go into the latest release. There is no guaranteed response time. |
| Pro | For a test lab. It includes the Pro tools: rig automation, load records, a target lab and a media set pipeline. Your order states the support that you get and the versions that we support. If it does not state them, we answer questions when we can, with no promised response time. We correct faults in the latest release only. A licence is for each seat, for 1 year unless your order tells you differently. The price is $499 USD per seat, per year. A seat is two computers. |
| Enterprise | For an organisation. It includes everything in Pro for a full site. It also includes the [qualification kit](qualification-kit.md) for each supported version and the [conformance kit](conformance-kit.md). It has a platform pack for each of your platforms (a tool that checks a port and runs the platform suite on your toolchain). It has platform and target-side work by agreement. It includes the target examples for QNX and VxWorks, and the right to ship equipment built from them. Your order sets out the terms. The licence is a site licence, for 1 year unless your order tells you differently. The price is on request. |

The licence file of a paid edition is a record of what you bought. The Community programs work in the same way with or without a licence file. They do not lock or hide anything. The Pro tools are programs of their own, in a Pro package. Each Pro tool checks the licence itself. A licence file names the features that it gives, so a licence can include one Enterprise tool and not another.

## The parts it carries

The programs with windows include Qt 6.12, which they link dynamically under the GNU Lesser General Public License, version 3. They also include the Archivo and Noto Sans Hebrew typefaces under the SIL Open Font License, version 1.1. To check the signature of a licence file, the programs use Monocypher, under the BSD 2-Clause licence or CC0 1.0. Each program with a window lists each part with its terms in About, then Licences. `NOTICES.txt` in each package lists them too.

## The standards

ARINC 665 and ARINC 615A are the publisher's documents. They are not under this licence and are not in the repository. No edition contains their text. ARINC is the name of the standards' publisher. This project is not affiliated with it. <!-- OWNER DECISION: confirm the wording about the name ARINC, and whether a trademark line should be added. --> [Where the standards go](specs/README.md) says how to get them.

## Questions

[Talk to us](support.md#talk-to-us) about the paid editions. For the licence itself, the [FAQ](faq.md) has short answers.
