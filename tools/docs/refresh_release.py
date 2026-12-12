#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Refresh the release data of the site from GitHub (docs/ci.md, "Release data for the Downloads page").

    python tools/docs/refresh_release.py [--root .]

It makes one request to the GitHub API for the releases of the repository that `repo_url` of mkdocs.yml names (pre-releases
included, drafts not), and rewrites tools/docs/release/release.json from the newest one: its tag, date, pre-release flag, address and
files. The file is written only after everything has been read, so a failure leaves it as it was.

Limits: the API answer may be 16 MiB, the request has 15 seconds, and only https is used. A redirect is followed only to github.com,
api.github.com and a subdomain of githubusercontent.com. The token `GH_TOKEN` or `GITHUB_TOKEN`, when one is set, goes to the API as a
Bearer header and nowhere else: not to another host after a redirect. It is never printed.

This is the one command that uses the network. The site build, its checks and the tests do not. The standard library is all it needs.
"""

from __future__ import annotations

import argparse
import json
import os
import sys
import urllib.error
import urllib.request
from collections.abc import Callable
from http.client import HTTPException
from pathlib import Path
from urllib.parse import urljoin, urlsplit

HERE = Path(__file__).resolve().parent
for folder in (HERE, HERE.parent / "ci"):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))

import site_address  # noqa: E402  (tools/ci)
import site_release_hook as hook  # noqa: E402  (this folder)

ROOT = HERE.parents[1]

USER_AGENT = "arinc-data-loader-docs"
TIMEOUT_SECONDS = 15
PAGE_SIZE = 100
MAX_API_BYTES = 16 * 1024 * 1024

API_HOSTS = frozenset({"api.github.com", "github.com"})
DOWNLOAD_HOST_SUFFIX = ".githubusercontent.com"


class RefreshError(Exception):
    """The release data could not be refreshed. Nothing was changed."""


# -- the network ---------------------------------------------------------------------------------------------------------


def host_allowed(url: str) -> bool:
    """True for an https address on GitHub's own hosts."""
    parts = urlsplit(url)
    host = (parts.hostname or "").lower()
    return parts.scheme == "https" and (host in API_HOSTS or host.endswith(DOWNLOAD_HOST_SUFFIX))


class SafeRedirect(urllib.request.HTTPRedirectHandler):
    """Follow a redirect to GitHub's hosts only, and never take the token to another host."""

    def redirect_request(self, req, fp, code, msg, headers, newurl):  # noqa: ANN001, ANN201 (urllib's own signature)
        absolute = urljoin(req.full_url, newurl)
        if not host_allowed(absolute):
            raise urllib.error.URLError(f"a redirect to {urlsplit(absolute).hostname or 'no host'} was refused (https and GitHub's hosts only)")
        followed = super().redirect_request(req, fp, code, msg, headers, absolute)
        if followed is not None and urlsplit(absolute).hostname != urlsplit(req.full_url).hostname:
            followed.remove_header("Authorization")
        return followed


_OPENER = urllib.request.build_opener(SafeRedirect)


def open_url(request: urllib.request.Request, timeout: float):  # noqa: ANN201
    """The one place that opens a connection. The tests replace it."""
    if urlsplit(request.full_url).scheme != "https":
        raise urllib.error.URLError("only https addresses are used")
    return _OPENER.open(request, timeout=timeout)


def token_from_environment() -> str:
    return os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN") or ""


def read_limited(response: object, limit: int, what: str) -> bytes:
    data = response.read(limit + 1)  # type: ignore[attr-defined]
    if len(data) > limit:
        raise ValueError(f"{what} is larger than {limit} bytes")
    return bytes(data)


def fetch_releases(repo: str) -> object:
    """The newest releases (one page, newest first) from the GitHub API, decoded."""
    headers = {"Accept": "application/vnd.github+json", "User-Agent": USER_AGENT}
    token = token_from_environment()
    if token:
        headers["Authorization"] = f"Bearer {token}"
    request = urllib.request.Request(f"https://api.github.com/repos/{repo}/releases?per_page={PAGE_SIZE}", headers=headers)
    with open_url(request, TIMEOUT_SECONDS) as response:
        return json.loads(read_limited(response, MAX_API_BYTES, "the answer of the GitHub API").decode("utf-8"))


