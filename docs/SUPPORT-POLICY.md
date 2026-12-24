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
| `0.N.P.S` | An **emergency sub-release**, only for a critical security fix that must not wait for the next scheduled release: the fourth number counts up from 1 after the latest fix release `0.N.P` of that line, for example `0.3.20.1`, then `0.3.20.2`. It carries nothing else, no ordinary fixes and no features. It does not use up a patch number: the next scheduled release is a normal release as always, still `0.3.21`, and contains everything the sub-releases fixed plus its own normal fixes. |

A fix release takes upstream's own point release of the KWin series while upstream publishes them. When
upstream has stopped, or for a series it does not keep fixing, we cherry-pick individual fixes from
upstream's stable branch ourselves.

## Calendar

Fix releases are published on the **1st of the month**, always, for consistency. That includes public holidays
(for example 1 January): the release automation and the maintainer cover holidays, so the day does not move.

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

## Extended branch (X)

An Ubuntu flavor's LTS release is supported for **three years**. A yearly release is normally supported only
until the next one is published (about one year), so a yearly release that a flavor ships as its LTS needs two
more years of fixes. The **extended branch (X)** provides them. X is not a different desktop and not a newer
KWin: it is the same yearly release, kept alive with more fix releases.

| Support year | Releases of the yearly release `0.N.0` | Count |
|---|---|---|
| Year 1 (initial support) | `0.N.1` to `0.N.10` (the monthly fix releases above) | 10 |
| Year 2 (X) | `0.N.11` to `0.N.20` | 10 |
| Year 3 (X) | `0.N.21` to `0.N.30` | 10 |

Rules for X:

- **Fixes only.** No new features, no change of KWin series, no change of the package set. This is the same
  rule as for the monthly fix releases.
- **Cadence.** The same as in year one: ten scheduled fix releases a year, on the 1st of the month from January
  through October. The two months at the end of every year, **November and December, have no scheduled release,
  and this applies to X releases too**: the gap is the same for every maintained line, and an X line gets no
  December release of its own (December belongs to the next yearly `0.N.0`). The gap is working time, not a break
  in support: the next X release (the one on 1 January) simply bundles the security fixes that upstream published
  during the two months of the gap into one release. A **critical** fix does not wait for it: it goes out at once as
  a sub-release (`0.N.P.1`, see "Version numbers") of the last X release.
- **Source of the fixes.** More cherry-picking. When upstream has stopped publishing point releases of the KWin
  series, the fixes are picked one by one from upstream's stable branch and from SmechDesktop's own `main`
  branch, with the recording and review rules below. We control both the desktop and the flavor packaging
  that ships it, so a fix needs no outside agreement to be released.
- **Which release gets X.** The **December release of every odd year**, every two years, is an LTS release and a
  SmechDesktop X release: `0.3.0` (2027-12-20), `0.5.0` (December 2029), `0.7.0` (December 2031), and so on. It
  is the release a flavor ships for the Ubuntu LTS of the following April (`0.3.0` for 28.04). Every other
  yearly release (`0.2.0`, `0.4.0`, `0.6.0`, ...) is supported until the next one is published, as before.
- **Overlap.** The X releases of one LTS line run next to the fix releases of the later yearly releases. For
  example in 2029 the maintainers publish `0.3.11` to `0.3.20` (X, year 2) and `0.4.1` to `0.4.10`, and in 2030
  `0.3.21` to `0.3.30` (X, year 3) and `0.5.1` to `0.5.10`. At most three lines are maintained at once.
- **Not a promise yet.** There is no flavor today and no application has been made. Until there is, X is the
  plan for how an LTS flavor release would be kept supported, not a commitment to users.

## Interim releases

An official Ubuntu flavor cannot skip the interim (non-LTS) releases, so a SmechDesktop flavor would take part in
**every** Ubuntu release, April and October. An interim release is supported for nine months.

- **Which version an Ubuntu release gets.** The newest yearly release at that Ubuntu release's feature freeze. The
  April LTS gets the X release of the December before it (`0.3.0` for 28.04); the interims get `0.2.x`
  (27.04 and 27.10), `0.3.x` (28.10), `0.4.x` (29.04 and 29.10), and so on.
- **April interims** need nothing extra. Their support ends in January of the following year, after the December
  release, so the ordinary fix releases cover them.
- **October interims** live until the following July, past the end of the yearly line they ship.
  They get **R releases** (see below).
- **Release milestones.** Each Ubuntu cycle brings its own milestones (feature freeze, beta, release candidate,
  final) and the image testing that goes with them, for interims as much as for the LTS. The team plans these as
  part of its work.

### R releases

An **R release** is a fix release of a non-X yearly release made only for an October interim. It is a fork of that
line, taken after its last ordinary fix release, and keeps the same version series: not a new desktop and not a
newer KWin.

| Ubuntu release | Line it ships | Ordinary fix releases | R releases |
|---|---|---|---|
| 27.10 | `0.2.x` | `0.2.1` to `0.2.10` | `0.2.11` to `0.2.17`, January to July 2028 |
| 29.10 | `0.4.x` | `0.4.1` to `0.4.10` | `0.4.11` to `0.4.17`, January to July 2030 |

- **Fixes only**, under the same rules as X.
- **Seven releases**, on the 1st of the month from January through July. A critical security fix goes out at once as
  a sub-release, as on every maintained line.
- **Only for the October interim.** Everyone else moves to the next yearly release.
- An October interim that ships an X line (28.10 ships `0.3.x`) needs no R releases: X already covers it.

## Archive users and the update process (once there is a flavor)

