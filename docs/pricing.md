---
template: marketing.html
title: Pricing
title_tag: "Pricing and editions: ARINC Data Loader"
description: The Community edition is free, with the 3 tools, the library and the source. Pro adds support and tools for unattended loading and records. Enterprise adds the qualification kit. Compare the editions.
---
<!-- OWNER DECISION: the editions and what each includes follow docs/plan/editions.md, docs/plan/licensing.md and docs/plan/pro-features.md.
     Decided 2026-12-25: Pro is $499 USD per seat per year, and a seat is two computers. We have not decided the size of the discount for several years, the support channel and response times, and the supported versions.
     We have not decided the update policy, or which Pro packs come first (decision I). We have not decided the warranty and liability wording,
     or the kit's terms. We built the Pro
     tools, the conformance kit, the qualification kit generator and the platform pack. We ran them against the free programs
     only, not against real equipment. We have delivered nothing yet. A delivery needs a public release with the commands, a tag and real terms. The
     items of the qualification kit that people write are templates. Drafts of them are in docs/plan/assurance-drafts, and no person has reviewed the drafts. Settle all of it before this page reaches main. -->
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Pricing</p>
<h1>Three editions</h1>
<p class="icl-lead">The Community edition has the 3 tools, the library and the source, and it is free. Pro adds support, and tools that load many targets unattended and keep the record. It costs $499 USD per seat, per year. Enterprise covers the full site and gives the evidence for certification work.</p>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<h2 class="icl-sr">The editions</h2>
<ul class="adl-plans">
<li class="adl-plan">
<p class="adl-kicker">For one engineer</p>
<h3>Community</h3>
<p class="adl-plan__for">For an engineer who makes a media set, checks it, loads a target and sees what occurred.</p>
<p class="adl-plan__price">Free<small>GPL-3.0-or-later</small></p>
<ul>
<li>The Data Loader, the Media Set Generator and the Mock Target</li>
<li>Command-line programs for scripts, test rigs and CI jobs</li>
<li>The ADL Library and its CMake package</li>
<li>The source, with the RTOS ports and an ARINC 615A target</li>
<li>Signed releases with a bill of materials</li>
<li>Help from other users on GitHub, with no promised response time</li>
</ul>
<a class="icl-button icl-button--ghost" href="../downloads/">Download</a>
</li>
<li class="adl-plan adl-plan--featured">
<p class="adl-kicker">For a test lab</p>
<h3>Pro</h3>
<p class="adl-plan__for">For test labs, integration rigs and production lines that load many targets the same way each time.</p>
<p class="adl-plan__price">$499 USD<small>Per seat, per year. A seat is two computers. A trial on request.</small></p>
<ul>
<li>Everything in Community</li>
<li>Support, as your order sets it out</li>
<li>Rig automation: load plans across many targets, results for your test harness</li>
<li>Load records and a configuration audit</li>
<li>A target lab of simulated targets and repeatable fault scenarios</li>
<li>A media set pipeline for builds</li>
</ul>
<a class="icl-button" href="../support/#talk-to-us">Contact sales</a>
</li>
<li class="adl-plan">
<p class="adl-kicker">For an organisation</p>
<h3>Enterprise</h3>
<p class="adl-plan__for">For programmes and companies that use the tools in certification work, on their own platforms, across a site.</p>
<p class="adl-plan__price">Price on request<small>A yearly site licence, on agreed terms</small></p>
<ul>
<li>Everything in Pro, for the full site</li>
<li>The qualification kit for each supported version</li>
<li><a href="../conformance-kit/">A conformance kit</a> to exercise your target or your loader</li>
<li>After your licence ends, you can continue to use the versions that we released during its term</li>
<li>A platform pack for each of your platforms. It is a tool that checks a port and runs the platform suite on your own toolchain, with a report</li>
<li>Platform and target-side work, by agreement</li>
</ul>
<a class="icl-button icl-button--ghost" href="../support/#talk-to-us">Contact sales</a>
</li>
</ul>
<p class="icl-muted">We built the Pro tools and the Enterprise kits. CI tests them on Windows and Linux. The tools that talk to a target use the Community commands <code>adl_load</code> and <code>adl_mock</code>. For the detail, see <a href="../guide/what-has-been-checked/">What has been checked</a>. Enterprise has a price on request.</p>
<p class="icl-muted">The Community programs and libraries stay under the GNU General Public License in each edition. The paid tools are separate programs, with licence terms of their own. The Community programs do the same with or without a licence. A paid edition removes nothing. For the detail, see <a href="../licensing/">Licensing</a>.</p>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<h2>Compare editions</h2>
<div class="adl-table adl-compare"><table>
<thead><tr><th scope="col">What you get</th><th scope="col">Community</th><th scope="col">Pro</th><th scope="col">Enterprise</th></tr></thead>
<tbody>
<tr class="adl-group"><th scope="colgroup" colspan="4">The software</th></tr>
<tr><th scope="row">Data Loader, Media Set Generator, Mock Target</th><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">Command-line programs: <code>adl_load</code>, <code>adl_mock</code>, <code>adl_make_set</code>, <code>adl_licence</code></th><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">The ADL Library and its CMake package</th><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">The source, the RTOS ports and the ARINC 615A target</th><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">Signed releases, attestations and a bill of materials</th><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr class="adl-group"><th scope="colgroup" colspan="4">Rig automation</th></tr>
<tr><th scope="row">Load plans across many targets, with retries and resume</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">Results as JUnit XML and a readable report</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">pytest and Robot Framework adapters</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr class="adl-group"><th scope="colgroup" colspan="4">Records</th></tr>
<tr><th scope="row">An archive of operation records, signed with your site's key</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">Configuration audit: what each target holds, against a baseline</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr class="adl-group"><th scope="colgroup" colspan="4">Simulation and media sets</th></tr>
<tr><th scope="row">A rack of simulated targets and repeatable fault scenarios</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">Media set batches, comparison and manifests</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr class="adl-group"><th scope="colgroup" colspan="4">Assurance</th></tr>
<tr><th scope="row">The published evidence: tests, coverage pages, what we have checked</th><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">The qualification kit for each supported version</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row"><a href="../conformance-kit/">A conformance kit</a> to exercise your target or loader</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr class="adl-group"><th scope="colgroup" colspan="4">Licence and support</th></tr>
<tr><th scope="row">The Community programs and libraries, under the GNU General Public License, version 3 or later</th><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td><td><span class="adl-yes"><span class="icl-sr">Included</span></span></td></tr>
<tr><th scope="row">Licence</th><td>None needed</td><td>For each seat, yearly</td><td>Site licence, yearly unless your order says differently</td></tr>
<tr><th scope="row">Price</th><td>Free</td><td>$499 USD per seat, per year</td><td>Price on request</td></tr>
<tr><th scope="row">Seats and computers</th><td>Not counted</td><td>One seat is two computers</td><td>Site licence, with no seat count</td></tr>
<tr><th scope="row">Support</th><td>Help on GitHub, with no promised response time</td><td>As your order says</td><td>As your order says</td></tr>
<tr><th scope="row">Fixes for</th><td>The latest release</td><td>The latest release, and other versions that your order names</td><td>The latest release, and other versions that your order names</td></tr>
<tr><th scope="row">A platform pack: the tool that runs the platform suite on your toolchain</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td>By agreement, for each platform</td></tr>
<tr><th scope="row">Platform and target-side work</th><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td><span class="adl-no"><span class="icl-sr">Not included</span></span></td><td>By agreement</td></tr>
</tbody></table></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<h2>Questions about the editions</h2>
<div class="icl-faq">
<details><summary>Does a licence change what the Community programs do?</summary><p>No. The Community programs do the same with or without a licence. They do not lock or hide anything. The Pro tools are separate programs, in a Pro package. They drive the same Community commands that anyone can use.</p></details>
<details><summary>Can I use the Community edition at work?</summary><p>Yes. The GNU General Public License lets anyone use, change and share the code. If you distribute a program that includes the library, the licence's terms apply to that program too. For the detail, see <a href="../licensing/">Licensing</a>. Get your own advice about your case.</p></details>
<details><summary>What is a seat?</summary><p>One seat is two computers. Any number of people in your organisation can use them, one person at a time on each computer. Your licence file shows how many seats you have. An Enterprise site licence has no seat count.</p></details>
<!-- OWNER DECISION: the discount when you buy several years at one time is agreed, but not its size. It is not on this page. -->
<details><summary>What support do I get with Pro or Enterprise?</summary><p>Your order states the support that you get and the versions that we support. If your order does not state them, we answer questions when we can, with no promised response time. In that case, we correct faults in the latest release only.</p></details>
<details><summary>Can I try Pro first?</summary><p>Yes. Ask us for a trial licence. A trial is free and lasts 14 days, with one trial for each organisation. The Community edition is free, so you can try the programs and the libraries today.</p></details>
<details><summary>How long does a licence last?</summary><p>A Pro licence lasts 1 year. It does not renew by itself. The price to renew is the same, $499 USD per seat, per year. An Enterprise licence also lasts 1 year, unless your order says differently. A perpetual Enterprise licence is possible only by agreement.</p></details>
<details><summary>What occurs when a licence ends?</summary><p>The Pro tools continue to work for 30 days after a Pro licence ends, so that you have time to renew. Then the programs become the Community edition again. You lose nothing that you made. Without a licence, you can read and check a record that Pro wrote. After an Enterprise licence ends, the tools that we released during its term continue to work. This is because a programme that relies on a kit keeps the tool at that version.</p></details>
<details><summary>Is Enterprise one licence for everything?</summary><p>No. A licence file names the features that it gives. A licence can name the conformance kit and not a platform pack. It can name the platform pack of one platform and not that of a different platform. Each tool says in one sentence which feature is necessary for it.</p></details>
<details><summary>Does the qualification kit qualify the tool for my project?</summary><p>Your project qualifies a tool for its own use of the tool. Your authority accepts the qualification. The kit is the evidence about the tool. <a href="../qualification-kit/">The qualification kit</a> says what is in the kit and who does what.</p></details>
<details><summary>Can I get a refund?</summary><p>Try Pro before you buy it. After that, we give a refund for an incorrect charge, for a fault as the licence terms say, and where the law requires one.</p></details>
<details><summary>How do I buy?</summary><p>You cannot buy online. Tell us the edition, how many seats or which site, and which versions you use. Then we send a quote. <a href="../support/#talk-to-us">Talk to us</a>.</p></details>
</div>
</div></section>

<section class="icl-section icl-cta"><div class="icl-wrap">
<h2>Start with Community</h2>
<p class="icl-lead">The 3 tools and the library, free, on Windows, Linux and macOS.</p>
<div class="icl-actions"><a class="icl-button" href="../downloads/">Download</a><a href="../support/#talk-to-us">Contact sales</a></div>
</div></section>
