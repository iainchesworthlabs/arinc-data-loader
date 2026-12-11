---
template: marketing.html
title: Downloads
title_tag: "Downloads: ARINC Data Loader"
description: Download the ARINC Data Loader programs for Windows, Linux and macOS, the development package of the ADL Library, and the source, and check what you downloaded.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Downloads</p>
<h1>Download ARINC Data Loader</h1>
<p class="icl-lead">Each release has a portable package of the programs for each desktop system and a development package of the library. It also has the files to check the packages. These packages are the Community edition. They are free. The latest release is 1.0.0-alpha.1, a preliminary release.</p>
<div class="icl-actions"><a class="icl-button" href="https://github.com/iainchesworthlabs/arinc-data-loader/releases/latest">Get the latest release</a><a class="icl-button icl-button--ghost" href="../whats-new/">Release notes</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<h2>The programs</h2>
<p>Each package has the Data Loader, the Media Set Generator and the Mock Target. It also has 5 command-line programs: <code>adl_load</code>, <code>adl_mock</code>, <code>adl_make_set</code>, <code>adl_licence</code> and <code>adl_write_payloads</code>. The package has the Qt files that the programs need. You do not need to install anything first. Unpack the package. Start a program.</p>
<div class="adl-table"><table>
<thead><tr><th scope="col">System</th><th scope="col">Package</th><th scope="col">To start</th></tr></thead>
<tbody>
<tr><th scope="row">Windows (x86-64)</th><td><code>arinc-data-loader-&lt;version&gt;-windows-x86_64-testsigned.zip</code></td><td><p>Unpack the folder. Start <code>adl_app.exe</code>.</p></td></tr>
<tr><th scope="row">Linux (x86-64)</th><td><code>arinc-data-loader-&lt;version&gt;-linux-x86_64.tar.gz</code></td><td><p>Unpack the archive. Run <code>bin/adl_app</code>. The archive has launcher files and icons.</p></td></tr>
<tr><th scope="row">macOS 14.4 or later (Apple silicon)</th><td><code>arinc-data-loader-&lt;version&gt;-macos-arm64.dmg</code></td><td><p>Open the disk image. Drag the applications to Applications.</p></td></tr>
</tbody></table></div>
<p>A test certificate signs the programs for Windows. For this reason, the name of that package ends in <code>-testsigned</code>.</p>
<ul class="adl-links"><li><a href="../guide/installing/">Installing and starting</a></li><li><a href="../guide/demonstration/">The ten-minute demonstration</a></li></ul>
</div></section>

<section class="icl-section" id="the-development-package"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>The development package</h2>
<p>The package has the headers, the static libraries and the <code>adl</code> CMake package of the ADL Library, for Windows, Linux and macOS. It needs no Qt. A program that you build with it needs nothing beside it when it runs.</p>
<p>The name of the package is <code>arinc-data-loader-dev-&lt;version&gt;-&lt;system&gt;-&lt;arch&gt;</code>. Give its folder to CMake as the prefix path.</p>
<p>The target library, <code>adl::arinc615a_target</code>, is newer than the latest release. To use it now, build it from the source.</p>
<ul class="adl-links"><li><a href="../products/library/">ADL Library</a></li><li><a href="../developers/libraries/">Using the libraries</a></li></ul>
</div>
<div>
<h2>The source</h2>
<p>The source of the free programs and libraries is on GitHub, under the GPL. Every edition uses it. Build the source with CMake and a C++23 compiler. The FreeRTOS and Zephyr ports use build projects of their own. The command <code>adl_target</code> and the example targets are in the source only.</p>
<pre class="adl-code"><code>git clone https://github.com/iainchesworthlabs/arinc-data-loader
cd arinc-data-loader
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release</code></pre>
<ul class="adl-links"><li><a href="https://github.com/iainchesworthlabs/arinc-data-loader">Source on GitHub</a></li><li><a href="../developers/building/">Building</a></li></ul>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>Check what you downloaded</h2>
<p><code>SHA512SUMS</code> lists every file of a release. Every file has a signature from the release key. Every file also has a build attestation. The attestation says that GitHub's runner built the file from this repository. Each release also has a software bill of materials, in SPDX and CycloneDX.</p>
<ul class="adl-links"><li><a href="../guide/verifying-releases/">Verifying a release</a></li></ul>
</div>
<div>
<h2>What the programs need</h2>
<ul class="adl-ticks">
<li>The programs need Windows (x86-64), Linux (x86-64) or macOS 14.4 or later on Apple silicon.</li>
<li>For a target, they need a network path to it that carries UDP over IPv4.</li>
<li>The packages do not have a signature for an operating system's store. So Windows and macOS can show a warning the first time a program starts. <a href="../guide/installing/">Installing</a> says what to do.</li>
</ul>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint" id="pro-and-enterprise"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>The Pro and Enterprise tools</h2>
<p>The Pro and Enterprise tools are programs of their own. They are not in the public release. They come in one package for each system, as a <code>.zip</code> for Windows or a <code>.tar.gz</code> for Linux, after a quote or a trial. The package has the tools, a bill of materials, the notices, the terms and the Pro guide. It does not have the licence. The licence is a separate file.</p>
<p>The tools drive the free <code>adl_load</code>, <code>adl_mock</code> and <code>adl_make_set</code>. The package includes these programs and <code>adl_licence</code>, with their licence and their source. The note that comes with the package names the release that they come from.</p>
<p>Community, Pro and Enterprise use the same free programs. A licence file adds nothing to them.</p>
</div>
<div>
<h2>Check the package</h2>
<p>The note that comes with a package gives the commands for your system. They are the same steps as for a public release:</p>
<ol class="adl-steps">
<li><h3>The signature</h3><p>Check the signature of the checksum file with the public key. Compare the key's fingerprint, character by character, with the one in your quote and the one on this site. Do not take it from the package. <a href="../guide/verifying-releases/">Verifying a release</a> shows how.</p></li>
<li><h3>The checksum</h3><p>Check the checksum of the package against that file.</p></li>
<li><h3>The tool starts</h3><p>Run <code>--version</code> on a tool. It prints the tool, its version and the version of its events.</p></li>
</ol>
<p>The signature and the checksum show that the file is the one that we signed.</p>
</div>
</div>
<ul class="adl-links"><li><a href="../guide/verifying-releases/">Verifying releases</a></li><li><a href="../pricing/">Compare editions</a></li></ul>
</div></section>

<section class="icl-section icl-cta"><div class="icl-wrap">
<h2>Need support or a licence?</h2>
<p class="icl-lead">Pro and Enterprise add support, a licence file and the paid tools. <a href="../support/#licences-for-pro-and-enterprise">Licences</a> says how you get a licence.</p>
<div class="icl-actions"><a class="icl-button" href="../pricing/">Compare editions</a><a href="../support/#talk-to-us">Talk to us</a></div>
</div></section>
