#!/usr/bin/env bash
# Regenerates the printable STLs (stl/, not committed) and the README's
# preview images (preview/) from enclosure.scad.
#
# Needs OpenSCAD. Set OPENSCAD if it is not on the PATH or in the default
# Windows install folder.
set -euo pipefail
cd "$(dirname "$0")"

OPENSCAD=${OPENSCAD:-$(command -v openscad || echo "/c/Program Files/OpenSCAD/openscad.com")}
SRC=enclosure.scad

# part name : STL name. The STL name carries how many to print.
PARTS=(
    strip:strip_x3
    strip_cutout:strip_cutout_x1
    bracket_joint:bracket_joint_x1
    bracket_joint_raised:bracket_joint_raised_x1
    bracket_mid:bracket_mid_x1
    bracket_mid_raised:bracket_mid_raised_x1
    bracket_hanger:bracket_hanger_x2
    side:side_x2
    portal_plate:portal_plate_x1
    wall_cleat_strip:wall_cleat_strip_x2
    wall_cleat_screw:wall_cleat_screw_x2_later
    strip_test:strip_test_x1_fit_check
    strip_test_cutout:strip_test_cutout_x1_fit_check
)

# preview name : camera (translate x,y,z, rotate x,y,z, distance)
VIEWS=(
    back:0,0,23,30,0,10,900
    board:-64,-40,25,35,0,200,330
    hanger:-128,45,30,55,0,25,330
)

mkdir -p stl preview
for entry in "${PARTS[@]}"; do
    echo "stl/${entry#*:}.stl"
    "$OPENSCAD" -q -o "stl/${entry#*:}.stl" -D "part=\"${entry%%:*}\"" "$SRC"
done
for entry in "${VIEWS[@]}"; do
    echo "preview/${entry%%:*}.png"
    "$OPENSCAD" -q -o "preview/${entry%%:*}.png" --imgsize=1400,700 \
        --camera="${entry#*:}" "$SRC"
done
