---
template: marketing.html
title: ADL Library
title_tag: "ADL Library: ARINC 615A and ARINC 665 in C++23"
description: The ARINC 615A engines for the data loader and the target, the ARINC 665 media set code and a platform layer, as static C++23 libraries and a CMake package.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">ADL Library</p>
<h1>ARINC 615A and ARINC 665 for your own programs</h1>
<p class="icl-lead">This is the code that the Data Loader, the Media Set Generator and the Mock Target use. It comes as static libraries and a CMake package. Build it into a data loader, a ground tool, a test bench, a build pipeline or the equipment that you load.</p>
<div class="icl-actions"><a class="icl-button" href="../../downloads/#the-development-package">Get the development package</a><a class="icl-button icl-button--ghost" href="../../developers/libraries/">Read the developer guide</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>What is in it</h2>
<p>Seven libraries, each a CMake target. A program links the ones that it uses.</p>
</div>
<div class="adl-table"><table>
<thead><tr><th scope="col">Target</th><th scope="col">What it does</th></tr></thead>
<tbody>
<tr><th scope="row"><code>adl::arinc665</code></th><td><p>It writes and reads everything that ARINC 665-3 defines. This includes loads with their header, data and support files, and batch files. It includes media sets with their load, file and batch lists, media labels and part numbers. It also includes the CRC-8, CRC-16, CRC-32, MD5 and SHA-1 check values. It checks a load or a media set from end to end. It reports each place where it is different from the standard's recommendations, with the clause.</p></td></tr>
<tr><th scope="row"><code>adl::arinc615a</code></th><td><p>This is the data loader's side of ARINC 615A-3. The codec writes and reads the TFTP packets with their options, the WAIT and ABORT messages, FIND, and the twelve protocol files. The engine runs FIND and the Information, Upload and Download operations as state machines. It uses the time-outs, retries and abort paths of the standard.</p></td></tr>
<tr><th scope="row"><code>adl::arinc615a_target</code></th><td><p>This is the target side of ARINC 615A-3, for the equipment that is loaded. It answers FIND and runs the Information, Upload and Download operations. It checks each load as it arrives. The release 1.0.0-alpha.1 does not have it. The release 1.0.0-alpha.2 and newer have it.</p></td></tr>
<tr><th scope="row"><code>adl::arinc615a_runner</code></th><td><p>It drives the two engines through the platform layer's UDP sockets. It has a file source and sink on a folder. For a data loader, one call runs a full operation. For a target, one call serves operations until you stop it.</p></td></tr>
<tr><th scope="row"><code>adl::media_tree</code></th><td><p>It writes the members of a media set to a folder tree, with one folder for each member. It also reads the members of a media set from a folder tree.</p></td></tr>
<tr><th scope="row"><code>adl::loader_core</code></th><td><p>This is what the Data Loader does other than its window. It checks a media set on disk, runs an operation against a target and writes the record of an operation.</p></td></tr>
<tr><th scope="row"><code>adl::platform</code></th><td><p>It has the interfaces to the operating system (files, memory, threads and their priorities, a clock, UDP sockets and message queues). It also has the host's implementation of the interfaces.</p></td></tr>
</tbody></table></div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>Use it from CMake</h2>
<p>Point CMake at the unpacked development package. Link a target. The libraries are static. Because of this, a program uses no other files when it runs. The package does not use Qt.</p>
<pre class="adl-code"><code>find_package(adl 1.0 REQUIRED)

add_executable(my_tool main.cpp)
target_compile_features(my_tool PRIVATE cxx_std_23)
target_link_libraries(my_tool PRIVATE adl::media_tree)</code></pre>
<p>Continuous integration installs the package into an empty folder. It builds a program against the package. If the package does not have a header or a library, the release fails.</p>
</div>
<div>
<h2>Check a media set in some lines</h2>
<p>Reading has two steps. First, the media tree reads the members from disk. Then the ARINC 665 library parses and checks the members. Each call that can fail returns a <code>std::expected</code>.</p>
<pre class="adl-code"><code>auto members = adl::media_tree::read_media_set_tree(folder);
if (!members) { /* the folder could not be read */ }

auto set = adl::arinc665::read_media_set(*members);
if (!set) { /* not a media set */ }

