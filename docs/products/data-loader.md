---
template: marketing.html
title: Data Loader
title_tag: "Data Loader: an ARINC 615A loader for Windows, Linux and macOS"
description: The Data Loader checks an ARINC 665 media set, finds ARINC 615A targets, reads their information, uploads loads and downloads files, with a log and a receipt for every operation.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Data Loader</p>
<h1>Load targets through Ethernet, with a record of each step</h1>
<p class="icl-lead">A desktop ARINC 615A data loader for Windows, Linux and macOS. It checks the media set first. Then it finds the target, reads it, uploads to it and downloads from it.</p>
<div class="icl-actions"><a class="icl-button" href="../../downloads/">Download</a><a class="icl-button icl-button--ghost" href="../../guide/loader/">The loader, screen by screen</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>Check the media set before anything is sent</h2>
<p>The loader opens a media set as a folder and reads it. The reading is the check. The loader cannot upload a set that it cannot read. If a set is different from what the standard recommends, the loader shows each finding with its clause and continues. If a file changes on disk after the check, the loader must have a new check before it uploads the set.</p>
<p><a href="../../guide/choose-a-media-set/">Select and check a media set</a></p>
</div>
<figure class="adl-shot"><img src="../../images/app-set-warnings.png" width="1280" height="900" loading="lazy" alt="The loader showing a media set that has findings: each one names the clause of the standard."><figcaption>A media set with findings, each with its clause.</figcaption></figure>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-row adl-row--flip">
<div>
<h2>Find a target, or name one</h2>
<p>FIND broadcasts one request on the local network. It listens for three seconds and lists the targets that answer, a maximum of 64. You can also name a target by its address and identifier. With this method, you can communicate with a target that does not answer FIND or is behind a router.</p>
<p><a href="../../guide/find-a-target/">Find a target</a></p>
</div>
<figure class="adl-shot"><img src="../../images/app-information.png" width="1280" height="900" loading="lazy" alt="The loader after an Information operation on a target."><figcaption>What a target holds, from the Information operation.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>Upload and download</h2>
<p>Upload sends the loads that you tick, with progress for the full job and for each load. Download works in the two ways that the standard describes. In the first way (media defined), you name the files. In the second way (operator defined), the target lists the files and you select. The loader puts downloaded files in a new folder for each operation and does not overwrite a file that is there. You can abort each operation.</p>
<p><a href="../../guide/upload/">Upload</a> and <a href="../../guide/download/">Download</a></p>
</div>
<figure class="adl-shot"><img src="../../images/app-upload-running.png" width="1280" height="900" loading="lazy" alt="An upload in progress: the progress of the whole job and of the load."><figcaption>An upload in progress.</figcaption></figure>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-row adl-row--flip">
<div>
<h2>A log and a receipt for each operation</h2>
<p>Each operation has an activity log that you can copy. Each operation ends with a receipt. The receipt gives COMPLETE or FAILED, what the target did, and the time that the operation ended. A failure says what the problem was. If the loader knows what to do next, the failure also says that.</p>
<p><a href="../../guide/log-and-receipt/">The log, the receipt and failures</a></p>
</div>
<figure class="adl-shot"><img src="../../images/app-upload-receipt.png" width="1280" height="900" loading="lazy" alt="The receipt of an upload: the outcome, how many files the target read, and the time it ended."><figcaption>The receipt of an upload.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<h2>Details</h2>
<div class="adl-table"><table>
<tbody>
<tr><th scope="row">Standards</th><td><p>ARINC 615A-3 for the loading protocol, over TFTP (RFC 1350, with the options of RFCs 2347 to 2349). ARINC 665-3 for the media set.</p></td></tr>
<tr><th scope="row">Operations</th><td><p>FIND, Information, Upload, and Download media defined and operator defined, each with an abort.</p></td></tr>
<tr><th scope="row">Without a window</th><td><p>The command <code>adl_load</code> runs the same operations from a script or a CI job. It is in the same package. <a href="../../developers/load-command/">The command adl_load</a>.</p></td></tr>
<tr><th scope="row">Network</th><td><p>UDP over IPv4. Requests go to port 59 of the target. FIND uses port 1001.</p></td></tr>
<tr><th scope="row">Systems</th><td><p>Windows (x86-64), Linux (x86-64), macOS 14.4 or later (Apple silicon). Each system has a portable package. From 1.0.0-rc.2, Windows also has an installer, and Linux has a <code>.deb</code> and an <code>.rpm</code>.</p></td></tr>
<tr><th scope="row">Languages</th><td><p>English, French, Spanish, German, Yiddish, Hebrew, Simplified Chinese and Japanese. Hebrew and Yiddish mirror the full window.</p></td></tr>
<tr><th scope="row">Use</th><td><p>Light and dark themes. The loader uses the theme of the system. You can use the loader without a mouse. The loader shows a status with a symbol and a word, and also with colour.</p></td></tr>
<tr><th scope="row">Built on</th><td><p>The <a href="../library/">ADL Library</a>. The loader uses the same ARINC 615A engine and ARINC 665 code that you can build into your own tools.</p></td></tr>
</tbody></table></div>
<ul class="adl-links"><li><a href="../media-set-generator/">Media Set Generator</a></li><li><a href="../mock-target/">Mock Target</a></li><li><a href="../../pricing/">Editions</a></li></ul>
</div></section>
