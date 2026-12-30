---
# The list of files, the version and the date come from the newest release (tools/docs/release/, written by
# tools/docs/refresh_release.py), through the releases: markers of tools/docs/site_release_hook.py. Nothing here is typed by hand
# that a release changes (docs/ci.md, "Release data for the Downloads page").
template: marketing.html
title: Downloads
title_tag: "Downloads: ARINC Data Loader"
description: Download the ARINC Data Loader programs for Windows, Linux and macOS, the development package of the ADL Library, and the source, and check what you downloaded.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Downloads</p>
<h1>Download ARINC Data Loader</h1>
<p class="icl-lead">Each release has a portable package of the programs for each desktop system and a development package of the library. It also has the files to check the packages. These packages are the Community edition. They are free.</p>
<p class="icl-lead">The newest release is version <!-- releases:version -->, published on <!-- releases:date -->. It is a <!-- releases:kind -->.</p>
<div class="icl-actions"><a class="icl-button" href="#the-files">Select a file</a><a class="icl-button icl-button--ghost" href="<!-- releases:url -->">Every file of <!-- releases:tag --> on GitHub</a><a class="icl-button icl-button--ghost" href="../whats-new/">Release notes</a></div>
</div></section>

<section class="icl-section icl-section--tint" id="the-files"><div class="icl-wrap">
<h2>The files of the newest release</h2>
<p>Each file comes from the project's releases on GitHub, and each link goes straight to the file. Each file has a signature, and a checksum file lists them all, so you can <a href="#verify">check what you downloaded</a>.</p>
<!-- releases:downloads -->
<p>The release has more files than these: the software bills of materials of the Qt modules. They are on <a href="<!-- releases:url -->">the release at GitHub</a>.</p>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<h2>The programs</h2>
<p>Each package has the Data Loader, the Media Set Generator and the Mock Target. It also has 5 command-line programs: <code>adl_load</code>, <code>adl_mock</code>, <code>adl_make_set</code>, <code>adl_licence</code> and <code>adl_write_payloads</code>. The package has the Qt files that the programs use. From 1.0.0-rc.2, Windows and Linux also have installers with the same programs.</p>
<div class="adl-table"><table>
<thead><tr><th scope="col">System</th><th scope="col">To start</th></tr></thead>
<tbody>
<tr><th scope="row">Windows (x86-64)</th><td><p>Run the installer. Then open ARINC Data Loader from the Start menu. Or unpack the zip and start <code>adl_app.exe</code>.</p></td></tr>
<tr><th scope="row">Linux (x86-64)</th><td><p>Install the <code>.deb</code> or the <code>.rpm</code>. Then run <code>adl_app</code>. Or unpack the archive and run <code>bin/adl_app</code>.</p></td></tr>
<tr><th scope="row">macOS 14.4 or later (Apple silicon)</th><td><p>Open the disk image. Drag the applications to Applications.</p></td></tr>
</tbody></table></div>
<p>A test certificate signs the programs for Windows. For this reason, the names of the installer and the zip end in <code>-testsigned</code>.</p>
<ul class="adl-links"><li><a href="../guide/installing/">Installing and starting</a></li><li><a href="../guide/demonstration/">The ten-minute demonstration</a></li></ul>
</div></section>

<section class="icl-section icl-section--tint" id="the-development-package"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>The development package</h2>
<p>The package has the headers, the static libraries and the <code>adl</code> CMake package of the ADL Library, for Windows, Linux and macOS. It does not use Qt. A program that you build with it uses no other files when it runs.</p>
<p>Its files are in the list <a href="#the-files">above</a>. Unpack the package, and give its folder to CMake as the prefix path.</p>
<p>The package has the two sides of ARINC 615A. The target library is <code>adl::arinc615a_target</code>. Release 1.0.0-alpha.2 was the first release that had it.</p>
<ul class="adl-links"><li><a href="../products/library/">ADL Library</a></li><li><a href="../developers/libraries/">How to use the libraries</a></li></ul>
</div>
<div>
<h2>The source</h2>
<p>The source of the Community edition is on GitHub, under the GPL. Each edition uses it. Build the source with CMake and a C++23 compiler. The FreeRTOS and Zephyr ports use build projects of their own. The command <code>adl_target</code> and the example targets are in the source only.</p>
<pre class="adl-code"><code>git clone https://github.com/iainchesworthlabs/arinc-data-loader
cd arinc-data-loader
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release</code></pre>
<ul class="adl-links"><li><a href="https://github.com/iainchesworthlabs/arinc-data-loader">Source on GitHub</a></li><li><a href="../developers/building/">Building</a></li></ul>
</div>
</div>
</div></section>