for (const auto&amp; finding : set-&gt;findings)
    std::cout &lt;&lt; finding.clause &lt;&lt; ": " &lt;&lt; finding.message &lt;&lt; '\n';</code></pre>
<p><a href="../../developers/libraries/">How to use the libraries</a> has the full program. Continuous integration builds the program against the installed package.</p>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>Made for embedded targets and desktops</h2>
<p>The same code runs on a desktop and on a real-time operating system.</p>
</div>
<ul class="icl-points">
<li><h3>No I/O in the engine</h3><p>The codec and the engine hold no socket, thread, clock or file system. The caller gives the engine the time and the bytes that arrived. The engine answers with the bytes to send.</p></li>
<li><h3>Memory the caller gives it</h3><p>The data loader engine works in a workspace that the caller gives it (about 270 KB with the defaults). The engine throws nothing. Its one allocation is a check value, when a file that has one ends. Each failure is a value.</p></li>
<li><h3>One platform layer</h3><p>Files, memory, threads and clock, and networking are interfaces. Each system has an implementation. CMake selects the system. The code has no <code>#ifdef</code>.</p></li>
<li><h3>Repeatable tests</h3><p>A fake platform runs full operations with no network. Time in the fake platform moves only when the test tells it to move. A conformance suite checks a new port against the same rules.</p></li>
</ul>
<ul class="adl-links"><li><a href="../../platforms/">Platforms</a></li><li><a href="../../developers/arinc615a-engine/">The ARINC 615A engine</a></li><li><a href="../../developers/platform-abstraction/">Porting to a platform</a></li></ul>
</div></section>

<section class="icl-section" id="the-target-side"><div class="icl-wrap">
<div class="adl-intro">
<h2>Put the target side in your equipment</h2>
<p><code>adl::arinc615a_target</code> lets a data loader find your equipment, load it and download from it.</p>
</div>
<ul class="icl-points">
<li><h3>You write the equipment part</h3><p>Write one class. It says what the equipment holds, accepts or refuses an operation, and installs a load. The engine runs the protocol.</p></li>
<li><h3>Loads are checked first</h3><p>The engine checks the header file, each file and the Load CRC before it asks you to install a load.</p></li>
<li><h3>Small</h3><p>The engine works in a workspace that you give it, about 80 KB with the defaults. It has no socket, thread, clock or file system.</p></li>
<li><h3>Examples to start from</h3><p>The source has the command <code>adl_target</code>, a target on a desktop, and example targets for Zephyr, FreeRTOS and <a href="../../developers/esp32/">ESP32 boards</a>. In continuous integration, <code>adl_load</code> loads these three examples on simulators.</p></li>
</ul>
<ul class="adl-links"><li><a href="../../developers/arinc615a-target/">The ARINC 615A target</a></li><li><a href="../../developers/target-command/">The command adl_target</a></li></ul>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>Written from the standards, section by section</h2>
<p>The code cites ARINC 665-3 and ARINC 615A-3 by section. Two coverage pages describe each standard, section by section. For each section, they give what the library does and the tests that check it. They also give the decision that the project made where the standard is not clear.</p>
</div>
<ul class="icl-grid">
<li><article class="icl-card"><h3><a href="../../developers/arinc665-coverage/">ARINC 665-3 coverage</a></h3><p>Loads, batches, media sets, lists and check values.</p></article></li>
<li><article class="icl-card"><h3><a href="../../developers/arinc615a-coverage/">ARINC 615A-3 coverage</a></h3><p>TFTP and its options, FIND, the protocol files and the operations.</p></article></li>
<li><article class="icl-card"><h3><a href="../../developers/testing/">Testing</a></h3><p>The test tiers, the golden files, the fuzz harnesses and the coverage gate.</p></article></li>
</ul>
</div></section>

<section class="icl-section icl-cta"><div class="icl-wrap">
<h2>The library in each edition</h2>
<p class="icl-lead">The library is part of the Community edition, free under the GPL. Each edition uses it. Pro adds support for your integration. Enterprise adds the qualification kit.</p>
<div class="icl-actions"><a class="icl-button" href="../../pricing/">Compare editions</a><a href="../../developers/">Developer documentation</a></div>
</div></section>
