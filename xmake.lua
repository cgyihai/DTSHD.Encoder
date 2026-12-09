set_project("dtshd_encoder_c")
set_version("1.2.1")
set_languages("c23")
add_rules("mode.debug", "mode.release")
set_warnings("all")
set_runtimes("MT")

if is_mode("release") then
    set_optimize("smallest")
    set_symbols("none")
end

add_defines("_CRT_SECURE_NO_WARNINGS", "COBJMACROS", "_WIN32_WINNT=0x0A00", "WINVER=0x0A00",
            "UNICODE", "_UNICODE", "WIN32_LEAN_AND_MEAN", "NOMINMAX")

local ref = path.join(os.scriptdir(), "ui-framework")
local fx  = path.join(ref, "fluxent-main")
includes(path.join(ref, "xent-kit"))
includes(path.join(ref, "cwinrt"))

target("fluxent")
    set_kind("static")
    set_warnings("none")
    add_deps("xent_core", "xtk", "cwinrt-rt",
             "cwinrt-bindings-foundation",
             "cwinrt-bindings-ui-composition",
             "cwinrt-bindings-ui-composition-interactions",
             "cwinrt-bindings-ui-viewmanagement",
             "cwinrt-bindings-ui-notifications",
             "cwinrt-bindings-data-xml-dom",
             "cwinrt-bindings-globalization",
             "cwinrt-bindings-globalization-datetimeformatting",
             "cwinrt-bindings-globalization-numberformatting",
             "cwinrt-bindings-data-text",
             "cwinrt-bindings-ui-input")
    add_includedirs(path.join(fx, "include"), { public = true })
    add_includedirs(path.join(fx, "src"), { private = true })
    add_includedirs(path.join(fx, "thirdparty/c_d2d_dwrite"), { public = true })
    add_includedirs(path.join(ref, "cwinrt/include"), { public = true })
    for _, d in ipairs({"a11y", "app", "compose", "controls", "controls/behavior", "controls/draw",
                        "controls/factory", "controls/textbox", "bridge", "host", "graphics", "input",
                        "motion", "popup", "render", "runtime", "shell", "store", "text", "theme", "window"}) do
        add_files(path.join(fx, "src", d, "*.c"))
    end
    add_cflags("/Gy", "/Gw", "/wd4201", { force = true })
    add_ldflags("/OPT:REF", "/OPT:ICF", { force = true })
    add_syslinks("user32", "gdi32", "dcomp", "d2d1", "d3d11",
                 "dxgi", "dwrite", "dwmapi", "ole32", "oleaut32", "uuid", "uxtheme", "imm32",
                 "advapi32", "shell32", "coremessaging", "uiautomationcore", "runtimeobject", "windowscodecs")
target_end()

target("DTS-HD_Encoder")
    set_kind("binary")
    set_basename("DTS-HD_Encoder")
    add_deps("fluxent")
    add_includedirs("src")
    add_files("src/*.c")
    add_files("res/app.rc")
    add_cflags("/utf-8", "/wd4100", "/wd4244", "/wd4267", "/wd4996", "/wd4201", { force = true })
    add_ldflags("/SUBSYSTEM:WINDOWS", "/OPT:REF", "/OPT:ICF", { force = true })
    if is_mode("release") then
        add_ldflags("/NODEFAULTLIB:libucrt.lib", "/DEFAULTLIB:ucrt.lib", { force = true })
    end
    add_syslinks("ws2_32", "winhttp", "shlwapi", "comdlg32", "version", "winmm")
    after_build(function (target)
        local out = path.join(os.scriptdir(), "out")
        os.mkdir(out)
        os.cp(target:targetfile(), path.join(out, "DTS-HD_Encoder.exe"))
    end)
target_end()

target("cfgtest")
    set_kind("binary")
    add_files("tools/cfgtest.c", "src/enc.c", "src/util.c", "src/wav.c")
    add_includedirs("src")
    add_cflags("/utf-8", "/wd4100", "/wd4244", "/wd4267", "/wd4996", "/wd4201", { force = true })
    add_syslinks("shlwapi", "ole32", "shell32", "uuid")
target_end()
