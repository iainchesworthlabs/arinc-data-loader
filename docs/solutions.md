---
template: marketing.html
title: Solutions
title_tag: "Solutions: ARINC Data Loader"
description: How makers of loader hardware, suppliers of loadable software, test labs and certification projects use the ADL Library and the tools.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Solutions</p>
<h1>Where ARINC Data Loader fits in your work</h1>
<p class="icl-lead">Four jobs, and the parts of the product each one uses.</p>
<ul class="adl-uses"><li><a href="#build-a-data-loader">Build a data loader</a></li><li><a href="#package-loadable-software">Package loadable software</a></li><li><a href="#test-benches-and-ci">Test benches and CI</a></li><li><a href="#certification-projects">Certification projects</a></li></ul>
</div></section>

<section class="icl-section icl-section--tint adl-solution" id="build-a-data-loader"><div class="icl-wrap">
<div class="adl-two">
<div>
<p class="adl-kicker">For makers of ground support equipment and loader hardware</p>
<h2>Build a data loader</h2>
<p>Put the ARINC 615A side of the loader in your own product. Your team then writes the user interface, the hardware support and the workflow. Your team does not write the protocol.</p>
<ul class="adl-ticks">
<li>The engine runs FIND, Information, Upload and the two Downloads, with the time-outs, retries and aborts of the standard.</li>
<li>It holds no socket, thread or clock. It fits a desktop program, a portable loader on an RTOS, or a network stack of your own.</li>
<li>The runner drives a full operation over UDP when you want it to.</li>
<li>The ARINC 665 code checks each media set before your product sends it.</li>
<li>Do you make the equipment that is loaded? The library has the target side too, with example targets for Zephyr, FreeRTOS and ESP32 boards. <a href="../products/library/#the-target-side">The target side</a>.</li>
<li>Enterprise adds a platform pack, which checks a port and runs the platform suite on your toolchain. It also adds platform and target-side work on your system, by agreement.</li>
</ul>
<ul class="adl-uses"><li><a href="../products/library/">ADL Library</a></li><li><a href="../platforms/">Platforms</a></li><li><a href="../products/mock-target/">Mock Target</a></li></ul>
</div>
<figure class="adl-shot"><img src="../images/app-workbench-ready.png" width="1280" height="900" loading="lazy" alt="The Data Loader with a media set checked and a target named, ready to upload."><figcaption>The Data Loader is one loader that uses the library.</figcaption></figure>
</div>
</div></section>

<section class="icl-section adl-solution" id="package-loadable-software"><div class="icl-wrap">
<div class="adl-two">
<div>
<p class="adl-kicker">For suppliers of avionics software</p>
<h2>Package loadable software</h2>
<p>Supply each software part as an ARINC 665 media set. The set has the header file, the data and support files, the lists and the check values. The files are in the structure that a loader must have.</p>
<ul class="adl-ticks">
<li>The Media Set Generator builds a set from a form. It verifies the set by reading it from disk.</li>
<li>The command <code>adl_make_set</code> does the same in your build pipeline, with no window. It uses a description file.</li>
<li>Before you send the set, the check reports each place where the set is different from the standard's recommendations, with the clause.</li>
<li>You get sample sets, which include the ARINC 615 and Boeing 777 layouts of Appendix F. Use the sets to try a loader.</li>
<li>Pro adds a media set pipeline for batches of sets from one table, for comparison and for manifests.</li>
</ul>
<ul class="adl-uses"><li><a href="../products/media-set-generator/">Media Set Generator</a></li><li><a href="../products/library/">ADL Library</a></li></ul>
</div>
<figure class="adl-shot"><img src="../images/gen-complete.png" width="1280" height="1200" loading="lazy" alt="The Media Set Generator after it wrote and verified a media set."><figcaption>A media set, written and verified.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint adl-solution" id="test-benches-and-ci"><div class="icl-wrap">
<div class="adl-two">
<div>
<p class="adl-kicker">For test labs and integrators</p>
<h2>Test benches and CI</h2>
<p>Test a loading process without the equipment. Use a target that has eight types of faults when you tell it. Run the same operations again in continuous integration.</p>
<ul class="adl-ticks">
<li>The Mock Target answers through real sockets. It waits, refuses, drops, corrupts, aborts or goes silent when you tell it to.</li>
<li>The Data Loader gives a log and a receipt for each operation. You can use them to compare runs.</li>
<li>In a script or a CI job, <code>adl_load</code> and <code>adl_mock</code> do the same with no window. A scenario file repeats the same faults.</li>
<li>In your own tests, the library's fake platform runs full operations with no network. Time in the fake platform moves only when the test tells it to move. Because of this, a failure repeats each time.</li>
<li>Pro adds rig automation, kept records and a rack of simulated targets with repeatable fault scenarios.</li>
</ul>
<ul class="adl-uses"><li><a href="../products/mock-target/">Mock Target</a></li><li><a href="../products/data-loader/">Data Loader</a></li><li><a href="../developers/testing/">Testing</a></li></ul>
</div>
<figure class="adl-shot"><img src="../images/mock-faults.png" width="1280" height="1320" loading="lazy" alt="The Mock Target with one fault switched on: Refuse Upload."><figcaption>A fault switched on in the Mock Target.</figcaption></figure>
</div>
</div></section>

<section class="icl-section adl-solution" id="certification-projects"><div class="icl-wrap">
<div class="adl-two">
<div>
<p class="adl-kicker">For programmes that assess their tools</p>
<h2>Certification projects</h2>
<p>A project that uses a tool to prepare, check or load software decides whether to assess the tool, and at what level. The evidence for that assessment is about the tool. It says what the tool is for, how its maker made and checked it, and what errors it can make.</p>
<ul class="adl-ticks">
<li>The qualification kit of the Enterprise edition collects that evidence for each supported version.</li>
<li>Much of it comes from records that the project keeps. These are the tests and their results, the coverage pages, the build records and the signed releases.</li>
<li>Your project keeps its own part. This is the plan, the level, the assessment in your environment, and the contact with your authority.</li>
</ul>
<ul class="adl-uses"><li><a href="../qualification-kit/">Qualification kit</a></li><li><a href="../assurance/">How it is verified</a></li><li><a href="../pricing/">Enterprise</a></li></ul>
</div>
<ul class="adl-stats">
<li><strong>1,300+</strong><span>test cases</span></li>
<li><strong>30+</strong><span>fuzz harnesses</span></li>
<li><strong>2</strong><span>standards traced section by section</span></li>
</ul>
</div>
</div></section>

<section class="icl-section icl-section--tint icl-cta"><div class="icl-wrap">
<h2>Not sure which fits?</h2>
<p class="icl-lead">Tell us what you load and what you load it onto.</p>
<div class="icl-actions"><a class="icl-button" href="../support/#talk-to-us">Talk to us</a><a href="../pricing/">Compare editions</a></div>
</div></section>
