---
template: marketing.html
title: Conformance kit
title_tag: "Conformance kit: exercise a target or a loader with ARINC Data Loader"
description: The conformance kit of the Enterprise edition runs scripted ARINC 615A sessions against a target or a loader, one fault in each, and reports what happened beside this project's reading of the standard.
---
<!-- OWNER DECISION: the kit is built (adl_conformance, in the private repository). The price, how it is delivered and the terms are not decided.
     We have delivered nothing yet. A delivery needs a public release with the commands, a tag and real terms. We ran the kit against the free
     adl_load and adl_mock only. This page does not say that a target passes, or meets the standard, and never claims certification,
     qualification, compliance or approval of anything. -->
<section class="adl-head"><div class="icl-wrap">
<p class="icl-eyebrow">Enterprise edition</p>
<h1>The conformance kit</h1>
<p class="icl-lead">Exercise a target or a loader before you use it with real equipment. The kit runs scripted ARINC 615A sessions. In each session the kit causes one fault on purpose. The report says what your target or your loader did, set adjacent to what this project reads in the standard for that fault.</p>
<ul class="icl-tags"><li>Enterprise edition</li><li>For a target or a loader</li></ul>
<div class="icl-actions"><a class="icl-button" href="../support/#talk-to-us">Talk to us about the kit</a><a class="icl-button icl-button--ghost" href="../pricing/">Compare editions</a></div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>Why a supplier uses it</h2>
<p>A loader and a target that work on a good day do not tell you much. The faults show on the other days. A datagram goes missing, a target answers WAIT, one side aborts the operation, or a partner goes quiet. The kit makes each of these occur, the same way each time, and writes down what your side did.</p>
</div>
<ul class="icl-points">
<li><h3>Your target</h3><p>You write the loading function of a target. The kit plays a loader against it. It loses an acknowledgement, repeats a block, holds a datagram back, aborts and goes silent. The kit uses the Community command <code>adl_load</code> for this.</p></li>
<li><h3>Your loader</h3><p>You write a loader of your own. The kit starts the Community command <code>adl_mock</code> as a target with a fault. Then it starts your loader against it. The target refuses, waits, aborts, serves a bad file or says nothing.</p></li>
<li><h3>Your own cases</h3><p>A plan can add a case from a scenario file that you write. You give the two sentences that the report shows: what the case does, and what must occur.</p></li>
</ul>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-intro">
<h2>How a run goes</h2>
<p>A run is a plan, a set of sessions and a folder of results.</p>
</div>
<ol class="adl-steps">
<li><h3>Write a plan</h3><p>A short file names the target (its address and position) or the loader (the command for each operation). It lists the operations to try and the cases to run. It also sets the time limit for each case. <code>adl_conformance check</code> reads it and says what is incorrect, with the line and column.</p></li>
<li><h3>Run the cases</h3><p>Each case is one session with one fault. The kit runs it for each operation in your plan that it applies to: information, upload and the two downloads. The first case of each operation is a control with no fault. It shows that the address, the ports and the plan are right, before you read the result of a fault.</p></li>
<li><h3>Read the report</h3><p>The run folder has three reports: text for a person, JSON for a tool and JUnit for a test harness. It also has the events of each command. If you stop a run, the report holds the cases that completed.</p></li>
</ol>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-intro">
<h2>The cases</h2>
<p>There are 21 cases for a target and 16 for a loader. Each case has two sentences. One says what the kit does. The other says what must occur. Where a section of ARINC 615A-3 is the source of the expectation, the sentence cites it. <code>adl_conformance list</code> prints all of them as text, so you can read a case before you run it.</p>
</div>
<div class="adl-table"><table>
<thead><tr><th scope="col">Fault</th><th scope="col">What it tries</th></tr></thead>
<tbody>
<tr><th scope="row">Loss</th><td><p>A block or an acknowledgement does not arrive, one time, and then two times. This tries the time-out of 2 seconds and the one retry of each exchange.</p></td></tr>
<tr><th scope="row">Duplication</th><td><p>An acknowledgement, a block or a request arrives two times. This tries that a repeat is not taken as new.</p></td></tr>
<tr><th scope="row">Reordering and delay</th><td><p>A datagram arrives after the next one, or one second late, or three seconds late. This tries the side of the time-out on which a late answer falls.</p></td></tr>
<tr><th scope="row">WAIT</th><td><p>A request gets the answer WAIT, one time and then again and again. A WAIT also arrives in the middle of a transfer.</p></td></tr>
<tr><th scope="row">Abort</th><td><p>The case aborts the operation with each of the two codes that the protocol gives. It also tries a code that the standard does not give.</p></td></tr>
<tr><th scope="row">Silence</th><td><p>One side sends nothing, after a request and after the first status file. The report says how the operation ended, and when.</p></td></tr>
<tr><th scope="row">Bad data</th><td><p>A byte of a file of the load changes on the way. A check value that the target sent comes back changed. A target serves an initialization file with an invalid structure, or an incorrect check value.</p></td></tr>
<tr><th scope="row">Refusal</th><td><p>The target refuses the operation with each of the two codes that it can use. The loader must end the operation without sending more.</p></td></tr>
</tbody></table></div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>What a report says</h2>
<p>Each case ends in one of five words. The report puts the sentence of the case adjacent to what occurred.</p>
<ul class="adl-ticks">
<li><strong>as expected:</strong> what occurred is what the case expects.</li>
<li><strong>differs:</strong> it is not, and the report says what occurred.</li>
<li><strong>observed:</strong> the standard says nothing for this case, and the report says what occurred.</li>
<li><strong>not judged:</strong> the fault did not occur, or the command did not answer, so the session says nothing about your side.</li>
<li><strong>skipped:</strong> the kit did not run the case, and the report says why.</li>
</ul>
<p>Where the standard is unclear, the case says so. The report then shows what your target or loader did, and your engineers decide what that means for the product.</p>
</div>
<div>
<h2>What you need</h2>
<ul class="adl-ticks">
<li>The commands <code>adl_load</code> and <code>adl_mock</code> of a Community release, which accept a scenario file. The kit starts them as programs of their own.</li>
<li>For a target, an address that <code>adl_load</code> can connect to, and its position. For a loader, a command line that starts it, or you start it by hand and the kit says what to start.</li>
<li>A licence that includes the conformance kit. A licence is not necessary for <code>check</code> and <code>list</code>.</li>
</ul>
<p>The scenario files are those of the Community programs, so you can try each fault by hand first. <a href="../guide/mock-scenarios/">The guide to scenarios</a> says how.</p>
<ul class="adl-links"><li><a href="../guide/what-has-been-checked/#the-paid-tools">What has been checked</a></li><li><a href="../pricing/">Compare editions</a></li></ul>
</div>
</div>
</div></section>

