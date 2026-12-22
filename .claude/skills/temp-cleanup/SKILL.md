---
name: temp-cleanup
description: Free the space this project's Claude sessions use in /tmp, keep only what later work needs (moved into the project's git-ignored work folder, since /tmp is wiped on reboot), and report how much was freed and kept. Use when asked to clean up /tmp, temp files or the scratchpad, free disk space or memory, or before a reboot, e.g. "get rid of what you don't need in /tmp", "clean up temp".
---

# Clean up temporary files

`/tmp` on this machine is a tmpfs: it lives in RAM and is wiped on reboot. Anything worth keeping
belongs in the project, not there.

## 1. Measure

```bash
findmnt -no FSTYPE,SIZE /tmp; du -sh /tmp 2>/dev/null
du -sh /tmp/claude-$(id -u)/* 2>/dev/null | sort -h | tail
```

Then list this project's folder, `/tmp/claude-<uid>/<project path with / replaced by ->/`,
session by session, and the biggest items in each scratchpad (`du -sh -- * | sort -h`). Look
inside every folder before deciding: names alone don't say what something is.

## 2. Decide what to keep

Only touch this project's folder under `/tmp/claude-<uid>/`. Leave everything else alone: other
projects' sessions, other programs' temp files, sockets and pipes. Mention the big ones in the
report instead.

- **Delete** anything that can be regenerated or is finished: snapshots, frame dumps, scratch
  copies of game or test folders, build trees, logs of finished runs, old task output.
- **Keep** what later work reuses and is slow or impossible to recreate: frozen reference copies,
  coverage or input lists, baseline results to compare against. Ask yourself what the next
  session would have to rebuild, and how long that takes.
- Don't delete output of a background task that is still running.

## 3. Move what's kept into the project

Move it into the project's local work folder (for this project, `recomp/work/`; elsewhere, an
existing equivalent, or a new `work/` next to the code that uses it). Make sure `.gitignore`
covers that folder. If it doesn't, add it. Don't leave kept files in `/tmp`.

If the project's docs or memory say where this data lives, update them, so later sessions look
there first instead of rebuilding it in `/tmp`.

## 4. Delete and report

Measure the scratch folders with `du -sb` before and after deleting, and report:

- how much was freed, and what it was (one line per kind of thing);
- what is kept, where, its size, and what each item is for;
- what else is large in `/tmp` but wasn't touched, and whose it seems to be.

Write sizes the way `du -h` / `numfmt --to=iec` do (21G, 15M). `du` errors about
`systemd-private-*` folders are permission noise, not failures.
