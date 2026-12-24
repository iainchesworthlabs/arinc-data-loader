---
template: marketing.html
title: Qualification kit
title_tag: "Qualification kit: ARINC Data Loader for DO-178C projects"
description: The qualification kit of the Enterprise edition is the evidence a DO-178C project needs to assess ARINC Data Loader as a tool under DO-330, for each supported version.
---
<!-- OWNER DECISION: the generator is built (adl_qualkit, in the private repository; docs/plan/assurance-data-pack.md). The items for people
     are templates. Drafts of them are in docs/plan/assurance-drafts, and no person has reviewed the drafts. We have shown nothing in the kit to an assessor. We have not checked the plan's statements about the standards
     against the documents. We have not decided the levels, the price, the delivery, the authors and reviewers of the items, and the independence that we offer. This page never claims certification, qualification, compliance or approval of the tool: the project that uses it qualifies it,
     for its own use. -->
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Enterprise edition</p>
<h1>The qualification kit</h1>
<p class="icl-lead">The kit is the evidence that a DO-178C project must assess ARINC Data Loader as a tool under DO-330. A program of ours builds it for each supported version and puts it in the sequence and with the names of the data in DO-330. The parts that persons must write are templates.</p>
<ul class="icl-tags"><li>Enterprise edition</li><li>For each supported version</li></ul>
<div class="icl-actions"><a class="icl-button" href="../support/#talk-to-us">Talk to us about the kit</a><a class="icl-button icl-button--ghost" href="../pricing/">Compare editions</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>Why a project needs it</h2>
<p>DO-178C asks a project to consider each tool that can put an error into airborne software, or fail to detect one, within its intended use. Two things decide if qualification is necessary, and the tool qualification level. They are how the project uses the tool, and the software level of what the tool touches. The evidence for that qualification is about the tool. The maker of the tool has that evidence.</p>
</div>
<ul class="icl-points">
<li><h3>The Media Set Generator</h3><p>It writes the load package. The package has the header file, the lists and the check values. An error in what the tool writes is an error in the package.</p></li>
<li><h3>The Data Loader</h3><p>It checks a media set before it sends the set. It also moves the files of a load to the target. If a project relies on that check and not its own check, the project relies on the tool to detect errors.</p></li>
<li><h3>The library</h3><p>If you build the library into your own loader or tool, the kit's evidence for the library goes into the qualification of your tool.</p></li>
</ul>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-intro">
<h2>What is in the kit</h2>
<p>There is one kit for each version, as one folder with a signed list of each file in it. The items are the data items that DO-330 names. A program makes some of them from the project's records. Your persons, or ours, write the others on templates. The contents of each item are different for each level that a project can have.</p>
</div>
<div class="adl-table"><table>
<thead><tr><th scope="col">Item</th><th scope="col">What it holds</th><th scope="col">Made from</th></tr></thead>
<tbody>
<tr><th scope="row">Intended use and operating environment</th><td><p>It says what each program and library function is for. It also gives the platforms and versions, the inputs and outputs, and what is out of scope. A project can use this statement or decrease its scope.</p></td><td><p>A template for persons to write</p></td></tr>
<tr><th scope="row">Error analysis</th><td><p>For each function, how it can insert or miss an error, what detects the error, and the evidence.</p></td><td><p>A template for persons to write</p></td></tr>
<tr><th scope="row">Tool qualification plan</th><td><p>A plan for the qualification at your level. It gives what the qualification claims, the process, and who does what. It is a template that your project completes.</p></td><td><p>A template for persons to write</p></td></tr>
<tr><th scope="row">Tool operational requirements</th><td><p>What the tool must do when you use it as intended. Each requirement has a number, and a test can check each one.</p></td><td><p>A template for persons to write</p></td></tr>
<tr><th scope="row">Verification cases and procedures</th><td><p>The tests, how each test runs and what it shows. A table sets the sections of ARINC 665-3 and ARINC 615A-3 adjacent to the tests that the coverage pages name, with the results.</p></td><td><p>Made by the generator, from the coverage pages and the test suite</p></td></tr>
<tr><th scope="row">Verification results</th><td><p>The results of the tests for the kit's version, the commit they are for, and what the build was.</p></td><td><p>Made by the generator, from the test results that you give it</p></td></tr>
<tr><th scope="row">Configuration index</th><td><p>The baseline: the commit and tag, the hash of each file, the compiler and tool versions, and the bill of materials.</p></td><td><p>Made by the generator, from the checkout and the release records</p></td></tr>
<tr><th scope="row">Problem reports</th><td><p>The open and closed problems of the version, as the issue tracker had them. Persons give each one a class.</p></td><td><p>Made by the generator, from an export of the issue tracker</p></td></tr>
<tr><th scope="row">Quality assurance records</th><td><p>The reviews of the version, and who did them.</p></td><td><p>A template for persons to write</p></td></tr>
<tr><th scope="row">Accomplishment summary</th><td><p>What we did, what we found and what stays open at the version.</p></td><td><p>A template for persons to write</p></td></tr>
</tbody></table></div>
<p class="icl-muted"><!-- OWNER DECISION: the levels the kit is made for. -->The first kit will state which levels the kit is for. The kit also has the change history of the version, and a sign-off page.</p>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>A pack, made once</h2>
<p>We built one pack with the generator, from the public tag <code>v0.1.2</code>, to see what it makes. It took the results of the 551 tests of the command-line build on Windows, and all 551 passed. The pack has 30 files. The generator wrote the baseline, the verification cases, the traceability table, the results, the configuration index, the problem reports and the change history. The seven items for persons stay as templates. Each has the mark <code>To be written by persons.</code></p>
<p>We signed the pack. We made the key for this trial, and we do not publish it. The check of the full pack prints one line and exits with 0:</p>
<pre class="adl-code"><code>valid: signed by site-2026-a at 2026-12-05T04:09:05Z, 28 files</code></pre>
<p>The signed list names 28 files. The other two are the list and its signature.</p>
</div>
<div>
<h2>What the folders hold</h2>
<pre class="adl-code"><code>README.txt                      what the pack is and is not
00-baseline/                    baseline.json, file-hashes.csv, SBOM files
01-intended-use/                template
02-failure-analysis/            template
03-requirements/                template
04-plan/                        template
05-verification/                cases, traceability.csv, results/
06-configuration-management/    index, change history, problem reports
07-quality-assurance/           template
08-accomplishment-summary/      generated facts, template, sign-off
MANIFEST.json, MANIFEST.adlrec  the SHA-512 of each file, signed</code></pre>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>Built from the records the project keeps</h2>
<p>Much of a kit comes from what each release has. These are the tests and their results, the coverage pages, the signed and attested release files, the bill of materials and the change history. The coverage pages put each section of the standards adjacent to its tests.</p>
<p>A generator puts these records into the kit for a version. It uses a checkout at the release tag and the results of that build's tests. It also uses the bill of materials files, an export of the issues and a list of supported versions. It does not use the network. Because of this, the evidence agrees with the code that it describes.</p>
<ul class="adl-ticks">
<li>More than 1,300 test cases, golden files from a second implementation, and more than 30 fuzz harnesses.</li>
<li>Coverage of the libraries held at a minimum of 90 percent of lines and 80 percent of branches.</li>
<li>Releases signed, with checksums, attestations and a bill of materials.</li>
</ul>
<ul class="adl-links"><li><a href="../assurance/">How it is verified</a></li></ul>
</div>
<div>
<h2>Who does what</h2>
<p><strong>We supply</strong> the evidence about the tool, for the version you use. We sign the kit with a key. The signature shows that the kit has not changed since we signed it.</p>
<p><strong>Your project</strong> decides where the project's plan uses the tool. It decides the software level of what the tool touches, and so the tool qualification level. It decides if to qualify the tool at all. It verifies the tool in its own environment. It keeps its own checks that do not rely on the tool. It works with its authority.</p>
<p>Tool qualification belongs to a project and its own use of the tool. The authority of the project accepts the qualification. The kit is evidence for that work. The kit does not replace your plan, your reviews or the acceptance by your authority.</p>
</div>
</div>
</div></section>

<section class="icl-section icl-cta"><div class="icl-wrap">
<h2>Planning a programme that uses these tools?</h2>
<p class="icl-lead">Tell us the software level, which tools you use, how you use them, and when it is necessary to have the evidence.</p>
<div class="icl-actions"><a class="icl-button" href="../support/#talk-to-us">Talk to us</a><a href="../pricing/">Enterprise</a></div>
</div></section>
