---
template: marketing.html
title: Platforms
title_tag: "Platforms: ARINC Data Loader"
description: Where the ADL Library and the tools run, what has run on each platform, and how a port to another operating system is made and checked.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Platforms</p>
<h1>One library, many operating systems</h1>
<p class="icl-lead">Everything that is different between operating systems is behind one platform layer. The tools run on the three desktop systems. The library also runs on real-time operating systems. A port to your system is a folder of implementations. The same conformance suite checks the port.</p>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-table"><table>
<caption>Where each part runs</caption>
<thead><tr><th scope="col">Platform</th><th scope="col">Status</th><th scope="col">What has run</th></tr></thead>
<tbody>
<tr><th scope="row">Windows (x86-64)</th><td><span class="adl-chip adl-chip--ok">Supported</span></td><td><p>The library and the tools. CI builds each change with MSVC without warnings. It tests the release build and a build with AddressSanitizer. For a release, it also packages the programs and starts them from the package.</p></td></tr>
<tr><th scope="row">Linux (x86-64)</th><td><span class="adl-chip adl-chip--ok">Supported</span></td><td><p>The library and the tools. CI builds each change with GCC and Clang without warnings. It runs the tests with AddressSanitizer, UBSan and ThreadSanitizer, and it applies the coverage gate. For a release, it also packages the programs.</p></td></tr>
<tr><th scope="row">macOS (Apple silicon)</th><td><span class="adl-chip adl-chip--ok">Supported</span></td><td><p>The library and the tools, macOS 14.4 or newer. CI builds each change with AppleClang without warnings and tests the release build. For a release, it also packages the programs.</p></td></tr>
<tr><th scope="row">FreeRTOS</th><td><span class="adl-chip adl-chip--exp">Experimental</span></td><td><p>The library and an example ARINC 615A target, on FreeRTOS-Kernel V11.2.0 with lwIP 2.2.1 and littlefs. CI runs the platform conformance suite and the ARINC 615A engine tests, 231 test cases, on the kernel's POSIX simulator port. Then CI builds the example target, and the data loader loads it through a network interface.</p></td></tr>
<tr><th scope="row">Zephyr</th><td><span class="adl-chip adl-chip--exp">Experimental</span></td><td><p>The library and an example ARINC 615A target, on Zephyr 4.4.2 with its own network stack and littlefs. CI runs the same 231 test cases on <code>native_sim</code> and on a Cortex-A9 in QEMU, with the Zephyr SDK's own toolchain. A smoke program runs on a Cortex-M3 with no exceptions or RTTI. CI also builds the example target, and the data loader loads it. The loader of <a href="../assurance/#independent-implementation">an independent implementation</a> loaded it too.</p></td></tr>
<tr><th scope="row">ESP32-S3, ESP32-P4 (ESP-IDF)</th><td><span class="adl-chip adl-chip--exp">Experimental</span></td><td><p>An ESP-IDF component with the library, and an example ARINC 615A target that writes its firmware to flash, on ESP-IDF v6.1. CI builds the example for the two chips. Then the data loader loads an ESP32-S3 in Espressif's emulator. A different project loaded one ESP32-S3 board, one time. Nothing has loaded an ESP32-P4. See <a href="../developers/esp32/">An ESP32 board as a target</a>.</p></td></tr>
<tr><th scope="row">QNX Neutrino</th><td><span class="adl-chip adl-chip--port">Port written</span></td><td><p>We wrote the platform layer. It reuses the POSIX code. The Enterprise target example for QNX builds with QNX SDP 8.0. In a virtual machine, a data loader found that target, read its configuration, uploaded a load and downloaded a file. Nothing has run on a board.</p></td></tr>
<tr><th scope="row">Green Hills INTEGRITY 5.0.8</th><td><span class="adl-chip adl-chip--port">Port written</span></td><td><p>We wrote the platform layer. We have not done its first build with a Green Hills toolchain at this time.</p></td></tr>
<tr><th scope="row">Green Hills INTEGRITY-178B</th><td><span class="adl-chip adl-chip--port">Port written</span></td><td><p>We wrote the platform layer for the 178B profile. It does not include two things on purpose: the start of a thread at run time, and the file system. We have not done its first build at this time.</p></td></tr>
<tr><th scope="row">VxWorks</th><td><span class="adl-chip adl-chip--port">Port written</span></td><td><p>The Enterprise target example for VxWorks has a port of its own. It builds with the VxWorks SDK for the Raspberry Pi 4. It did not run. The build of this repository continues to refuse VxWorks and gives an explanation.</p></td></tr>
</tbody></table></div>
<p class="icl-muted"><strong>Supported:</strong> CI builds and tests each change, and we release the port. <strong>Experimental:</strong> CI builds the port, and the test suite passes on a simulator. For the ESP32, CI loads the example target in an emulator and does not run the suite. <strong>Port written:</strong> the code is there, and the build refuses it unless you request it. The VxWorks code is in the Enterprise target example, and the build of this repository refuses VxWorks always. <strong>Planned:</strong> there is no code at this time. A port moves up only when it completes the step before. For the detail, see <a href="../guide/what-has-been-checked/#operating-systems-and-rtos-ports">What has been checked</a>.</p>
</div></section>