<section class="icl-section" id="verify"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>How to verify a download</h2>
<p>Each file has a signature adjacent to it. The signature has the same name with <code>.asc</code> added. <code>SHA512SUMS</code> lists a checksum for each file, and it has a signature too. Each file of a package also has a build attestation. The attestation says that GitHub's runner built the file from this repository. Each release also has a software bill of materials, in SPDX and CycloneDX.</p>
<p>The key is not on a keyserver. A key that arrives with a download proves nothing by itself.</p>
<ol class="adl-steps">
<li><h3>Get the release key</h3><p>Download <a href="../signing-key.asc">the public key</a> from this site, and import it into GnuPG.</p></li>
<li><h3>Compare the fingerprint</h3><p>Compare the fingerprint with the one below and with the one in <a href="https://github.com/iainchesworthlabs/arinc-data-loader/blob/develop/SECURITY.md"><code>SECURITY.md</code></a> on GitHub.</p></li>
<li><h3>Check the signature</h3><p>Put the file and its <code>.asc</code> file in one folder. Ask GnuPG to check the file against its signature.</p></li>
<li><h3>Or check the checksums</h3><p>Check <code>SHA512SUMS</code> with its signature. Then check your file against <code>SHA512SUMS</code>.</p></li>
</ol>
</div>
<div>
<pre class="adl-code"><code>gpg --import signing-key.asc
gpg --fingerprint FD13CB8CAC8316648CD974D08149254C41894DBE
gpg --verify FILE.asc FILE

gpg --verify SHA512SUMS.asc SHA512SUMS
sha512sum --check --ignore-missing SHA512SUMS
gh attestation verify FILE --repo iainchesworthlabs/arinc-data-loader</code></pre>
<p>Put the name of the file you downloaded in place of <code>FILE</code>. The release key is <code>Iain Chesworth Labs Releases</code>. It is an Ed25519 key, and it expires on 21 October 2028. Its fingerprint is <code>FD13 CB8C AC83 1664 8CD9 74D0 8149 254C 4189 4DBE</code>. If the fingerprint is different, the key did not sign a release of this project.</p>
<ul class="adl-links"><li><a href="../guide/verifying-releases/">Verifying a release</a></li></ul>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<h2>What the programs need</h2>
<ul class="adl-ticks">
<li>The programs need Windows (x86-64), Linux (x86-64) or macOS 14.4 or newer on Apple silicon.</li>
<li>On Linux, they must have glibc 2.38 and the C++ library of GCC 13, or newer versions of the two. Ubuntu 22.04 is too old.</li>
<li>For a target, they must have a network path to it for UDP over IPv4.</li>
<li>The packages do not have a signature for an operating system's store. So Windows and macOS can show a warning the first time a program starts. <a href="../guide/installing/">Installing</a> says what to do.</li>
</ul>
</div></section>

<section class="icl-section" id="pro-and-enterprise"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>The Pro and Enterprise tools</h2>
<p>The Pro and Enterprise tools are programs of their own. They are not in the Community release. They come in one package for each system, as a <code>.zip</code> for Windows or a <code>.tar.gz</code> for Linux, after a quote or a trial. The package has the tools, a bill of materials, the notices, the terms and the Pro guide. It does not have the licence. The licence is a separate file.</p>
<p>The tools drive the Community programs <code>adl_load</code>, <code>adl_mock</code> and <code>adl_make_set</code>. The package includes these programs and <code>adl_licence</code>, with their licence and their source. The note that comes with the package names the release that they come from.</p>
<p>The 3 editions use the same Community programs. A licence file adds nothing to them.</p>
</div>
<div>
<h2>Check the package</h2>
<p>The note that comes with a package gives the commands for your system. They are the same steps as for a Community release:</p>
<ol class="adl-steps">
<li><h3>The signature</h3><p>Check the signature of the checksum file with the public key. Compare the key's fingerprint, character by character, with the one in your quote and the one on this site. Do not get it from the package. <a href="../guide/verifying-releases/">Verifying a release</a> shows how.</p></li>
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
