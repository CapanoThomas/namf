Import("env")

# Build-time configuration of this fork's update source and version.
#
# NAM_GITHUB_REPO  - "owner/repo" serving firmware in GitHub Releases.
#                    Taken from env var NAM_GITHUB_REPO, then GITHUB_REPOSITORY
#                    (set automatically in GitHub Actions), then [common] github_repo
#                    in platformio.ini. When empty, automatic updates are disabled.
# NAM_FW_VERSION   - overrides SOFTWARE_VERSION (release workflow uses the git tag).

import os

try:
    import configparser
except ImportError:
    import ConfigParser as configparser

config = configparser.ConfigParser()
config.read("platformio.ini")

repo = os.environ.get("NAM_GITHUB_REPO") or os.environ.get("GITHUB_REPOSITORY") or ""
if not repo and config.has_option("common", "github_repo"):
    repo = config.get("common", "github_repo").strip()

defines = []
if repo:
    print("NAMF: updates from GitHub Releases of " + repo)
    defines.append(("NAM_GITHUB_REPO", env.StringifyMacro(repo)))
else:
    print("NAMF: github_repo not set - automatic updates disabled")
    defines.append(("NAM_GITHUB_REPO_DISABLED", 1))

version = os.environ.get("NAM_FW_VERSION", "").strip()
if version:
    print("NAMF: firmware version " + version)
    defines.append(("SOFTWARE_VERSION", env.StringifyMacro(version)))

env.Append(CPPDEFINES=defines)
