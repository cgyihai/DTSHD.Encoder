package("xent-kit")
    set_homepage("https://github.com/Project-Xent/xent-kit")
    set_description("Elm-style MVU declarative UI layer (pure C23) for the Xent stack — the xtk_* builders.")
    set_license("0BSD")

    add_urls("https://github.com/Project-Xent/xent-kit.git")
    add_versions("0.1.0", "790fe1c6137bf626fcb431929a7b5957eda88391")
    add_versions("0.2.0", "e6eca62decd9762060fa4305d8b9ae2966b9af98")
    add_versions("0.2.1", "004fea693544a52f71a82e283eb521f62c559731")
    add_versions("0.3.0", "4e69a2b841d5f9c754088e7d6f963d9edd976405")
    add_versions("0.3.1", "7ef231b108d3154426c5379fc0a228abcea29ba8")
    add_versions("0.3.2", "ade2d71148619c3282c941a22c666b7b2539a592")
    add_versions("0.3.3", "571e202d43c9b0b806920c37e05f8519044f76eb")
    add_versions("0.4.0", "7f8ce944e06979cd8c9d33dd788d17ad334ebb3e")
    add_versions("0.4.1", "bc2a38517bd3d0b6b98a84aa5c2063b1f7f6f806")
    add_versions("0.4.2", "b17412cf056c67923482825c1ab32f2c4681e784")

    on_load(function (package)
        package:add("deps", "xent-core " .. package:version():rawstr())
    end)

    on_install(function (package)
        import("package.tools.xmake").install(package)
        os.cp("include/xtk", package:installdir("include"))
    end)

    on_test(function (package)
        assert(package:check_csnippets({test = [[
            #include <xtk/xtk.h>
            void test(void) { XtkMsg msg = {0}; (void) msg; }
        ]]}, {configs = {languages = "c23"}}))
    end)
