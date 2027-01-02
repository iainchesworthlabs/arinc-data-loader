---
template: marketing.html
title: Assurance
title_tag: "Assurance: how ARINC Data Loader is verified"
description: How ARINC Data Loader is verified, what evidence is kept with the code, how releases are signed, and what the qualification kit adds for certification projects.
---
<!-- OWNER DECISION: this page states what the repository shows. It makes no claim of certification, qualification, compliance or approval and must not be changed to make one unless the owner supplies the evidence. -->
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Assurance</p>
<h1>How ARINC Data Loader is verified</h1>
<p class="icl-lead">Each claim on these pages points to a test, a record or a page in the repository. This page gives the evidence, and shows how a certification project can use it.</p>
<div class="icl-actions"><a class="icl-button" href="../qualification-kit/">The qualification kit</a><a class="icl-button icl-button--ghost" href="../guide/what-has-been-checked/">What has been checked</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<ul class="adl-stats">
<li><strong>1,300+</strong><span>test cases in unit, integration and system tiers, and tests that operate the program windows</span></li>
<li><strong>30+</strong><span>fuzz harnesses on the functions that read data from external sources</span></li>
<li><strong>90% / 80%</strong><span>line and branch coverage of the portable code, or the build fails</span></li>
<li><strong>69</strong><span>faults put in on purpose. A test catches each fault that changes behaviour.</span></li>
</ul>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-intro">
<h2>Checked with more than one procedure</h2>
<p>The tests have levels of evidence. Each level answers a question that the level before it cannot answer.</p>
</div>
<ul class="icl-points">
<li><h3>Against the standards</h3><p>Unit tests check each piece against the standard's own numbers and examples. They also check each piece against the MD5 and SHA-1 test vectors, round trips, and each truncation and bit change of a good file. The tests run with the sanitizers.</p></li>
<li><h3>Against a second implementation</h3><p>Tests compare the ARINC 665 files and the ARINC 615A packets and protocol files byte for byte with the output of scripts. The scripts are separate from the library and share no code with it. The test target's TFTP is a second implementation too.</p></li>
<li><h3>Against a simulated target</h3><p>Full operations run on a fake platform. The clock of the platform moves only when a test tells it to move. Operations run through a network that loses, repeats and reorders datagrams from fixed seeds. They run against a target that waits, aborts and goes silent.</p></li>
<li><h3>Through real sockets</h3><p>Full operations run through the host's UDP sockets against the Mock Target's engine. Tests drive the three programs through the full demonstration.</p></li>
<li><h3>On RTOS simulators</h3><p>The platform conformance suite and the engine tests run on FreeRTOS and Zephyr simulators. They also run on QEMU with the Zephyr SDK's own toolchain. On the simulators, the data loader also loads an example target for each system. It loads an emulated ESP32-S3 too.</p></li>
<li><h3>By breaking the code</h3><p>We broke the ARINC 665 library, the codec and the engine on purpose, one change at a time. We added a test for each break that no test found at first.</p></li>
</ul>
<p class="icl-muted">For each component against each level, see <a href="../guide/what-has-been-checked/">What has been checked</a>.</p>
</div></section>

<section class="icl-section icl-section--tint" id="independent-implementation"><div class="icl-wrap">
<div class="adl-intro">
<h2>Checked against an independent implementation</h2>
<p>Our own tests cannot show that we read a standard correctly. For this reason, we ran our programs against Thomas Vogt's open-source tool suites for ARINC 665 and ARINC 615A. A different author wrote them, and they share no code with this project. We ran them as programs, in the two directions, in December 2026.</p>
</div>
<div class="adl-table"><table>
<caption>What passed</caption>
<thead><tr><th scope="col">What ran</th><th scope="col">What it shows</th></tr></thead>
<tbody>
<tr><th scope="row">Media sets, in the two directions</th><td><p>Each side reads the media sets that the other side wrote.</p></td></tr>
<tr><th scope="row">Our data loader with their example target</th><td><p>FIND, Information, Upload and the two types of Download.</p></td></tr>
<tr><th scope="row">Their loader with our mock target</th><td><p>The same operations.</p></td></tr>
<tr><th scope="row">Their loader with our target library, on Linux and on Zephyr</th><td><p>The same operations.</p></td></tr>
<tr><th scope="row">The network traffic</th><td><p>The ARINC 615A decoder of Wireshark read it and found no malformed packet.</p></td></tr>
</tbody></table></div>
<p>The first run found faults in our code. We corrected them, and then these runs passed. Media sets that their tools wrote are test fixtures in the repository. CI reads them for each change. Thus CI also checks data that our code did not write.</p>
<ul class="adl-links"><li><a href="../guide/what-has-been-checked/#checked-against-another-implementation">What ran and what it found</a></li><li><a href="https://github.com/iainchesworthlabs/arinc-data-loader/tree/develop/tests/fixtures/other_tool_sets">The test fixtures</a></li></ul>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>Traced to the standards</h2>
<p>The code cites ARINC 665-3 and ARINC 615A-3 by section. Each coverage page describes its standard, section by section. For each part, the page names the test files and test cases that check it. The page also names the decision that the project made where the standard is not clear. A check fails the build if a named test is not there.</p>
<ul class="adl-links"><li><a href="../developers/arinc665-coverage/">ARINC 665-3 coverage</a></li><li><a href="../developers/arinc615a-coverage/">ARINC 615A-3 coverage</a></li></ul>
</div>
<div>
<h2>Built and released under control</h2>
<ul class="adl-ticks">
<li>Before a change merges, CI builds and tests it on Windows, Linux and macOS, without warnings. On Linux and Windows, the tests also run with sanitizers.</li>
<li>clang-tidy, MSVC Code Analysis and CodeQL run each night.</li>
<li>The project pins the Python tools of the build and the actions of CI by hash.</li>
<li>The project signs each release file, lists it in <code>SHA512SUMS</code> and gives it a build attestation. Each release has a software bill of materials in SPDX and CycloneDX.</li>
</ul>
<ul class="adl-links"><li><a href="../guide/verifying-releases/">Verifying a release</a></li><li><a href="../developers/security/">Security</a></li></ul>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>For certification projects</h2>
<p>If a project under DO-178C uses a tool to prepare, check or load software, the project decides whether the tool needs qualification under DO-330. The project also decides the tool qualification level. The evidence for this qualification is about the tool. The <a href="../qualification-kit/">qualification kit</a> of the Enterprise edition collects that evidence for each supported version. Much of the evidence comes from the records above.</p>
<p>The qualification itself belongs to your project. It includes your plan, your assessment of the tool in your environment, and the acceptance by your authority. The kit supports that work. It does not replace the work.</p>
</div>
<div>
<h2>Safety of use</h2>
<p>Use each loading tool with your own checks. If your programme did not do an assessment of the tool for the purpose, do not rely on the tool alone for two tasks. First, do not rely on it to find an error in software or data that you will load into equipment in service. Second, do not rely on it to keep that software or data the same. <a href="../guide/safety-of-use/">Safety of use</a> has the full statement.</p>
</div>
</div>
</div></section>

<section class="icl-section icl-cta"><div class="icl-wrap">
<h2>An assessment of the tools for a programme?</h2>
<p class="icl-lead">Tell us the software level, the tools you use and how you use them.</p>
<div class="icl-actions"><a class="icl-button" href="../support/#talk-to-us">Talk to us</a><a href="../qualification-kit/">The qualification kit</a></div>
</div></section>
