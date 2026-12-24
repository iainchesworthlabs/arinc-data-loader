---
template: marketing.html
title: Media Set Generator
title_tag: "Media Set Generator: build ARINC 665 load packages"
description: The Media Set Generator turns your data and support files into an ARINC 665 load and media set, with its header, lists and check values, and verifies it by reading it back.
---
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Media Set Generator</p>
<h1>Build ARINC 665 load packages from your files</h1>
<p class="icl-lead">Select the files. Give the load and the set their part numbers. Then the generator writes the media set. The set has the header file, the data and support files, the three list files and the check values. After that, the generator reads the set from disk and verifies it.</p>
<div class="icl-actions"><a class="icl-button" href="../../downloads/">Download</a><a class="icl-button icl-button--ghost" href="../../guide/make-a-media-set/">Make a media set</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>A full media set from one form</h2>
<p>The generator requests the selections that you must make, because the standard does not give them. These are, for example, names, part numbers and the check values to use. The generator enforces the others. A set has 1 to 255 members. The generator divides the data files in the members. An optional batch file names the load for each target hardware identifier that you list.</p>
<p>A check value can be an 8-bit, 16-bit or 32-bit CRC, MD5 or SHA-1. You select a check value for each listed file, for the file list itself and for the full load.</p>
</div>
<figure class="adl-shot"><img src="../../images/gen-ready.png" width="1280" height="1200" loading="lazy" alt="The Media Set Generator with its form filled in and the header chip saying READY."><figcaption>The generator, ready to generate.</figcaption></figure>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-row adl-row--flip">
<div>
<h2>Verified before it is written into place</h2>
<p>The generator writes the set to a temporary folder first. Then it reads the set from disk, as the loader does, and verifies each file and check value. Only after this does the generator give the folder its name. Because of this, a full disk or a cancel does not cause an incomplete set. The generator does not overwrite a folder that is there.</p>
<p>The result counts anything that is different from what the standard recommends, and gives the clause.</p>
</div>
<figure class="adl-shot"><img src="../../images/gen-complete.png" width="1280" height="1200" loading="lazy" alt="The Media Set Generator after it wrote and verified a media set."><figcaption>Written and verified.</figcaption></figure>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-row">
<div>
<h2>Mistakes are caught on the form</h2>
<p>The form shows each mistake where it is, before the generator writes anything. A mistake can be a part number in the incorrect form. It can be a file that the generator cannot read. It can also be a name that the standard refuses.</p>
<p><a href="../../guide/make-a-media-set/">Each field, and its rules</a></p>
</div>
<figure class="adl-shot"><img src="../../images/gen-errors.png" width="1280" height="1200" loading="lazy" alt="The Media Set Generator showing errors next to the fields that have them."><figcaption>The generator shows errors adjacent to their fields.</figcaption></figure>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>In your own build</h2>
<p>The generator is a user interface to the <a href="../library/">ADL Library</a>. A build pipeline can make the same media sets with no window. The command <code>adl_make_set</code> makes a set from a description file and reads it back to check it.</p>
<p>A program of your own can use the library. <code>build_media_set</code> accepts a description of the loads and returns the members. The media tree writes the members to a folder.</p>
<p>The package also has the command-line program <code>adl_write_payloads</code>. It writes sample media sets. These include the ARINC 615 and Boeing 777 layouts of the standard's Appendix F. Use the sets to try other loaders.</p>
<ul class="adl-links"><li><a href="../../developers/libraries/">Using the libraries</a></li><li><a href="../../guide/command-line/#adl_make_set">The command adl_make_set</a></li></ul>
</div>
<div>
<h2>Details</h2>
<div class="adl-table"><table>
<tbody>
<tr><th scope="row">Standard</th><td><p>ARINC 665-3: loads, batch files, media sets and their list files.</p></td></tr>
<tr><th scope="row">Members</th><td><p>1 to 255, written as the folder tree that the Data Loader opens.</p></td></tr>
<tr><th scope="row">Check values</th><td><p>None, CRC-8, CRC-16, CRC-32, MD5 or SHA-1.</p></td></tr>
<tr><th scope="row">Systems</th><td><p>Windows, Linux and macOS, in the same package as the loader.</p></td></tr>
</tbody></table></div>
</div>
</div>
</div></section>
