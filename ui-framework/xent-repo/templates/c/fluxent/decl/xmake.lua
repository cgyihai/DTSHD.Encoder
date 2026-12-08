add_rules("mode.debug", "mode.release")
set_languages("c23")

add_repositories("xent-repo https://github.com/Project-Xent/xent-repo.git")
add_requires("fluxent")

target("${TARGET_NAME}")
    set_kind("binary")
    add_files("src/*.c")
    add_packages("fluxent")
    if is_plat("mingw") then
        add_ldflags("-Wl,--subsystem,windows", { force = true })
    elseif is_plat("windows") then
        add_ldflags("/SUBSYSTEM:WINDOWS", { force = true })
    end
