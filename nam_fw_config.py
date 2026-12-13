Import("env")

# Build-time configuration of this fork's update source and version.
#
# NAM_UPDATE_BASE_URL - base URL (plain HTTP) serving version.txt and
#                       esp8266_<lang>.bin. Taken from env var NAM_UPDATE_BASE_URL,
#                       then [common] update_base_url in platformio.ini.
#                       When empty, automatic updates are disabled.
#                       Firmware itself must be RSA signed (see release workflow).
# NAM_FW_VERSION      - overrides SOFTWARE_VERSION (release workflow uses the git tag).

import os

try:
    import configparser
except ImportError:
    import ConfigParser as configparser

config = configparser.ConfigParser()
config.read("platformio.ini")

base_url = os.environ.get("NAM_UPDATE_BASE_URL", "").strip()
if not base_url and config.has_option("common", "update_base_url"):
    base_url = config.get("common", "update_base_url").strip()

defines = []
if base_url:
    print("NAMF: updates from " + base_url)
    defines.append(("NAM_UPDATE_BASE_URL", env.StringifyMacro(base_url)))
else:
    print("NAMF: update_base_url not set - automatic updates disabled")
    defines.append(("NAM_UPDATE_DISABLED", 1))

version = os.environ.get("NAM_FW_VERSION", "").strip()
if version:
    print("NAMF: firmware version " + version)
    defines.append(("SOFTWARE_VERSION", env.StringifyMacro(version)))

env.Append(CPPDEFINES=defines)
