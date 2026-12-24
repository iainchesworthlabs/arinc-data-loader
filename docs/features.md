---
template: marketing.html
title: Features
title_tag: "Features: ARINC Data Loader"
description: What the Data Loader, the Media Set Generator, the Mock Target and the ADL Library do, feature by feature, with a picture of each.
---
<section class="adl-head"><div class="icl-wrap">
<h1>Features</h1>
<p class="icl-lead">This page says what each tool and the library do. Each product has its own page. The guide has each detail.</p>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>Check a media set before anything is sent</h2>
<p>The loader opens a media set as a folder. The loader reads the set to check it. If the loader cannot read the set, it cannot upload the set. If the set does not follow the standard's recommendations, the loader shows a warning and continues. If a file changes on disk after the check, the loader refuses to upload the set until it checks the set again.</p>
<p><a href="../guide/choose-a-media-set/">Select and check a media set</a> in the guide.</p>
</div>
<figure class="adl-shot"><img src="../images/app-media-set-properties.png" width="1280" height="900" loading="lazy" alt="The properties of a media set in the loader: its part number, its load and its files."><figcaption>The properties of a media set, as the loader read it.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-row adl-row--flip">
<div>
<h2>Find a target, or name one</h2>
<p>FIND broadcasts one request on the local network and listens for 3 seconds. It lists a maximum of 64 targets that answer. You can also type the address and the identifier of a target. Then you can use a target that does not answer FIND.</p>
<p><a href="../guide/find-a-target/">Find a target</a> in the guide.</p>
</div>
<figure class="adl-shot"><img src="../images/app-find-results.png" width="1280" height="900" loading="lazy" alt="The loader after a FIND that no target answered: the result says 0 targets answered."><figcaption>FIND on one computer finds nothing. You type the address.</figcaption></figure>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>Information, upload and download</h2>
<p>The loader runs the 3 ARINC 615A operations. Upload sends the loads that you tick, with progress for the full job and for each load. Download works in the 2 ways that the standard describes: you name the files, or the target lists the files and you select. You can abort each operation. Each operation has a log and ends with a receipt.</p>
<p>Downloaded files go into a new folder, <code>DNLD_DATA_&lt;THW_ID_POS&gt;_&lt;number&gt;</code>. The loader does not overwrite a file that is there.</p>
<p><a href="../guide/upload/">Upload</a>, <a href="../guide/download/">Download</a> and <a href="../guide/log-and-receipt/">the log and the receipt</a> in the guide.</p>
</div>
<figure class="adl-shot"><img src="../images/app-upload-receipt.png" width="1280" height="900" loading="lazy" alt="The receipt of an upload: the outcome, how many files the target read, and the time it ended."><figcaption>The receipt of an upload.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-row adl-row--flip">
<div>
<h2>Make a media set</h2>
<p>The generator turns the files that you select into an ARINC 665 load and media set. The set has 1 to 255 members and an optional batch file. The generator writes the folder tree that the loader opens. Then it reads the tree back and verifies it. It writes the tree into place only after that. So a full disk or a cancel does not cause an incomplete set.</p>
<p><a href="../guide/make-a-media-set/">Make a media set</a> in the guide.</p>
</div>
<figure class="adl-shot"><img src="../images/gen-complete.png" width="1280" height="1200" loading="lazy" alt="The media set generator after it wrote and verified a media set."><figcaption>The generator, after it wrote and verified a set.</figcaption></figure>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>A target that misbehaves on request</h2>
<p>The mock target answers FIND, Information, Upload and the two Downloads through real UDP sockets. It keeps what you upload on disk. You can make it ask the loader to wait, refuse an operation, drop status files, send an incorrect check value, abort or go silent. Then you can see what the loader does.</p>
<p>Scenario files make the same faults occur again at the same moments. <a href="../conformance-kit/">The Enterprise conformance kit</a> drives the scenario files of <code>adl_mock</code> and <code>adl_load</code>. <a href="../guide/mock-target/">Run the mock target</a> in the guide.</p>
</div>
<figure class="adl-shot"><img src="../images/mock-faults.png" width="1280" height="1320" loading="lazy" alt="The mock target with one fault switched on: Refuse Upload."><figcaption>The mock target with a fault switched on.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<h2>Also</h2>
<ul class="icl-points">
<li><h3>A target for your equipment</h3><p>The library <code>adl::arinc615a_target</code> is the target side of ARINC 615A. It answers a data loader and checks each load as it arrives. The development package has it, from release 1.0.0-alpha.2. <a href="../developers/arinc615a-target/">The ARINC 615A target</a>.</p></li>
<li><h3>No window needed</h3><p>Each package has command-line programs for a script or a CI job. <code>adl_load</code> loads a target, <code>adl_mock</code> is a mock target and <code>adl_make_set</code> makes a media set. <a href="../guide/command-line/">The command line</a>.</p></li>
<li><h3>Eight languages</h3><p>English, French, Spanish, German, Yiddish, Hebrew, Simplified Chinese and Japanese. Hebrew and Yiddish mirror the full window. Of the translations, 7 are machine drafts. A review by speakers is on the roadmap.</p></li>
<li><h3>Light and dark</h3><p>The programs follow the system's colour scheme. Each status has a symbol, a word and a colour.</p></li>
<li><h3>The libraries</h3><p>A development package holds the headers, the static libraries and a CMake package, <code>adl</code>. Its interfaces are not stable at this time. <a href="../developers/libraries/">How to use the libraries</a>.</p></li>
<li><h3>Tested</h3><p>The tests run on Windows, Linux and macOS in continuous integration. The code that reads bytes from external sources has more than 30 fuzz harnesses. <a href="../developers/testing/">Testing</a> says what each tier covers.</p></li>
</ul>
<p><a href="../products/">Products</a> has a page for each tool and the library. <a href="../assurance/">Assurance</a> says how we verify them.</p>
</div></section>
