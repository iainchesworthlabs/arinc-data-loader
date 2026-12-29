---
template: marketing.html
title: Support
title_tag: "Support: ARINC Data Loader"
description: How to get help with ARINC Data Loader, how to report a problem or a security issue, how to ask about the paid editions, and what support each edition includes.
layout: prose
---
# Support

## Before you ask

- The [guide](user-guide/index.md) groups its pages by task. [Troubleshooting](user-guide/troubleshooting.md) lists what the programs show and what to check, with the most frequent first.
- [FAQ](faq.md) and the guide's [longer list of questions](user-guide/faq.md) answer the questions that persons ask first.
- [What has been checked](status.md) says what the project did not try. Use it to see if a problem is a known gap.

## Report a problem

Open an issue on the project's [GitHub issues](https://github.com/iainchesworthlabs/arinc-data-loader/issues) page. Use the bug report form. The form requests:

- the version, which About or the option `--version` shows, and the platform
- what occurred and the result that you must have
- the steps to reproduce it
- the activity log text and the text of any dialog.

The smallest load or header file that shows the problem helps most. There is also a form for feature requests. If you plan more than a small change, open an issue before you send a pull request.

**Do not attach a load, a media set or a capture taken from a real aircraft or from a customer's equipment.** Make a small example that shows the problem.

## Report a security problem

Report it privately, not as a public issue. On the repository's Security tab, select "Report a vulnerability". If you cannot use that, open an issue that says only that you have a security matter. Give no details in the issue. The maintainer will give you a private channel.

[The security policy](https://github.com/iainchesworthlabs/arinc-data-loader/blob/develop/SECURITY.md) says which problems it covers. The programs do not authenticate a target or encrypt anything, because ARINC 615A over TFTP has no authentication and no encryption. A report about that is a limit of the protocol.

## Talk to us

For Pro and Enterprise, you can request a quote or a trial. You can also request the qualification kit, the conformance kit, the platform pack or a port to your platform. Tell us what you load, onto what, how many seats and which versions you use. [Pricing](pricing.md) gives the price of Pro and says what a seat is.

The form goes to one person and to no one else. We do not publish anything that you write. There is no automatic reply, but we answer by email, from our own address. Put nothing confidential in the form. Do not paste a load, a media set or a capture from a real aircraft or a customer's equipment. <a href="/privacy/#contact-form">What the form keeps, and for how long</a>.

<form id="contact-form" class="adl-form" method="post" action="/api/contact">
<input type="hidden" name="source" value="adl">
<p class="adl-form__help">Fill in each field but not the organisation.</p>
<div>
<label for="cf-name">Your name</label>
<input id="cf-name" name="name" type="text" autocomplete="name" maxlength="100" required>
</div>
<div>
<label for="cf-organisation">Organisation <span class="adl-form__opt">(optional)</span></label>
<input id="cf-organisation" name="organisation" type="text" autocomplete="organization" maxlength="150">
</div>
<div>
<label for="cf-email">Your email address</label>
<input id="cf-email" name="email" type="email" autocomplete="email" maxlength="254" required aria-describedby="cf-email-help">
<p id="cf-email-help" class="adl-form__help">This is where we reply. Give one address.</p>
</div>
<div>
<label for="cf-topic">What are you asking about?</label>
<select id="cf-topic" name="topic" required>
<option value="">Select one</option>
<option value="pro">The Pro edition</option>
<option value="enterprise">The Enterprise edition</option>
<option value="qualification-kit">The qualification kit</option>
<option value="platform-work">A port to your platform</option>
<option value="other">Something else</option>
</select>
</div>
<div>
<label for="cf-message">Your message</label>
<textarea id="cf-message" name="message" rows="7" minlength="10" maxlength="4000" required aria-describedby="cf-message-help"></textarea>
<p id="cf-message-help" class="adl-form__help">Use a minimum of 10 characters and no more than 4,000. Put no more than 2 web addresses in the message.</p>
</div>
<div class="adl-form__trap" aria-hidden="true">
<label for="cf-ref">Leave this field empty</label>
<input id="cf-ref" name="ref_code" type="text" tabindex="-1" autocomplete="off">
</div>
<div class="adl-form__consent">
<input id="cf-consent" name="consent" type="checkbox" value="yes" required>
<label for="cf-consent">I agree that Iain Chesworth Labs can use what I send here to answer me. <a href="/privacy/#contact-form">What is kept, and for how long</a>.</label>
</div>
<button class="icl-button" type="submit">Send message</button>
</form>

## Licences for Pro and Enterprise

A licence is one file with the ending `.adllic`. It names the features that it gives, the computers it is for (empty means any), the number of seats and the dates. To get one, tell us the edition, and how many seats or which site. One Pro seat is two computers. Give us computer names only if you want the licence to name them. We write the licence, sign it with our key, and send you the file.

Import the file with `adl_licence import <file>`. Check it with `adl_licence show`. The tools use the best licence in the folder, so an old licence can stay. [The command line page](user-guide/command-line.md#adl_licence) has the commands.

If a Pro or Enterprise tool stops with exit code 5, the licence is the reason. The tool prints one sentence that says which feature is necessary for it and, in brackets, why the licence does not give it:

| In brackets | What it means, and what to do |
| --- | --- |
| the licence does not include the feature | The licence does not name this tool. Ask us to add the feature |
| the licence has ended | The term and the grace period are completed. Ask us to renew it |
| the licence does not name this computer | The licence is for other computers. Tell us the name of this one |
| the licence needs a newer version | A newer version made the file, or this version does not know the key that signed it. Use a newer version of the tool. Check that the file came from us |

**With a support request for a Pro or Enterprise tool, send** the output of `adl_licence show` and the output of `<tool> --version`. Also send the file `VERSION.json` from the folder of the package. The output of `adl_licence show` has no key and no secret. `VERSION.json` gives the commit, the compiler and how the tools check a licence.

## What support each edition includes

| Edition | Support |
| --- | --- |
| Community | Help from other users on the GitHub issues page. One person maintains the project, so there is no guaranteed response time and no promised schedule for a fix. Only the latest release receives fixes. |
| Pro | Your order states the support that you get and the versions that we support. If your order does not state them, we answer questions when we can, with no promised response time. We correct faults in the latest release only. |
| Enterprise | Support for the site, on the same terms as Pro, and the [qualification kit](qualification-kit.md) for each supported version. After your licence ends, you can continue to use the versions that we released during its term. |

<!-- OWNER DECISION: the support channel, hours, response times, supported versions and update policy for the paid editions. -->

[Pricing](pricing.md) compares the editions.
