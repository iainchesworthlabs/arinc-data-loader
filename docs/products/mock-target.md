---
template: marketing.html
title: Mock Target
title_tag: "Mock Target: an ARINC 615A target in software"
description: The Mock Target answers an ARINC 615A loader over real network sockets, keeps what is uploaded to it, and misbehaves on request, for test benches, demonstrations and continuous integration.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Mock Target</p>
<h1>A target on your desk that fails when you ask it to</h1>
<p class="icl-lead">The Mock Target answers a loader through real network sockets, as this project reads ARINC 615A. It answers FIND and serves Information, Upload and the two Downloads. It keeps what a loader uploads to it. You can set it to wait, refuse, drop, corrupt, abort or go silent.</p>
<div class="icl-actions"><a class="icl-button" href="../../downloads/">Download</a><a class="icl-button icl-button--ghost" href="../../guide/mock-target/">Run the Mock Target</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>A target you can configure</h2>
<p>Give it the identity that a target reports to FIND (hardware ID, type, position, name and manufacturer). Give it the ports that it listens on and a folder for what it stores. It shows the current operation. Its activity log shows each status file and transfer. It also shows the files that it keeps.</p>
</div>
<figure class="adl-shot"><img src="../../images/mock-serving.png" width="1280" height="1320" loading="lazy" alt="The Mock Target serving, with its identity, ports and storage settings, and its activity log."><figcaption>The Mock Target, serving.</figcaption></figure>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-row adl-row--flip">
<div>
<h2>Faults on request</h2>
<p>Each fault shows what a loading process does when a target does not operate correctly. The window shows the number of armed faults. One button turns all of them off.</p>
<ul class="adl-ticks">
<li>Answer WAIT, one time or on each request.</li>
<li>Refuse Information, Upload or one of the two Downloads.</li>
<li>Drop every Nth status file.</li>
<li>Corrupt the files it serves, or send an incorrect check value.</li>
<li>Abort after N status files.</li>
<li>Go silent after the first status file.</li>
</ul>
<p>The command <code>adl_mock</code> is the same target with no window, for a CI job. A scenario file says which fault occurs when, so a run occurs in the same way again. <a href="../../guide/mock-scenarios/">Scenarios for the mock target</a>.</p>
</div>
<figure class="adl-shot"><img src="../../images/mock-faults.png" width="1280" height="1320" loading="lazy" alt="The Mock Target with one fault switched on: Refuse Upload."><figcaption>A fault switched on.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>Independent of the loader it tests</h2>
<p>The Mock Target's file transfer is a second implementation of TFTP. It is separate from the engine's implementation. The two ends of a dialogue share no transfer code. The project's own tests use the same implementation for their simulated target.</p>
</div>
<ul class="icl-points">
<li><h3>Test benches</h3><p>Practise a loading procedure, or train persons in it, with no equipment on the bench.</p></li>
<li><h3>Your own loader</h3><p>Point the loader that you develop at the Mock Target. See the result of each failure.</p></li>
<li><h3>Demonstrations</h3><p>Show the full loading process on one computer, from a media set to a receipt, in about ten minutes.</p></li>
</ul>
<p>The Mock Target is not code for your equipment. For that, the library has <a href="../library/#the-target-side">the target side</a>.</p>
<ul class="adl-links"><li><a href="../../solutions/#test-benches-and-ci">Test benches and CI</a></li><li><a href="../data-loader/">Data Loader</a></li></ul>
</div></section>
