# Scenarios for the mock target

A scenario is a file that says which fault the [mock target](../mock-target.md) shows, and when. It is for a test that you run again. The same file gives the same faults at the same moments. So you can show a loader that failed on Tuesday the same failure on Wednesday. `adl_mock` accepts one with the option `--scenario` ([command line](command-line.md#adl_mock)). The [mock target's window](mock-target.md#a-scenario-file) opens the same file with its **Scenario file...** button.

A scenario is a list of steps. Each step has a trigger and an action. A trigger is, for example, the second request, the fourth status file, or twenty seconds into an operation. An action is a fault of the mock target, a delay, or a fault on the datagrams that the target sends. A fault on datagrams can lose one, send one two times, send one late, or send two in the incorrect order. A seed fixes everything that chance decides, so that "lose half of the status files" loses the same ones each time.

The mock target is a simulated target, not a real one. A scenario causes it to make errors on purpose, as listed below. It does not say what a real target does.

## An example

```json
{
  "kind": "adl-mock-scenario",
  "format": 1,
  "name": "Slow start, lost status files, then an abort",
  "description": "The first request waits 2 s. Uploads answer a little late. Half the status files from the 2nd on are lost, 3 times at most. 20 s into an operation the target gives up.",
  "seed": 20261120,
  "steps": [
    {
      "when": { "request": 1 },
      "do": { "action": "wait", "seconds": 2 }
    },
    {
      "comment": "only the second upload request, held back between 200 and 900 ms",
      "when": { "request": 2, "operation": "upload" },
      "do": { "action": "delay", "min_ms": 200, "max_ms": 900 }
    },
    {
      "when": { "status_file": 2, "every": 1, "times": 3 },
      "per_mille": 500,
      "do": { "action": "drop_status_file" }
    },
    {
      "when": { "after_ms": 20000 },
      "do": { "action": "abort" }
    }
  ]
}
```

When you run `adl_mock --scenario slow-start.json --json`, the target answers the first request with WAIT for two seconds. The data loader asks again. The answer to the second upload request comes a drawn number of milliseconds late. The target loses each status file of the upload from the second on, with a chance of one in two, three times at most. Twenty seconds after an operation starts, the target aborts it.

A second example is about the datagrams. Its steps do four things. They lose some of the blocks of a status file. They send an acknowledgement three times. They hold datagrams back, so that a subsequent one goes first. They delay the datagrams of one file:

```json
{
  "kind": "adl-mock-scenario",
  "format": 1,
  "name": "A line that loses data",
  "description": "One in ten blocks of a status file is lost. The acknowledgement of block 3 of an upload is sent three times. After the first status file, the next two datagrams are held back until another has gone. From half a second into an operation, 20 datagrams of LOAD1.BIN are late by 100 to 300 ms.",
  "seed": 20261121,
  "steps": [
    {
      "when": { "request": 1, "every": 1 },
      "on": { "datagram": "data", "file": ".LUS" },
      "per_mille": 100,
      "count": 65535,
      "do": { "action": "drop_datagram" }
    },
    {
      "when": { "request": 1, "operation": "upload" },
      "on": { "datagram": "ack", "block": 3 },
      "do": { "action": "duplicate_datagram", "copies": 3 }
    },
    {
      "when": { "status_file": 1 },
      "on": {},
      "count": 2,
      "do": { "action": "reorder_datagram", "within_ms": 400 }
    },
    {
      "when": { "after_ms": 500 },
      "on": { "file": "LOAD1.BIN" },
      "count": 20,
      "do": { "action": "delay", "min_ms": 100, "max_ms": 300 }
    }
  ]
}
```

[The datagrams](#on-and-count-the-datagrams-a-step-acts-on) tells you about the steps with `on` and `count`.

## The file

The file is JSON in UTF-8, at most 262144 bytes. The program accepts only files that fully obey the format. It refuses a comment, a trailing comma, a key that is there two times, text that is not UTF-8, and more than 8 levels of nesting. Numbers are whole numbers. Where the program wants a number, it refuses a number with a fraction or an exponent.

The program refuses a key that this version does not know. It does not ignore the key, so that a mistyped key cannot be a fault that does not occur. The sentence that refuses the key shows it as JSON writes it (a new line in it is `\n`). It shows no more than the first 64 characters of the key, with `...` after them when the key is longer.

Other scenario files of the same family have the same top level and the same shape of step. `kind` says whom the file is for, and `format` says which version of the file it is.

| Key | Value | Limits |
| --- | --- | --- |
| `kind` | `adl-mock-scenario` | Required. A scenario for a loader has the type `adl-loader-scenario` and is refused here, with a sentence that says so |
| `format` | 1 | Required. A larger number is refused as made for a newer version |
| `name` | Text | Optional, 1 to 64 characters, no control character |
| `description` | Text | Optional, 1 to 1000 characters |
| `seed` | A whole number | Optional, 0 to 9007199254740991. Necessary when a step uses `per_mille` or a range of delays |
| `steps` | A list of steps | Required, 0 to 1000 steps. An empty list, `"steps": []`, is a scenario that changes nothing |

The steps have numbers from 1, in the order of the file. The sentences and the events use that number.

### A step

| Key | Value | Limits |
| --- | --- | --- |
| `when` | An object | Required: what makes the step occur, below |
| `do` | An object | Required: what it does, below |
| `per_mille` | A whole number | Optional, 1 to 1000. Each time the trigger occurs, the step applies with this chance in a thousand. For `drop_datagram`, `duplicate_datagram` and `reorder_datagram`, the chance applies to each datagram that the step acts on. Without it, the step always applies. A `seed` is necessary |
| `on` | An object | Optional, for `delay`, `drop_datagram`, `duplicate_datagram` and `reorder_datagram` only: which of the target's datagrams the step acts on ([below](#on-and-count-the-datagrams-a-step-acts-on)) |
| `count` | A whole number | Optional, 1 to 65535, for the same four actions: how many datagrams the step acts on each time it fires. Without it, one |
| `comment` | Text | Optional, 1 to 200 characters. The program does not use it |

### `when`

`when` has only one of `request`, `status_file` and `after_ms`. It can add `every`, `times` and `operation`.

| Key | Value | Meaning |
| --- | --- | --- |
| `request` | 1 to 1000000 | The nth request for an initialization file that the target answers, counted from the start of the run |
| `status_file` | 1 to 1000000 | The nth status file of an operation, the first being the one that says "accepted". A status file that is lost continues to count |
| `after_ms` | 0 to 86400000 | This many milliseconds after the operation started |
| `every` | 1 to 1000000. With `after_ms`, 10 to 86400000 | After the first time, again each this many requests, status files or milliseconds |
| `times` | 1 to 1000000 | At most this many times in all, in the full run |
| `operation` | `information`, `upload`, `download_media_defined` or `download_operator_defined` | Only for that operation, and counting only requests for it |

A request counts when the target starts to answer it. A request that the target answers with WAIT counts. The data loader's repeat of that request counts too. A request that the data loader sends again, and the target answers again, counts again. A request that arrives while an operation is running gets no answer and does not count. A refused operation did not start, so a step with `after_ms` does not fire for it.

`request` counts from the start of the run. `status_file` and `after_ms` count from the start of each operation. So a step with one of them can fire in each operation. `times` limits that to a number in the full run.

When some steps fire at the same moment, they act in the order of the file. A `wait` answers the request, so a `refuse`, an `invalid_init_file` and a `corrupt_served` for the same request do nothing. An `abort` has priority over a `drop_status_file` for the same status file. The target does not lose a status file that ends an operation. The events show a `drop_status_file` for it as applied, and it does nothing.

### `on` and `count`: the datagrams a step acts on

The actions `delay`, `drop_datagram`, `duplicate_datagram` and `reorder_datagram` act on datagrams that the target sends. These are:

- its requests for a file
- its option acknowledgements
- its acknowledgements of what the data loader sends
- the blocks of the status files it sends
- its error packets

The actions do not touch what the data loader sends.

When the trigger of such a step occurs, and its chance says yes, the trigger arms the step. An armed step acts on the datagrams that follow, a maximum of `count` of them (one, if `count` is not given). Then it waits for its trigger to occur again. That arms it afresh with a new count. When an operation ends, it drops the steps that continue to be armed.

A datagram goes to the first armed step, in the order of the file, with an `on` that agrees with it. The other steps stay armed for the next datagram.

`on` says which datagrams count. A step with no `on`, or with `"on": {}`, acts on the next datagram whatever it is. The keys of `on` narrow that down. A datagram must agree with each key that `on` has:

| Key | Value | Meaning |
| --- | --- | --- |
| `datagram` | `request`, `option_ack`, `ack`, `data`, `error` or `any` | The type of datagram. `any` is the same as no key, and also includes the answers to a FIND, which no other word includes |
| `file` | Text of 1 to 64 characters | The file of the datagram's transfer, as the target names it. `HNPFMS_L.LUS` is a status file. `APP.LUP` is a file of an upload. Capitals and small letters are the same. A name that starts with a dot is an extension. `.LUS` is each file with a name that ends in `.LUS` |
| `block` | A whole number, 0 to 65535 | The block number of an `ack` or a `data` datagram. With the type `request`, `option_ack` or `error` it is refused. The acknowledgement of an option acknowledgement is block 0 |

The trigger of a step with `request` arms the step when the target starts to answer that request. The step can then act on the answer. The trigger of a step with `status_file` arms the step when the target is about to send that status file. The step can then act on the blocks of that file. The time of a step with `after_ms` arms the step, and the step acts on the datagrams after it.

### `do`

`do` has `action` and the keys of that action, and no others.

| `action` | Keys | What it does | Goes with |
| --- | --- | --- | --- |
| `wait` | `seconds`, 1 to 65535 | Answers the request with WAIT for that many seconds. The data loader asks again, and that is the next request | `request` |
| `refuse` | `code`: `"0x1000"` (denied, the default) or `"0x1002"` (not supported) | Refuses the operation this request requests | `request` |
| `invalid_init_file` | none | Serves an initialization file of an invalid structure | `request` |
| `drop_status_file` | none | Loses a status file: that one, or with `after_ms` the next one | `status_file`, `after_ms` |
| `abort` | none | The target aborts the operation (0x1003): in place of that status file, or with `after_ms` immediately | `status_file`, `after_ms` |
| `silent` | none | The target says nothing more in this operation: not that status file, or with `after_ms` from then on. A new request wakes it | `status_file`, `after_ms` |
| `corrupt_served` | none | Flips the lowest bit of the middle byte of a file the target serves. It keeps the check value from the file before the change, so the data loader's check fails. With `request`, the file is the initialization file of that request. With `status_file` or `after_ms`, it is the next file a download serves. In an upload or an Information operation, the target serves no file, and the action does nothing there | `request`, `status_file`, `after_ms` |
| `wrong_checksum` | none | Writes an incorrect check value option: the next one it writes. This is the action for what the target itself says about a file. The data loader reports it as a check value that does not agree, and keeps the file | `status_file`, `after_ms` |
| `delay` | `ms`, 1 to 60000. Or `min_ms` and `max_ms`, 0 to 60000, the smaller number not more than the larger | Delays the datagrams that the step acts on by that time (the next one, or the next `count` that agree with `on`). With `min_ms` and `max_ms`, the program draws the time from the seed, one time, when the trigger occurs. The datagrams after it follow as usual. TFTP waits for each block, so the full transfer is longer by that time | `request`, `status_file`, `after_ms` |
| `drop_datagram` | none | Does not send the datagram. The side that waits for it sends again after its own time-out. The data loader sends a block again when the acknowledgement of that block does not arrive. The target sends a block of a status file again when it hears nothing | `request`, `status_file`, `after_ms` |
| `duplicate_datagram` | `copies`, 2 to 16, default 2 | Sends the datagram `copies` times in a row, so with 2 the target sends it two times | `request`, `status_file`, `after_ms` |
| `reorder_datagram` | `within_ms`, 1 to 60000, default 1000 | Holds the datagram back and sends it straight after the next datagram that the target sends. A dropped or delayed datagram does not count. If none has gone by then, the target sends it after `within_ms`. What was sent first arrives second | `request`, `status_file`, `after_ms` |

More examples of `do`:

```json
{ "action": "refuse", "code": "0x1002" }
{ "action": "delay", "ms": 300 }
{ "action": "wait", "seconds": 5 }
{ "action": "silent" }
{ "action": "drop_datagram" }
{ "action": "duplicate_datagram", "copies": 3 }
{ "action": "reorder_datagram", "within_ms": 400 }
```

An action waits for the thing it acts on. This is the next status file, the next file that the target serves, the next check value that it writes, or the next datagram. When the operation ends, the program drops an action that found nothing to act on. At the end of the run, the program reports as `scenario_idle` a step on datagrams that fired but found no datagram that agreed. This version refuses a new action word from a subsequent format, because running half a scenario gives a false picture. `adl_mock --scenario-actions` lists the words that this version knows.

## The seed

Chance has an effect in two places only: `per_mille`, and a range of delays. If the file has no such step, the seed is not used. The program refuses a scenario that uses one of them and has no `seed`.

The numbers come from SplitMix64, written out in integer arithmetic only, so that each system and each standard library gives the same ones. The `seed` starts a generator, and its nth output starts the generator of step n.

A step draws numbers each time its trigger occurs. It uses one number for `per_mille` (if it has one). Then it uses one for a range of delays (if it has one). It draws a number each time, also if the chance says no. So only the number of times that the trigger has occurred has an effect on what a step draws.

The three actions that act on one datagram each are `drop_datagram`, `duplicate_datagram` and `reorder_datagram`. They use no number when their trigger occurs. They use one for `per_mille`, from the same generator, for each datagram that agrees with `on`. So `"per_mille": 100` loses about one in ten of the datagrams that agree with `on`. For the same seed, it loses the same ones if the program sends the same datagrams in the same order. A datagram that the chance spares does not count against `count`.

The program draws a number in a range by rejection, so that each number has the same chance. A chance of `per_mille` applies when a draw from 1 to 1000 is at most that number.

The numbers are the same on each run, so the faults of a run are the same, if the loader does the same. Time is the exception. The accuracy of a step with `after_ms` is the accuracy of the clock and the loader. The order of two things that occur some milliseconds apart can change from one run to the next.

## Running `adl_mock` with a scenario

`--scenario <file>` gets the faults from the file in place of the fault options. You cannot give it with `--wait-first`, `--wait-every`, `--refuse`, `--refuse-code`, `--invalid-init-file`, `--drop-status-every`, `--corrupt-served`, `--wrong-checksum`, `--abort-after` or `--silent`. The program says which option. You can give the identity, the files, the network, the pace, `--operations`, `--seconds` and `--json` with it. A scenario with a step that goes silent must have `--seconds`, as `--silent` does, because the operation does not end.

The program reads the file before it opens anything. If the program cannot use the file, it writes one sentence and ends with exit code 5. It writes nothing on the standard output.

`adl_mock --scenario-actions` writes the words that `action` can have in this version, one for each line, on the standard output, and ends with exit code 0. A script can use it to find out if the program can run a scenario that the script made. A program from before the faults on a datagram does not know the option.

Each run, with a scenario or not, says the same in `started`. `scenario_features` is the list of those words, in the order of the table above. A program that has no such key knows none of the words `drop_datagram`, `duplicate_datagram` and `reorder_datagram`. It refuses a scenario that uses one, with exit code 5.

With `--scenario`, there are four changes in the events. Everything else is as in [the command line](command-line.md#what-it-writes).

- `started` has `"--scenario"` in `faults`, and the keys `scenario` (the path as given), `scenario_steps` (the number of steps) and `scenario_seed` (the seed, or `null`).
- The program writes a `scenario_step` event each time the trigger of a step occurs, before what the action causes.
- The program writes a `scenario_datagram` event each time a datagram agrees with a step, before the datagram goes.
- `stopped` has `scenario_unused` and `scenario_idle`. `scenario_unused` holds the numbers of the steps that did not fire. `scenario_idle` holds the numbers of the steps on datagrams that fired but found no datagram that agreed. A step that did not fire is not an error. This is how you can see a run that did not do what the file says.

A `scenario_step` has these keys adjacent to `event` and `t`:

| Key | Value |
| --- | --- |
| `step` | The step's number in the file, from 1 |
| `trigger` | `request`, `status_file` or `after_ms` |
| `at` | The request number, the status file number, or the milliseconds the step was set for |
| `operation` | `information`, `upload`, `download_media_defined` or `download_operator_defined` |
| `action` | The action's word |
| `applied` | `true`, or `false` when `per_mille` said no |
| `seconds`, `status`, `ms` | Only for `wait`, `refuse` and `delay`. For `wait`, the seconds. For `refuse`, the status code as a number: 4096 or 4098. For `delay`, the milliseconds that the program drew, also if the chance said no |
| `copies`, `within_ms` | Only for `duplicate_datagram` and `reorder_datagram`: the number of copies, and the time in milliseconds |
| `count`, `datagram`, `file`, `block` | Only for the actions on datagrams. `count` is how many datagrams the step arms for. The others are the keys of its `on` that it has, without `any` |

A `scenario_datagram` has these keys adjacent to `event` and `t`:

| Key | Value |
| --- | --- |
| `step` | The step's number in the file, from 1 |
| `action` | `delay`, `drop_datagram`, `duplicate_datagram` or `reorder_datagram` |
| `applied` | `true`, or `false` when `per_mille` said no for this datagram, which then went as it was |
| `datagram` | `request`, `option_ack`, `ack`, `data`, `error` or `other` (an answer to a FIND) |
| `file` | The file of the datagram's transfer, or `null` |
| `block` | The block number of an `ack` or a `data` datagram, or `null` |
| `to` | Where the datagram was sent, as `127.0.0.1:40001`. The port is the data loader's and is not the same in two runs |
| `size` | The size of the datagram in bytes |

```text
{"event":"started","t":0.003,"program":"adl_mock","version":"1.0.0","events":1,"thw_id_pos":"HNPFMS_L","address":"127.0.0.1","find_port":1001,"tftp_port":59,"faults":["--scenario"],"scenario_features":["wait","refuse","invalid_init_file","drop_status_file","abort","silent","corrupt_served","wrong_checksum","delay","drop_datagram","duplicate_datagram","reorder_datagram"],"scenario":"slow-start.json","scenario_steps":4,"scenario_seed":20261120}
{"event":"scenario_step","t":1.204,"step":1,"trigger":"request","at":1,"operation":"upload","action":"wait","applied":true,"seconds":2}
{"event":"scenario_step","t":3.211,"step":2,"trigger":"request","at":2,"operation":"upload","action":"delay","applied":true,"ms":495,"count":1}
{"event":"scenario_datagram","t":3.211,"step":2,"action":"delay","applied":true,"datagram":"option_ack","file":"HNPFMS_L.LUI","block":null,"to":"127.0.0.1:50321","size":34}
{"event":"stopped","t":9.870,"reason":"operations","operations":1,"scenario_unused":[4],"scenario_idle":[]}
```

The format number of the events stays 1. The format adds keys and one event, and removes or changes nothing. A reader that does not know `scenario_step` or `scenario_datagram` does not see them without `--scenario`.

## A file that is refused

`adl_mock` says `adl_mock: --scenario <path>: <sentence>` on the standard error and ends with exit code 5. Each sentence names the step it is about. In a sentence `<n>` is a number, `<key>` is a key and `<action>` an action's word.

| Sentence | What to do |
| --- | --- |
| `the file cannot be read (<reason>)` | The file is missing, is a folder, or cannot be opened. The reason comes from the system |
| `the file is larger than 262144 bytes` | A scenario file is not that large. Check that this is the file that you mean |
| `it is not valid JSON, or it has a repeated key, a comment, a trailing comma, text that is not UTF-8, or is nested deeper than 8 levels` | The reader says only that the file is not strict JSON. It does not say where. Check for a comma after the last member, a comment, a key that is there two times, and text in a code page |
| `the file must be one JSON object` | The file holds a list or a single value |
| `"kind" is missing; it must be "adl-mock-scenario"` | Put the type at the top of the file |
| `"kind" must be "adl-mock-scenario"` | A different type of file |
| `this is a scenario for a loader, not for a mock target ("kind" is "adl-loader-scenario")` | The file is for the other program. A scenario for a mock target has the type `adl-mock-scenario` |
| `"format" is missing; it must be 1` | Put the format number at the top |
| `"format" must be 1` | Format 1 is the only format |
| `"format" is 2; this version reads 1, so the file was made for a newer version` | Use a newer version of the program, or the format the file was made for |
| `the file has the key "<key>", which this version does not know` | A mistyped key at the top level |
| `"name" must be text of 1 to 64 characters, with no control character` | The same rule applies to `description` (1000 characters) and `comment` (200 characters), with their own limits. A `file` in `on` is text of 1 to 64 characters. For it, the sentence says `step <n>: "file" must be ...` |
| `"seed" must be a whole number from 0 to 9007199254740991` | Give a whole number in that range |
| `"steps" is missing; it is a list of steps` | Give the steps as a list. The list can be empty |
| `"steps" must be a list` | The steps are a list of objects |
| `there are more than 1000 steps` | Make the scenario shorter, or use `every` and `times` |
| `step <n> must be an object` | Each step is an object with `when` and `do` |
| `step <n> has the key "<key>", which this version does not know` | A mistyped key in a step |
| `step <n>: "when" is missing; it says when the step happens` | Give the step a `when` |
| `step <n>: "when" must be an object` | `when` is an object |
| `step <n>: "when" needs exactly one of "request", "status_file" and "after_ms"` | Give one trigger and no more |
| `step <n>: "when" has the key "<key>", which this version does not know` | A mistyped key in `when` |
| `step <n>: "<key>" must be a whole number from <low> to <high>` | A number not in its range, or not a whole number. The tables above give the ranges. The same sentence covers `count`, `copies`, `within_ms` and `block` |
| `step <n>: "<key>" is missing; it is a whole number from <low> to <high>` | A key that the action must have |
| `step <n>: "operation" must be one of "information", "upload", "download_media_defined" or "download_operator_defined"` | Use one of the four words |
| `step <n> uses "per_mille" but the scenario has no "seed"` | Give the scenario a `seed`. The program gives the same sentence for a range of delays, with `min_ms` in it |
| `step <n>: "do" is missing; it says what the step does` | Give the step a `do` |
| `step <n>: "do" must be an object` | `do` is an object |
| `step <n>: "action" is missing; it is text of 1 to 32 characters` | Name the action |
| `step <n>: "action" must be a word of lower-case letters, digits and "_"` | The word of an action is one of the twelve in the table above |
| `step <n>: the action "<action>" is not one this version knows (it may be for a newer version)` | The word is mistyped, or the file is for a newer version |
| `step <n>: "<action>" does not go with a "<trigger>" trigger; it goes with <triggers>` | The action must have a trigger that it can act on, as the table says |
| `step <n>: "do" has the key "<key>", which this version does not know` | A key that the action does not accept |
| `step <n>: "code" must be "0x1000" or "0x1002"` | The two codes a target refuses with |
| `step <n>: "delay" needs "ms", or "min_ms" and "max_ms"` | Give a time, or a range |
| `step <n>: "delay" takes "ms", or "min_ms" and "max_ms", not both` | Give one form |
| `step <n>: "on" and "count" go with the datagram actions and "delay"` | `on` and `count` are for `delay`, `drop_datagram`, `duplicate_datagram` and `reorder_datagram`. Remove them from the step, or use one of those actions |
| `step <n>: "on" must be an object` | `on` is an object with `datagram`, `file` and `block`, or `{}` |
| `step <n>: "on" has the key "<key>", which this version does not know` | A mistyped key in `on` |
| `step <n>: "datagram" must be one of "request", "option_ack", "ack", "data", "error" or "any"` | Use one of the six words |
| `step <n>: "block" goes with "data" or "ack"` | `block` names a block of a transfer, so it goes with the type `data` or `ack` (or with no type) |

The usage errors of the command line (`--scenario cannot be used with <option>: the scenario sets the faults`, `--scenario needs a file`) are in [the command line page](command-line.md#messages).

## What a scenario cannot do

- It does not make the target say what a real target says. A scenario is for trying how a loader copes, not for saying that a real target does the same.
- It does not touch what the data loader sends. The faults on a datagram are for what the target sends. The loss of a block or an acknowledgement shows from the other side as the data loader's retransmission.
- It does not give a second target, a second operation at the same time, or a change to the identity of the target. Those are options of `adl_mock`.
- It does not change a request that the target has answered. A fault is for the next thing it acts on.

## What else uses scenario files

The Enterprise [conformance kit](../conformance-kit.md) (`adl_conformance`) writes scenario files and gives them to `adl_mock` and to `adl_load`. It uses them to try a loader, or a target, with one fault in each session. [Pricing](../pricing.md) says what the Enterprise edition includes.
