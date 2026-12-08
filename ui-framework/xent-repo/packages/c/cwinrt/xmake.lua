package("cwinrt")
    set_homepage("https://github.com/Project-Xent/cwinrt")
    set_description("Pure-C WinRT projection (runtime + generated bindings) used by FluXent.")
    set_license("0BSD")

    add_urls("https://github.com/Project-Xent/cwinrt.git")
    add_versions("0.1.0", "1745ebfa94596b1e49e6339f5c4cc68d2746690b")
    add_versions("0.2.0", "f5f5bf527d0dae3fa87cf8d7c0c7c482591ca596")
    add_versions("0.2.1", "b104e2c0fdf6cadcef06626719dca505a56c1d1c")
    add_versions("0.3.0", "e996586bc0b1b1f5c66140458b2204d25d74171d")
    add_versions("0.3.1", "f3002cdae56dad58d764e5ce4ed870be4b8dd3a3")
    add_versions("0.4.0", "7cd1c44a449e996b7d78fa3e7ceb32a904d0d954")
    add_versions("0.4.1", "85a5e6135f572cd889d58bc9a4592aab7bf7021d")
    add_versions("0.4.2", "6ed87a081de5381cdf7798f52eb5883d86649bc4")

    if not is_plat("windows", "mingw") then
        set_isbuilt(false)
    end

    on_install("windows", "mingw", function (package)
        io.writefile("xmake.lua", [[
            add_rules("mode.debug", "mode.release")
            set_languages("c23")
            add_defines("_CRT_SECURE_NO_WARNINGS", "UNICODE", "_UNICODE")
            target("cwinrt")
                set_kind("$(kind)")
                add_includedirs("include", "gen", {public = true})
                add_headerfiles("include/(cwinrt/**.h)")
                add_files("rt/*.c", "include/cwinrt/impl/*.impl.c")
                if is_plat("windows", "mingw") then
                    add_syslinks("runtimeobject", "ole32", "oleaut32", "uuid", {public = true})
                end
        ]])
        import("package.tools.xmake").install(package)
    end)

    on_test(function (package)
        assert(package:check_csnippets({test = [[
            #include <cwinrt/bootstrap.h>
            void test(void) {}
        ]]}, {configs = {languages = "c23"}}))
    end)
