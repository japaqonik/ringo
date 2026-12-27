"""PlatformIO script: writes the commit a build comes from to firmware_version.h.

FIRMWARE_MODIFIED is true when files that end up in the firmware have changes
that are not committed, so the commit alone does not describe the build.
"""
import os
import subprocess

Import("env")  # noqa: F821, provided by PlatformIO

INPUTS = ["src", "lib", "include", "platformio.ini", "tools/firmware_version.py", ":(exclude)*.md"]


def git(*args):
    return subprocess.run(["git", *args], cwd=env.subst("$PROJECT_DIR"),  # noqa: F821
                          capture_output=True, text=True, check=True).stdout.strip()


try:
    commit = git("rev-parse", "--short=7", "HEAD")
    modified = bool(git("status", "--porcelain", "--untracked-files=all", "--", *INPUTS))
except (OSError, subprocess.CalledProcessError):
    commit, modified = "unknown", False

folder = os.path.join(env.subst("$BUILD_DIR"), "generated")  # noqa: F821
path = os.path.join(folder, "firmware_version.h")
text = (f'#pragma once\n\n#define FIRMWARE_COMMIT "{commit}"\n'
        f'#define FIRMWARE_MODIFIED {"true" if modified else "false"}\n')
os.makedirs(folder, exist_ok=True)
# Written only when it changes, so an unchanged version causes no rebuild.
if not os.path.exists(path) or open(path).read() != text:
    with open(path, "w") as file:
        file.write(text)
env.Append(CPPPATH=[folder])  # noqa: F821
print(f"Firmware version: {commit}{' with uncommitted changes' if modified else ''}")
