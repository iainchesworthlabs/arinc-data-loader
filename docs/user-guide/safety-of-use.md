# Safety of use

ARINC Data Loader is free software with no warranty. It is a preliminary release. The project did not check it against real equipment. This page says what the programs are for and what you must not rely on them for.

## What they are for

- To learn how an ARINC 615A loader and a target exchange messages, and what the layout of an ARINC 665 media set is.
- To make and check media sets on a bench, and to try them on the mock target.
- To try other loaders and tools on the sample media sets.
- To build your own tools on the libraries.

## What not to rely on them for

Do not rely on the programs to do these things, unless your own programme made an assessment of them for that use:

- Find an error in software or data that you will load into equipment in service.
- Show that a load or a media set is correct.
- Make sure that software or data does not change between the file you selected and the file that the target receives.
- Load equipment in service.
- Show that a target behaves as ARINC 615A specifies.

These are the reasons:

- The project tested the programs against a simulated target and a mock target. The project wrote the two from its own reading of the standards. The two ends of those tests share that reading, so the tests cannot show that the reading is right ([What has been checked](../status.md)).
- The project ran the programs against only [one other implementation](../status.md#checked-against-another-implementation). That run did not include WAIT, aborts, refusals, lost datagrams or time-outs.
- Where the standards are unclear, the project made its own selections ([Limits and known issues](limits.md#not-checked)).
- The loader's check of a media set is what the code does. The loader reads the set. It checks the lengths, the CRCs and the check values. It reports departures from the standard's recommendations as warnings. The check is not a review of the content of the load.
- A check value in a load detects damage. It does not detect tampering ([Security and threat model](../security.md)).
- No person independent of the author examined the programs.

## What to do

- Check what you load with a method that you trust, and also with these programs.
- If you use the programs in work that must have evidence about the tool, your own programme decides how you use the tool. Your programme also decides what assessment is necessary for the tool. [Assurance](../assurance.md) says which evidence is there and which evidence is not there.
- Report a problem that you find ([Support](../support.md)).
