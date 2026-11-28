# PlatformIO pre-build step: turn ../settings.toml into include/settings.h, so
# the sign's settings stay in the one file. Strings become string literals and
# whole numbers become ints, each as a #define named after its key.
import os
import re

Import("env")  # noqa: F821  (provided by PlatformIO)

project = env["PROJECT_DIR"]  # noqa: F821
# Set the SIGN_SETTINGS environment variable to build from a different file.
source = os.environ.get("SIGN_SETTINGS") or os.path.join(project, "..",
                                                         "settings.toml")
target = os.path.join(project, "include", "settings.h")

lines = ["// Generated from settings.toml by gen_settings.py. Do not edit.",
         "#pragma once"]
with open(source, encoding="utf-8") as f:
    for raw in f:
        match = re.match(r'\s*([A-Z0-9_]+)\s*=\s*(.+?)\s*$', raw)
        if not match:
            continue
        key, value = match.groups()
        if value.startswith('"'):
            text = value[1:value.rindex('"')]
            text = text.replace("\\", "\\\\").replace('"', '\\"')
            lines.append('#define %s "%s"' % (key, text))
        else:
            value = value.split("#")[0].strip()  # allow a trailing comment
            if re.match(r"-?\d+$", value):
                lines.append("#define %s %s" % (key, value))

content = "\n".join(lines) + "\n"
old = open(target, encoding="utf-8").read() if os.path.exists(target) else ""
if content != old:
    with open(target, "w", encoding="utf-8", newline="\n") as f:
        f.write(content)