# -- what to keep --------------------------------------------------------------------------------------------------------


def release_record(entries: object, repo: str) -> dict[str, object]:
    """The record of release.json for the first published release (a draft has no tag to download from yet), with every address
    checked to be one of `repo`'s releases and the files sorted by name."""
    prefix = f"https://github.com/{repo}/releases/"
    published = [entry for entry in entries if not (isinstance(entry, dict) and entry.get("draft") is True)] if isinstance(entries, list) else []
    if not published:
        raise RefreshError(f"the GitHub API returned no published release for {repo}")
    entry = published[0]
    if not isinstance(entry, dict):
        raise RefreshError("the first release must be a JSON object")

    def text(value: object, where: str) -> str:
        if not isinstance(value, str) or not value:
            raise RefreshError(f"{where} must be a non-empty string")
        return value

    def address(value: object, where: str) -> str:
        found = text(value, where)
        if not found.startswith(prefix):
            raise RefreshError(f"{where} '{found}' does not start with {prefix}")
        return found

    prerelease = entry.get("prerelease")
    if not isinstance(prerelease, bool):
        raise RefreshError("the release has no boolean 'prerelease'")
    listed = entry.get("assets")
    if not isinstance(listed, list):
        raise RefreshError("the release 'assets' must be a JSON array")

    assets: list[dict[str, object]] = []
    for index, raw in enumerate(listed):
        if not isinstance(raw, dict):
            raise RefreshError(f"assets[{index}] must be a JSON object")
        size = raw.get("size")
        if isinstance(size, bool) or not isinstance(size, int) or size < 0:
            raise RefreshError(f"assets[{index}].size must be a non-negative integer")
        assets.append(
            {
                "name": text(raw.get("name"), f"assets[{index}].name"),
                "size": size,
                "url": address(raw.get("browser_download_url"), f"assets[{index}].download URL"),
            }
        )
    assets.sort(key=lambda asset: str(asset["name"]))

    return {
        "tag": text(entry.get("tag_name"), "the release 'tag_name'"),
        "prerelease": prerelease,
        "published_at": text(entry.get("published_at"), "the release 'published_at'"),
        "html_url": address(entry.get("html_url"), "the release 'html_url'"),
        "assets": assets,
    }


def repo_of(root: Path) -> str:
    """`owner/name` from `repo_url` of mkdocs.yml, the one place that holds it."""
    parts = urlsplit(site_address.repo_url(root))
    name = parts.path.strip("/")
    if parts.scheme != "https" or parts.netloc != "github.com" or name.count("/") != 1:
        raise RefreshError(f"repo_url of mkdocs.yml must be https://github.com/<owner>/<name>, not {site_address.repo_url(root)!r}")
    return name


def refresh(root: Path, repo: str | None = None, fetch: Callable[[str], object] | None = None) -> Path:
    """Rewrite release.json. Returns its path. `fetch` is the network, and the tests give their own."""
    repo = repo if repo is not None else repo_of(root)
    fetch = fetch if fetch is not None else fetch_releases
    try:
        entries = fetch(repo)
    except (OSError, ValueError, HTTPException) as error:
        raise RefreshError(f"could not fetch the releases of {repo}: {error}") from None
    record = release_record(entries, repo)

    folder = root / hook.RELEASE_DIR
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / hook.RELEASE_NAME
    path.write_bytes((json.dumps(record, indent=1) + "\n").encode("utf-8"))
    return path


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=Path, default=ROOT, help="the repository (default: this checkout)")
    args = parser.parse_args(argv)
    try:
        path = refresh(args.root.resolve())
    except (RefreshError, ValueError, OSError) as error:
        print(f"refresh_release: {error}", file=sys.stderr)
        return 1
    print(f"refresh_release: wrote {path.relative_to(args.root.resolve()).as_posix()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
