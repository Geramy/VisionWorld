# Help build Vision World

Everybody is welcome, with code, pictures, models, texts or a good bug report. This page is the
rule book. It is strict about one thing: **nothing counts as working until somebody has seen it work.**

## In short

1. Take an [open task](https://github.com/Geramy/VisionWorld/issues) and say there that you do it.
2. Look for what exists already, and build on it.
3. Make it small, clear and fast.
4. Test it, test it again in the real world, then try to break it.
5. Send a pull request that says what you tested, and what you did not.

## Before you write anything

- **Search first.** Look through the code, the headers, `tools/` and `docs/` for something that does
  it or nearly does it. Extend that. Two ways to do one thing are a fault.
- **Read the page of the part you change.** The [README](README.md#documentation) lists them, and
  [Code style](docs/CodeStyle.md) says where things go.
- **Write down when it is done.** One or two sentences that somebody else could check: "Two players
  see the same table after both restart." If you cannot write that, ask in the task first.
- **Large changes begin with a question.** Open an issue before you change a packet, a table of the
  database, the shape of the planet or how people are drawn.

## Test upon test upon test

Every change climbs these steps. Stop at none because the one before was green.

| Step | What | How |
|---|---|---|
| 1 | **The rule.** Each new rule has a test that was red before your change | `projects/<Project>/tests` |
| 2 | **The edges.** Zero, one, very many; wrong order; twice; too late; never; the far side of the planet | The same tests |
| 3 | **The enemy.** The other side lies: wrong sizes, wrong numbers, not their land | Tests with bytes and commands that nobody honest sends |
| 4 | **Everything.** The complete run, on macOS and on Linux | `ctest --preset debug` |
| 5 | **The world.** A server with twenty bots, and two players who see each other do it | `vw_server`, `vw_bot`, `vw_story`, see [Build and test](docs/Build.md) |
| 6 | **The bad day.** Late and lost packets, a server that restarts, a device that sleeps | `Headless.BadLinks` and tests like it |
| 7 | **Your own eyes.** Start the app and do what a player would do, by hand. Keep a picture | Mac, simulator or device |
| 8 | **The price.** What it costs, before and after | [Keeping the app fast](docs/Performance.md) |

Then the rules around it:

- **A repaired fault gets a test that shows the fault.** Run it without your repair once. If it is
  green then, it tests something else.
- **Find the cause, not a place where it goes away.** Say in the pull request what it was and how you
  know.
- **A test that fails now and then is red.** Find out why. Never run it until it is green, and never
  raise its time limit without a reason that you measured.
- **No test goes away in silence.** If a test has to go, your message names it.
- **After you bring your branch up to date,** build again, and run the tests of what both sides changed.
- **"It should work" is not a result.** Write "tested on a Mac, not on a headset" if that is how it is.

## Fast

A headset wants a new picture every 11 ms, for each eye, all the time.

**No feature without its price.** Each one is measured on four accounts: CPU, GPU, RAM and VRAM, before
and after, for one and for many. The numbers go into [What each feature costs](docs/Costs.md) in the same
pull request. Without them it is not merged.

- Measure before and after, on the same machine, with nothing else running, several times. Give the
  middle and the spread. One run proves nothing.
- Say where a number comes from: measured, calculated or guessed. A number from a Mac is not a number
  from a headset.
- Nothing on the path of a picture waits: no files, no network, no locks, no memory that is asked for
  anew. Heavy work goes beside it.
- Nothing goes into memory before it is used, and it leaves when nobody needs it any more.
- Things far away are drawn simpler, and nobody should see the change.
- **Make it cheaper, do not take it away.** A feature that costs too much gets faster with the same look.

## Safe

- **The server decides.** A device says what it wants, never what is so. Bytes from outside are
  checked for shape and then for every value.
- No keys, passwords, names, addresses of homes or machines, and no pictures of real people in the
  repository, also not in tests, logs or messages.
- Where people are, and what they say, is told only to those who may know. [Privacy](docs/Privacy.md)
  changes together with the code.
- **You found a hole?** Do not write in public how to use it. Open an issue that only says "I would
  like to report a security problem", and we find a private way.

## Clear

- Files stay under 250 lines, with one class and one job. `Structure.Repository` checks that.
- A comment says what the code cannot: a unit, a limit, a reason.
- Words that people read are short and plain. A child of twelve should understand them.
- A new feature comes with its page in `docs/`, and with a line there when it changes.
- The README stays an overview for strangers: no instructions in it.

## Pictures, models and code of others

Only what its maker allows for any use: your own work, CC0, or code under MIT, Apache 2.0, BSD or a
licence like these. Add it to [the list](docs/Notices.md); `Notices.NothingIsMissing` checks that.
Nothing from games or films. What you send in comes under the [MIT License](LICENSE).

## The pull request

- One change, one subject. Repairs that you found on the way get a pull request of their own.
- The first line of a commit says what is different now: "Let people sit on chairs". Then why, if
  that is not plain. The message ends there: no signatures, no links to tools.
- Fill in this:

```
What is different for a player or a developer:
How I know that it works (commands, numbers, a picture):
What it costs, before and after:
  CPU ... ms   GPU ... ms   RAM ... MB   VRAM ... MB
What I did not test:
```

- It is merged when the checks are green and somebody else has tried it.

## A good bug report

What you did, what you saw, what you expected, how often, which device and version. A film of ten
seconds is worth more than a page. See [Help and contact](docs/Support.md).