A release is *published* on the 1st of the month in SmechDesktop's own repository and PPA. Users of an Ubuntu
flavor get their packages from the Ubuntu archive instead, and an update to a released Ubuntu series goes through
Canonical's process for stable release updates (SRU: a bug report, review by the SRU team, a period in
`-proposed`, and verification) before it reaches them. For archive users a fix release therefore arrives some time
after the 1st, not on it. Emergency sub-releases would go through Canonical's security process instead.

**The X releases are where we go through all of these processes, for every one of their fixes.** An X release is
the one a flavor ships as its LTS, so it is the one whose archive users depend on us for three years; its fix
releases are prepared early enough for the SRU period to end close to the 1st, and its sub-releases are
coordinated with Canonical's security team. This is a plan, not a promise, until there is a flavor.

**We will ask Canonical for a standing exception for the monthly fix releases** (a "microrelease" exception, of the
kind KDE's Plasma bug-fix releases have for Kubuntu), so that each monthly SRU does not need its whole justification
argued again: the release contains only upstream's fixes or reviewed cherry-picks, recorded as required below. The
exact conditions of such an exception have to be checked on Ubuntu's SRU documentation before the application.

An Ubuntu LTS flavor release only ever ships an X release: that is what X is for, and the non-X yearly releases
(`0.2.x`, `0.4.x`, `0.6.x`, ...) never land in an LTS. They do land in interim releases, so their fixes, R releases
included, go through the same SRU and security processes (see "Interim releases"). Every yearly
release is also published on the 1st in the repository and the PPA as before.

## Security fixes

- A critical security fix for KWin does **not** wait for the first of the month. It is released as soon as
  a fix is available and has been tested, as a **sub-release** (`0.N.P.1`, `0.N.P.2`, ... see "Version numbers"),
  for every maintained line, X releases included. This also applies in November and December, after the last
  scheduled fix release.
- Security fixes that are not critical wait for the next scheduled fix release. After the two-month gap at the end
  of the year that release bundles everything upstream published in the gap into one release (see the extended
  branch for X).
- Fixes are supported for a yearly release until the next yearly release is published. There are two exceptions:
  the release that a flavor ships as its LTS, which stays supported for three years through X, and a release that an
  October interim ships, which is supported until July of the following year through R releases (see above).
- We watch KDE's security advisories and the Debian and Ubuntu security trackers for KWin.

## What every release states

Each yearly release notes:

1. The **KWin series** it ships (for example "6.6 series").
2. The **minimum Qt and KDE Frameworks versions** it needs from the base system. KWin is isolated in its
   own prefix, but the libraries underneath are the base system's. These numbers are upstream's: they are the
   ones the KWin series sets in its own `CMakeLists.txt` (`QT_MIN_VERSION`, `KF6_MIN_VERSION`), not something we
   measure. For `0.2.0` (KWin 6.6, checked on 6.6.7) they are **Qt 6.10.0** and **KDE Frameworks 6.22.0**.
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
- Support for a yearly release after the next one is published, except the extended branch (X) of a flavor's
  LTS release (the December release of every odd year) and the R releases for a flavor's October interim.
- Fixes for components other than KWin through this schedule. Other components follow their own packages in
  the archive.

## Proposed conditions for the standing exception (a template, to be customized to Canonical's conditions)

This is a universal starting point, not a fixed list: Canonical has been asked, and the conditions below are adjusted
to whatever it answers.

The exception is asked for on the basis of **SmechDesktop's own QA**: the team that makes the monthly fix releases is
also the one that tests them, and projects that hold a microrelease exception cherry-pick fixes as well. This is
what the KWin fork is for (`kwin-smechdesktop`: the branch `upstream/6.6` follows upstream's series and `smech/6.6`
carries our fixes on top, see `docs/KWIN-FORK.md` in the `kwin-smechdesktop` repository): the cherry-picked fixes are applied, reviewed and tested in a
tree we maintain, and each release is cut from it. For `0.2.x` (KWin 6.6) no picks of our own are expected: upstream
still ships fixes for 6.6, and the fix releases take upstream's point releases. The fork's own picking is for later
KWin series, once upstream has stopped fixing them. What we offer for the monthly fix releases of every line that a supported Ubuntu release ships (the X line and the
lines in interims, R releases included):

1. **Fixes only.** No new features, no change of KWin series, no change of the package set.
2. **Every change recorded and reviewed.** Each fix has the upstream commit, why it was chosen, who chose it and the
   release it first appeared in (see "Rules for cherry-picked fixes"). A person has looked at every fix.
3. **A fixed schedule.** Ten releases a year on the 1st, January through October; nothing scheduled in November and
   December; emergency sub-releases only for critical security fixes.
4. **No effect on the rest of the archive.** KWin lives in the private prefix `/usr/lib/kwin-smechdesktop`, so it
   neither replaces Ubuntu's KWin nor changes libraries that other packages use.
5. **A test plan for every release**, with the results written into the SRU bug: the package checks, the UI test in
   the nested session, and a manual smoke test.
6. **Named contacts** for the SRU bugs: the uploaders who answer Canonical's questions.

## Open items

- Whether Canonical accepts these conditions, and any further conditions it sets (decided: we will ask; not asked
  yet). The exact rules of such an exception have to be read in Ubuntu's SRU documentation before the application.

## Notes on the X release timing

The X releases follow the same 1st-of-the-month pattern as the monthly fix releases (January through October),
starting in the January after the LTS release's first year. The flavor's archive deadlines (feature freeze and beta
of the following April) come a few months after a December release; the team's assessment is that the release can
be packaged and shipped in time. That assessment is to be confirmed against the actual dates of the Ubuntu cycle
before the first application.