<section class="icl-section"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>A report, from a real run</h2>
<p>This is the shape of a report. It comes from one case, run one time on a Windows computer, with the kit as the loader and the Community command <code>adl_mock</code> as the target. The report names the case and the operation. It says what the kit did and what must occur, and cites the section of ARINC 615A-3. Then it says what occurred.</p>
<p>The standard sets no limit for this case, so the result is <code>observed</code>. The report says what the target did and does not judge it. A case that the standard does judge ends as <code>as_expected</code> or <code>differs</code>. The run folder also has the same report as JSON, and a JUnit file.</p>
</div>
<div>
<pre class="adl-code"><code>Cases: 1. As expected: 0. Differ: 0. Observed: 1.
Not judged: 0. Skipped: 0.

NO  CASE           OPERATION    RESULT    SECONDS
1   wait-repeated  information  observed  5.3

1. wait-repeated (information): observed
   What the kit did: The loader answers the target's
   first request with WAIT:1, and its next two
   requests the same.
   What to expect: A WAIT is not an error, and the
   standard sets no limit on how often one may come
   (5.3.2.3.4). A target may have a limit of its own.
   The report says what it did.
   What happened: The fault was applied 3 times; the
   first at 0.2 seconds. The operation completed. It
   took 5.3 seconds.</code></pre>
</div>
</div>
</div></section>

<section class="icl-section icl-section--tint"><div class="icl-wrap">
<div class="adl-two">
<div>
<h2>Built on the Community programs</h2>
<p>The kit holds no protocol engine of its own. It drives <code>adl_load</code> and <code>adl_mock</code>, which each person can read, build and run under the GPL. A session is a scenario file and the events that the command writes. So you can repeat a result of the kit with the Community programs and no licence.</p>
<ul class="adl-ticks">
<li>We ran each case on each operation that it applies to, against the Community commands <code>adl_mock</code> and <code>adl_load</code>. We ran them on Windows and again in Debian on WSL, with the same counts the two times.</li>
<li>The kit does not hide a case that is different. The run ends with exit code 1, and the report says what occurred.</li>
<li>The kit starts no program through a shell, and opens no port itself.</li>
</ul>
</div>
<div>
<h2>Who does what</h2>
<p><strong>We supply</strong> the kit, the cases and their sentences, and the reading of ARINC 615A-3 that is the basis of each one.</p>
<p><strong>Your team</strong> decides what a result means for your target or your loader. It writes the plan, supplies the target or the loader, and reads each report.</p>
</div>
</div>
</div></section>

<section class="icl-section icl-cta"><div class="icl-wrap">
<h2>Writing a target or a loader?</h2>
<p class="icl-lead">Tell us what you build, which operations it does and which faults matter to you.</p>
<div class="icl-actions"><a class="icl-button" href="../support/#talk-to-us">Talk to us</a><a href="../pricing/">Enterprise</a></div>
</div></section>
