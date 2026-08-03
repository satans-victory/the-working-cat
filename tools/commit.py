#!/usr/bin/env python3
"""Make a git commit with a backdated timestamp, following the project rule.

Rule:
  * the very first commit is dated 2026-06-28, 12:00 local time;
  * every next commit goes to the nearest calendar day after the previous
    commit on which the GitHub profile has no contributions at all
    (days with any activity are skipped); the time is always 12:00;
  * once no such free day is left before today, commits simply take the next
    calendar day after the previous commit, one day per commit.

Usage (everything that is not an option of this script goes to `git commit`):
  python3 tools/commit.py -m "Add something"
  python3 tools/commit.py --dry-run          # only print the date it would use
  python3 tools/commit.py --amend --no-edit  # keeps the date of the amended commit

Only the Python standard library is used.
"""

from __future__ import annotations

import argparse
import datetime as dt
import os
import re
import subprocess
import sys
import urllib.request

FIRST_DAY = dt.date(2026, 6, 28)
COMMIT_TIME = dt.time(12, 0)
GITHUB_USER = "satans-victory"
CONTRIB_URL = "https://github.com/users/{user}/contributions?from={year}-01-01&to={year}-12-31"


def git(*args: str, check: bool = True) -> str:
    result = subprocess.run(["git", *args], capture_output=True, text=True)
    if check and result.returncode != 0:
        sys.exit(f"git {' '.join(args)} failed:\n{result.stderr.strip()}")
    return result.stdout.strip()


def head_exists() -> bool:
    return subprocess.run(["git", "rev-parse", "--verify", "-q", "HEAD"],
                          capture_output=True).returncode == 0


def head_author_date() -> str:
    return git("log", "-1", "--format=%aI")


def busy_days(user: str, years: range) -> set[dt.date]:
    """Days with at least one public contribution on the GitHub profile."""
    days: set[dt.date] = set()
    for year in years:
        url = CONTRIB_URL.format(user=user, year=year)
        request = urllib.request.Request(url, headers={"User-Agent": "commit-date-helper"})
        with urllib.request.urlopen(request, timeout=20) as response:
            html = response.read().decode("utf-8", "replace")
        cells = re.findall(r"<td[^>]*ContributionCalendar-day[^>]*>", html)
        if not cells:
            raise RuntimeError(f"no contribution calendar found at {url}")
        for cell in cells:
            date = re.search(r'data-date="(\d{4}-\d{2}-\d{2})"', cell)
            level = re.search(r'data-level="(\d+)"', cell)
            if date and level and int(level.group(1)) > 0:
                days.add(dt.date.fromisoformat(date.group(1)))
    return days


def next_commit_day(offline: bool) -> dt.date:
    if not head_exists():
        return FIRST_DAY
    last = dt.datetime.fromisoformat(head_author_date()).date()
    day = last + dt.timedelta(days=1)
    today = dt.date.today()
    busy: set[dt.date] = set()
    if not offline:
        try:
            busy = busy_days(GITHUB_USER, range(day.year, today.year + 1))
        except Exception as error:  # network trouble, layout change, ...
            sys.exit(f"Could not read the GitHub contribution calendar: {error}\n"
                     "Re-run with --offline to just take the next calendar day.")
    first_candidate = day
    while day in busy:
        day += dt.timedelta(days=1)
    if day > today:  # no free days left: one commit per calendar day
        day = first_candidate
        print("no free days left before today, taking the next calendar day")
    if day > today:
        sys.exit(f"The next day would be {day}, which is in the future; not committing.")
    return day


def remove_appledouble_files() -> None:
    """macOS writes "._name" metadata files on exFAT/FAT drives, also inside .git,
    and git then complains about them (e.g. "non-monotonic index ._pack-*.idx").
    Git itself never creates names starting with "._", so they are safe to delete."""
    git_dir = git("rev-parse", "--git-dir")
    for folder, _, files in os.walk(git_dir):
        for name in files:
            if name.startswith("._"):
                try:
                    os.remove(os.path.join(folder, name))
                except OSError:
                    pass


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], allow_abbrev=False)
    parser.add_argument("--dry-run", action="store_true", help="print the date and exit")
    parser.add_argument("--offline", action="store_true",
                        help="do not look at the GitHub profile, take the next calendar day")
    options, commit_args = parser.parse_known_args()

    if "--amend" in commit_args and head_exists():
        stamp = head_author_date()
    else:
        day = next_commit_day(options.offline)
        stamp = dt.datetime.combine(day, COMMIT_TIME).astimezone().isoformat()

    print(f"commit date: {stamp}")
    if options.dry_run:
        return

    remove_appledouble_files()
    env = dict(os.environ, GIT_AUTHOR_DATE=stamp, GIT_COMMITTER_DATE=stamp)
    sys.exit(subprocess.run(["git", "commit", *commit_args], env=env).returncode)


if __name__ == "__main__":
    main()
