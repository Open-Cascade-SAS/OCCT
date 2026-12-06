# Slow DRAW tests excluded on CI.
set slow_ci_exclude_list [list \
    "perf" \
    "opengl raytrace" \
    "opengles3 raytrace" \
    "opengl shading" \
    "opengles2 shading" \
    "opengles3 shading" \
    "opengles2 shadows" \
    "opengles3 shadows" \
    "opengles2 general tiles" \
    "opengles3 general tiles" \
    "bugs step bug30790" \
    "bugs modalg_5 bug25232_9" \
    "bugs step bug32239" \
    "bugs modalg_1 buc60555_3" \
    "bugs modalg_7 bug30396_2" \
    "bugs modalg_7 bug32444" \
    "bugs caf bug31748_1" \
    "bugs caf bug31770_1" \
    "de step_4 E4" \
    "bugs modalg_5 bug24157_7" \
    "de step_4 E9" \
    "bugs modalg_7 bug28119_1" \
    "de step_3 D7" \
    "v3d materials bug24855" \
    "bugs modalg_5 bug24157_5" \
    "de step_2 U8" \
    "v3d bugs bug25777" \
    "vselect cone_cylinder generate_images" \
    "bugs modalg_6 bug26180" \
    "de step_2 T9" \
    "bugs modalg_4 bug8842_7" \
    "bugs modalg_6 bug6768" \
    "bugs modalg_1 buc60782_3" \
    "bugs modalg_5 bug24157_4" \
    "bugs modalg_6 bug26701" \
    "bugs modalg_5 bug25614_genfuse" \
    "demo samples raytrace" \
    "bugs mesh bug27453" \
    "bugs caf bug31918_2" \
    "de step_2 S9" \
    "bugs modalg_5 bug24157_6" \
    "bugs modalg_5 bug24157_9" \
    "demo samples dimensionspbr" \
    "boolean bsection P4" \
    "bugs modalg_1 buc60555_2" \
    "opengl silhouette outline2" \
    "boolean bcut_complex Q9" \
    "demo samples drill" \
    "bugs modalg_5 bug25614_cut21" \
    "bugs modalg_5 bug24157_8" \
]
