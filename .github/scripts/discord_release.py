#!/usr/bin/env python3
"""Announce a GitHub release on the TRE Discord server.

Reads the release as JSON on stdin, as printed by
    gh release view <tag> --json tagName,name,url,body,isPrerelease
and posts it through a Discord webhook:

- stable releases go to #releases (DISCORD_RELEASES_WEBHOOK) and ping DISCORD_RELEASE_PING_ROLE;
- pre-releases go to #testing (DISCORD_TESTING_WEBHOOK) and ping DISCORD_TESTER_ROLE.

The webhook URLs and role ids are set up by the tre-discord setup script. A missing webhook is not
an error: the script says so and exits 0, so a fork or a repo without the secrets still releases.
Standard library only.
"""

from __future__ import annotations

import json
import os
import re
import sys
import time
import urllib.error
import urllib.request

BRAND_COLOR = 0xF2A900
TITLE_LIMIT = 256
DESCRIPTION_LIMIT = 4096
USER_AGENT = "TRE release announcer (https://github.com/ZsombiiHUN/tactical-radio-environment)"
MAX_ATTEMPTS = 5


def to_discord_markdown(body: str, repo_url: str) -> str:
    """Make GitHub release notes read well in a Discord embed."""
    text = body.replace("\r\n", "\n").strip()
    # Release notes link to issues and other releases relative to the release page.
    text = text.replace("](../../", f"]({repo_url}/")
    # Embed descriptions do not render headings; show them as bold lines.
    text = re.sub(r"^#{1,6}\s+(.+?)\s*#*$", r"**\1**", text, flags=re.MULTILINE)
    return text


def fit(text: str, limit: int, tail: str) -> str:
    """Cut text at a line break so that text plus tail fits in limit characters."""
    if len(text) + len(tail) <= limit:
        return text + tail
    room = limit - len(tail) - len("\n…")
    cut = text.rfind("\n", 0, room)
    if cut < room // 2:
        cut = room
    return text[:cut].rstrip() + "\n…" + tail


def build_message(release: dict, repo_url: str, role_id: str | None) -> dict:
    tag = release["tagName"]
    name = release.get("name") or f"TRE {tag}"
    url = release["url"]
    prerelease = bool(release.get("isPrerelease"))

    headline = f"**{name}** is ready for testing." if prerelease else f"**{name}** is out."
    links = f"\n\n[Download and full release notes]({url})"
    notes = to_discord_markdown(release.get("body") or "", repo_url)

    embed = {
        "title": name[:TITLE_LIMIT],
        "url": url,
        "color": BRAND_COLOR,
        "description": fit(notes, DESCRIPTION_LIMIT, links),
        "footer": {
            "text": "Release candidate: for testing, not for regular play."
            if prerelease
            else "Everyone on a server, and the server itself, should run the same TRE version.",
        },
    }
    message: dict = {"embeds": [embed], "allowed_mentions": {"parse": []}}
    if role_id:
        message["content"] = f"<@&{role_id}> {headline}"
        message["allowed_mentions"]["roles"] = [role_id]
    else:
        message["content"] = headline
    return message


def post(webhook_url: str, message: dict) -> None:
    data = json.dumps(message).encode("utf-8")
    for attempt in range(1, MAX_ATTEMPTS + 1):
        request = urllib.request.Request(
            f"{webhook_url}?wait=true",
            data=data,
            method="POST",
            headers={"Content-Type": "application/json", "User-Agent": USER_AGENT},
        )
        try:
            with urllib.request.urlopen(request, timeout=30) as response:
                response.read()
                return
        except urllib.error.HTTPError as err:
            detail = err.read().decode("utf-8", "replace")
            retryable = err.code == 429 or err.code >= 500
            if not retryable or attempt == MAX_ATTEMPTS:
                raise RuntimeError(f"Discord answered HTTP {err.code}: {detail}") from None
            delay = 2.0 ** attempt
            if err.code == 429:
                try:
                    delay = float(json.loads(detail).get("retry_after", delay)) + 0.5
                except (ValueError, AttributeError):
                    pass
        except urllib.error.URLError as err:
            if attempt == MAX_ATTEMPTS:
                raise RuntimeError(f"Could not reach Discord: {err.reason}") from None
            delay = 2.0 ** attempt
        time.sleep(delay)


def main() -> int:
    release = json.load(sys.stdin)
    prerelease = bool(release.get("isPrerelease"))
    channel = "#testing" if prerelease else "#releases"
    webhook_url = os.environ.get("DISCORD_TESTING_WEBHOOK" if prerelease else "DISCORD_RELEASES_WEBHOOK", "").strip()
    role_id = os.environ.get("DISCORD_TESTER_ROLE" if prerelease else "DISCORD_RELEASE_PING_ROLE", "").strip()

    if not webhook_url:
        print(f"::notice::No Discord webhook for {channel} is set up; not announcing {release['tagName']}.")
        return 0
    if not webhook_url.startswith("https://discord.com/api/webhooks/"):
        print(f"::error::The Discord webhook for {channel} is not a discord.com webhook URL.")
        return 1
    if role_id and not role_id.isdigit():
        print(f"::warning::Ignoring the ping role for {channel}: '{role_id}' is not a role id.")
        role_id = ""

    server = os.environ.get("GITHUB_SERVER_URL", "https://github.com")
    repo = os.environ.get("GITHUB_REPOSITORY", "ZsombiiHUN/tactical-radio-environment")
    try:
        post(webhook_url, build_message(release, f"{server}/{repo}", role_id or None))
    except RuntimeError as err:
        print(f"::error::Announcing {release['tagName']} on Discord failed: {err}")
        return 1
    print(f"Announced {release['tagName']} in {channel}{' with a ping' if role_id else ''}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
