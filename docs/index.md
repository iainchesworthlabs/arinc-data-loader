---
template: marketing.html
title: ARINC Data Loader
title_tag: "ARINC Data Loader: ARINC 615A and ARINC 665 library and tools"
description: A C++23 library for the ARINC 615A loading protocol and ARINC 665 media sets, and the tools built on it, for your ground tools, loader hardware, equipment and test benches.
---
<!-- OWNER DECISION: the editions, their names and what each includes come from docs/plan/editions.md and docs/plan/licensing.md.
     Pro and Enterprise are not on sale yet. Settle the terms before this page reaches main. -->
<section class="icl-hero icl-hero--app"><div class="icl-wrap"><div class="icl-hero__grid">
<div>
<p class="icl-eyebrow">ARINC 615A-3 and ARINC 665-3</p>
<h1>Build data loading into your own tools</h1>
<p class="icl-lead">ARINC Data Loader is a C++23 library for the ARINC 615A loading protocol and ARINC 665 media sets, and the tools that use it. Put the library in your ground support equipment, your loader hardware or the equipment that you load. Use the tools to package loads, load targets and test on the bench.</p>
<div class="icl-actions"><a class="icl-button" href="downloads/">Download</a><a class="icl-button icl-button--ghost" href="pricing/">Compare editions</a></div>
<ul class="icl-tags"><li>C++23 and CMake</li><li>Windows, Linux, macOS</li><li>FreeRTOS, Zephyr and ESP32</li><li>Signed releases with a bill of materials</li></ul>
</div>
<figure class="adl-hero-shot"><img src="images/app-upload-complete.png" width="1280" height="900" alt="The Data Loader after an upload: the header says COMPLETE and the load is at 100 percent."></figure>
</div></div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-intro">
<h2>One library, three tools</h2>
<p>The library does the work. The tools use the library, so you test on the bench the same code that you ship in your own product.</p>
</div>
<ul class="icl-grid adl-grid-4">
<li><article class="icl-card"><p class="adl-kicker">For developers</p><h3><a href="products/library/">ADL Library</a></h3><p>The ARINC 615A engines for the data loader and for the target, the ARINC 665 media set code and a platform layer. They are static libraries with a CMake package.</p><span class="icl-card__tag">Embed it</span></article></li>
<li><article class="icl-card"><p class="adl-kicker">Desktop tool</p><h3><a href="products/data-loader/">Data Loader</a></h3><p>Find targets on the network, read what they hold, upload loads and download files. Each operation has a log and a receipt.</p><span class="icl-card__tag">Load targets</span></article></li>
<li><article class="icl-card"><p class="adl-kicker">Desktop tool</p><h3><a href="products/media-set-generator/">Media Set Generator</a></h3><p>Turn your files into an ARINC 665 load and media set with its lists and check values. The generator reads the set back to verify it.</p><span class="icl-card__tag">Package loads</span></article></li>
<li><article class="icl-card"><p class="adl-kicker">Desktop tool</p><h3><a href="products/mock-target/">Mock Target</a></h3><p>A software target that answers a loader through real network sockets. It waits, refuses, aborts or goes silent when you ask it to.</p><span class="icl-card__tag">Test without hardware</span></article></li>
</ul>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>Made to be built into other things</h2>
<p>The ARINC 615A engine has no socket, thread or clock. The caller tells it the time and the bytes that arrived. The engine answers with the bytes to send. It works in memory that the caller gives it. It throws nothing. Because of this, the same code can run in a desktop tool, in a test with no network and on a real-time operating system.</p>
<ul class="adl-ticks">
<li>CMake selects the operating system. The code uses one platform layer to connect to it. The code has no <code>#ifdef</code>.</li>
<li>A fake platform runs full loading operations with no network and no real time. This makes your own tests repeatable.</li>
<li>Each error is a value (<code>std::expected</code>). Nothing throws across a library boundary.</li>
<li>The library has the target side too. Put it in your equipment, and a data loader can load it. The source has example targets for Zephyr, FreeRTOS and ESP32 boards.</li>
</ul>
<ul class="adl-links"><li><a href="products/library/">The library</a></li><li><a href="developers/arinc615a-target/">The ARINC 615A target</a></li><li><a href="developers/architecture/">Architecture</a></li></ul>
</div>
<ol class="adl-stack" aria-label="How the products are layered, from the tools at the top to the operating systems at the bottom">
<li><span class="adl-stack__name">Tools</span><ul class="adl-stack__row"><li>Data Loader</li><li>Media Set Generator</li><li>Mock Target</li><li class="adl-stack__yours">Your loader or tool</li><li class="adl-stack__yours">Your equipment</li></ul></li>
<li class="adl-stack--libs"><span class="adl-stack__name">ADL Library</span><ul class="adl-stack__row"><li>ARINC 615A<small>loader, target, runner</small></li><li>ARINC 665<small>loads, media sets, check values</small></li><li>Media tree<small>media sets on disk</small></li></ul></li>
<li><span class="adl-stack__name">Platform layer</span><ul class="adl-stack__row"><li>Files</li><li>Memory</li><li>Threads and clock</li><li>UDP and queues</li></ul></li>
<li><span class="adl-stack__name">Operating systems</span><ul class="adl-stack__row"><li>Windows</li><li>Linux</li><li>macOS</li><li>FreeRTOS</li><li>Zephyr</li><li class="adl-stack__yours">Your RTOS</li></ul></li>
</ol>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-intro">
<h2>From files to a loaded target</h2>
<p>The 3 tools do the full job on one computer. For a target on your network, give the Data Loader that target's address in place of the Mock Target's address.</p>
</div>
<ol class="adl-steps">
<li><h3>Package</h3><p>The Media Set Generator turns your data and support files into an ARINC 665 media set. It reads the set back and verifies it. Then it writes the set into place.</p></li>
<li><h3>Load</h3><p>The Data Loader checks the media set, finds the target, uploads the loads you select and downloads files from the target.</p></li>
<li><h3>Test</h3><p>The Mock Target stands in for the equipment. You can tell it to misbehave. Then you see how a loading process handles each failure.</p></li>
</ol>
<ul class="adl-links"><li><a href="how-to-use/">How to use the tools</a></li><li><a href="guide/demonstration/">The ten-minute demonstration</a></li></ul>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>Platforms</h2>
<p>The tools run on the 3 desktop systems. The library runs on them too. It also runs on real-time operating systems through the same platform layer.</p>
</div>
<div class="adl-table"><table>
<thead><tr><th scope="col">Platform</th><th scope="col">Library</th><th scope="col">Tools</th></tr></thead>
<tbody>
<tr><th scope="row">Windows, Linux, macOS</th><td><span class="adl-chip adl-chip--ok">Supported</span></td><td><span class="adl-chip adl-chip--ok">Supported</span></td></tr>
<tr><th scope="row">FreeRTOS, Zephyr</th><td><span class="adl-chip adl-chip--exp">Experimental</span></td><td><span class="adl-no"><span class="icl-sr">Not offered</span></span></td></tr>
<tr><th scope="row">ESP32-S3, ESP32-P4 (ESP-IDF)</th><td><span class="adl-chip adl-chip--exp">Experimental</span></td><td><span class="adl-no"><span class="icl-sr">Not offered</span></span></td></tr>
<tr><th scope="row">QNX, VxWorks, Green Hills INTEGRITY</th><td><span class="adl-chip adl-chip--port">Port written</span></td><td><span class="adl-no"><span class="icl-sr">Not offered</span></span></td></tr>
</tbody></table></div>
<ul class="adl-links"><li><a href="platforms/">Each platform, and what has run on it</a></li><li><a href="developers/platform-abstraction/">Porting to your platform</a></li></ul>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-intro">
<h2>Where it fits</h2>
<p>You can use it in 4 ways.</p>
</div>
<ul class="icl-grid adl-grid-4">
<li><article class="icl-card"><h3><a href="solutions/#build-a-data-loader">Build a data loader</a></h3><p>Put the ARINC 615A engine in your ground support equipment or loader hardware, on a desktop system or an RTOS.</p></article></li>
<li><article class="icl-card"><h3><a href="solutions/#package-loadable-software">Package loadable software</a></h3><p>Make ARINC 665 media sets in your build with the generator or the library. Check them before you send them.</p></article></li>
<li><article class="icl-card"><h3><a href="solutions/#test-benches-and-ci">Test benches and CI</a></h3><p>Test a loading process against a target that fails on request. Run it in continuous integration with no hardware.</p></article></li>
<li><article class="icl-card"><h3><a href="solutions/#certification-projects">Certification projects</a></h3><p>Do an assessment of the tools in your own programme, with the evidence of the qualification kit.</p></article></li>
</ul>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>Made for an assessment</h2>
<p>Persons look carefully at tools that they use on aircraft software. We keep the evidence with the code. We sign each release.</p>
</div>
<ul class="adl-stats">
<li><strong>1,300+</strong><span>test cases, in unit, integration and system tiers</span></li>
<li><strong>30+</strong><span>fuzz harnesses on the code that reads bytes from external sources</span></li>
<li><strong>90% / 80%</strong><span>line and branch coverage that the build must keep</span></li>
<li><strong>69</strong><span>faults that we put into the code on purpose, to test the tests</span></li>
</ul>
<ul class="adl-ticks">
<li>A table lists each section of ARINC 665-3 and ARINC 615A-3 with the tests that cover it. It also lists the places where the standard is unclear and the decision that the project made.</li>
<li>We compare the files that the library writes, byte for byte, with the files of a second implementation that we wrote independently.</li>
<li>We ran our programs against an independent open-source implementation of the 2 standards, in the two directions. <a href="guide/what-has-been-checked/#checked-against-another-implementation">What we ran, and what we fixed</a>.</li>
<li>Each release has a signature, checksums, build attestations and a software bill of materials.</li>
</ul>
<ul class="adl-links"><li><a href="assurance/">How it is verified</a></li><li><a href="qualification-kit/">The qualification kit</a></li></ul>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-intro">
<h2>Editions</h2>
<p>The Community edition has the 3 tools, the library and the source, and it is free. Pro adds support, and tools that load many targets unattended and keep the record. Enterprise covers the full site and includes the evidence for certification work.</p>
</div>
<ul class="adl-plans">
<li class="adl-plan"><p class="adl-kicker">For one engineer</p><h3>Community</h3><p class="adl-plan__price">Free<small>GPL-3.0-or-later</small></p><p class="adl-plan__for">The library, the tools and the source, for an engineer at a bench. Help comes from other users on GitHub.</p><a class="icl-button icl-button--ghost" href="downloads/">Download</a></li>
<li class="adl-plan adl-plan--featured"><p class="adl-kicker">For a test lab</p><h3>Pro</h3><p class="adl-plan__price">$499 USD<small>Per seat, per year. A seat is two computers.</small></p><p class="adl-plan__for">For test labs, rigs and production lines. It includes support, and tools to load many targets unattended and to keep the record.</p><a class="icl-button" href="pricing/">See Pro</a></li>
<li class="adl-plan"><p class="adl-kicker">For an organisation</p><h3>Enterprise</h3><p class="adl-plan__price">Price on request</p><p class="adl-plan__for">For programmes and companies. It includes everything in Pro for the site. It also includes the qualification kit for each supported version, a conformance kit, a platform pack, and platform work by agreement.</p><a class="icl-button icl-button--ghost" href="pricing/">See Enterprise</a></li>
</ul>
</div></section>

<section class="icl-section icl-section--tint icl-cta"><div class="icl-wrap">
<h2>Try it on one computer</h2>
<p class="icl-lead">In about 10 minutes, with no hardware, you can make a media set, start the Mock Target and load the set.</p>
<div class="icl-actions"><a class="icl-button" href="downloads/">Download</a><a href="guide/demonstration/">Read the demonstration</a><a href="support/#talk-to-us">Talk to us</a></div>
</div></section>