<section class="icl-section" id="example-targets"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>A target on your RTOS</h2>
<p>The ADL Library has the equipment side of ARINC 615A too, in <code>adl::arinc615a_target</code>. A target answers FIND and does the Information, Upload and Download operations. It checks each load against its header file and Load CRC while the load arrives. Then it asks your application to install the load.</p>
</div>
<div>
<h2>Three examples to start from</h2>
<p>The repository has an example target for Zephyr, one for FreeRTOS and one for ESP32 boards. Each one is a complete program that you can build and change. CI loads each one with <code>adl_load</code>. For Zephyr and FreeRTOS, it does FIND, three uploads, Information and the two types of download. For the ESP32, it does FIND, Information and uploads, with incorrect images and a power cut.</p>
<ul class="adl-links"><li><a href="../developers/arinc615a-target/">The ARINC 615A target</a></li><li><a href="../developers/esp32/">An ESP32 board as a target</a></li></ul>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>What a platform must give</h2>
<p>The platform layer has four areas of interfaces. A port implements each area for its system, in its own folder. CMake selects the system. The code has no <code>#ifdef</code>. A check makes sure that the count stays at zero.</p>
<ul class="adl-ticks">
<li><strong>Files and storage:</strong> The port reads and writes files and folders, or says that the system has none.</li>
<li><strong>Memory:</strong> The port gives an arena and a pool, with sizes that it sets at the start.</li>
<li><strong>Threads, priority and time:</strong> The port gives threads at named priorities, locks, semaphores and a monotonic clock.</li>
<li><strong>Networking and messages:</strong> The port gives UDP sockets over IPv4 and message queues.</li>
</ul>
</div>
<div>
<h2>How a port is checked</h2>
<p>The conformance suite uses only the interfaces. It runs each check against the real implementation of the port and against the fake platform. Because of this, the real implementation and the fake platform must pass the same checks. Then the ARINC 615A engine tests run on the port. They use the same sources that the desktop systems run.</p>
<ol class="adl-steps">
<li><h3>Write it</h3><p>Implement the interfaces in a new folder. If the system is POSIX, reuse the POSIX code.</p></li>
<li><h3>Run the suite</h3><p>Build the conformance suite and the engine tests for the system. Run them on a simulator or a board. The Enterprise platform pack has a tool, <code>adl_platform</code>, for this step. It builds the suite for your port with your toolchain, runs it with a run-prefix that you give, and writes a report of what ran.</p></li>
<li><h3>Change its status</h3><p>After CI runs the suite on a simulator, the status changes to Experimental. After the suite runs on the target, the status changes to Supported.</p></li>
</ol>
</div>
</div>
<ul class="adl-links"><li><a href="../developers/platform-abstraction/">Platform abstraction</a></li><li><a href="../developers/platform-isolation/">Platform isolation</a></li><li><a href="../developers/building/">Building</a></li></ul>
</div></section>

<section class="icl-section" id="the-platform-pack"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>The platform pack</h2>
<p>The Enterprise platform pack is a tool, <code>adl_platform</code>, for the work around a port. <code>check</code> reads your port folder against a checkout of this repository and says what the build will refuse. <code>new</code> writes the start of a port outside the checkout. <code>run</code> configures, builds and runs the platform suite for your port with your toolchain, and writes a report. If the tests must run on a board or in a simulator, <code>run</code> uses a run-prefix. FreeRTOS and Zephyr build their tests from a project of their own, and <code>run</code> can build that project.</p>
<p>This is one run on the Windows platform of this repository. It used commit <code>3de348d</code>, Windows 11, MSVC 19.51, Ninja and CMake 4.4, in a Debug build. <code>check</code> found 0 errors and 0 warnings. <code>run</code> exited with 0 and the suite passed 79 of 79. It took 78.8 seconds in all. The run folder has <code>report.txt</code>, <code>report.json</code>, <code>summary.json</code>, <code>junit.xml</code>, <code>events.jsonl</code>, the CTest list and results, and a log for each stage. A run with no run-prefix, as this one, runs the tests on the computer that built them.</p>
</div>
<div>
<pre class="adl-code"><code>Tests: 79 selected: 79 passed, 0 failed,
0 timed out, 0 skipped, 0 not run.

STAGE      RESULT       SECONDS
check      ok           0.000
configure  ok           35.071
build      ok           11.738
list       ok           1.066
test       ok           29.998</code></pre>
<p>The report lists the configure, build and run steps, and what each test did on that system and toolchain. The report names a skipped test as skipped.</p>
<ul class="adl-links"><li><a href="../pricing/">Compare editions</a></li><li><a href="../developers/building/">Building a port from a different directory</a></li></ul>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint icl-cta"><div class="icl-wrap">
<h2>Your operating system is not listed?</h2>
<p class="icl-lead">The platform layer is the only part that changes. Tell us which system and toolchain you use. The Enterprise platform pack checks a port and runs the platform suite on your toolchain.</p>
<!-- OWNER DECISION: whether a port to a customer's platform is offered, in which edition, and on what terms. The platform pack tool (adl_platform) is built. A customer's licence names it by platform, as enterprise.platform.<name>. -->
<div class="icl-actions"><a class="icl-button" href="../support/#talk-to-us">Talk to us</a><a href="../developers/platform-abstraction/#adding-a-port">Adding a port</a></div>
</div></section>
