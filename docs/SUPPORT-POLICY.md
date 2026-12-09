# Release and support policy

This is the promise SmechDesktop makes about how often it releases and how long a release keeps getting
fixes. It exists because the desktop's most security-sensitive component, the compositor (KWin), must not be
left on a version that nobody fixes any more.

## Why a fixed yearly cycle

A Debian or Ubuntu release freezes its desktop for months and then lives for years, while KDE ships a new
feature release several times a year. A desktop that follows its base system therefore spends much of its
life on a KWin series upstream no longer looks after. SmechDesktop does not follow its base system's
freeze. It ships its own KWin (package `kwin-smechdesktop`, installed in the private prefix
`/usr/lib/kwin-smechdesktop`) and moves to a new KWin series every year.

## Version numbers

`MAJOR.MINOR.PATCH`, for example `0.3.4`:

| Part | Meaning |
|---|---|
| `0.N.0` | The **yearly release**. It names the KWin series it ships and may change the package set, the look and the behavior. |
| `0.N.1` to `0.N.10` | **Monthly fix releases.** They contain fixes only: no new features, no change of KWin series. |

A fix release takes upstream's own point release of the KWin series while upstream publishes them. When
upstream has stopped, or for a series it does not keep fixing, we cherry-pick individual fixes from
upstream's stable branch ourselves.

## Calendar

Fix releases are published on the **1st of the month**.

### First cycle (exceptional: it starts in January)

| Release | Date |
|---|---|
| `0.2.0` | 2027-01-07 |
| `0.2.1` to `0.2.9` | the 1st of February through October 2027 (nine releases) |
| November 2027 | no scheduled fix release; release preparation |
| `0.3.0` | 2027-12-20 |

### Every later cycle

| Release | Date |
|---|---|
| `0.N.0` | December; the day is chosen each year |
| `0.N.1` to `0.N.10` | the 1st of January through October (ten releases) |
| November | no scheduled fix release; release preparation |
| `0.(N+1).0` | the following December |

The two months at the end of each cycle are working time for the next yearly release. They are not a
period without support (see the next section).

## Security fixes

- A critical security fix for KWin does **not** wait for the first of the month. It is released as soon as
  a fix is available and has been tested, as an extra fix release. This also applies in November and
  December, after the last scheduled fix release.
- Fixes are supported for a yearly release until the next yearly release is published.
- We watch KDE's security advisories and the Debian and Ubuntu security trackers for KWin.

## What every release states

Each yearly release notes:

1. The **KWin series** it ships (for example "6.6 series").
2. The **minimum Qt and KDE Frameworks versions** it needs from the base system. KWin is isolated in its
   own prefix, but the libraries underneath are the base system's.
3. The **base systems** it is tested on.

## Rules for cherry-picked fixes

Whatever tool is used to find them, every cherry-picked fix is recorded with:

- the upstream commit it comes from (hash and link);
- why it was chosen, and by whom;
- the release it first appeared in.

A fix is never applied without a person having looked at it. Selecting fixes automatically is a convenience
for the reviewer, not a replacement for review.

## What is not promised

- New features in fix releases.
- Support for a yearly release after the next one is published.
- Fixes for components other than KWin through this schedule. Other components follow their own packages in
  the archive.

## Open items

- Whether the 1st of the month stays as the fix-release day when it falls on a public holiday (for example
  1 January) is undecided.
- The minimum Qt and KDE Frameworks versions for `0.2.0` have not been measured yet.
