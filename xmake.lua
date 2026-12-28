-- This file tells Xmake how to build the project. In CodeLite, press F5 to build and start it.
-- All the options: https://xmake.io

add_rules("mode.debug", "mode.release")
set_languages("c++20")
set_warnings("all")
set_policy("build.optimization.lto", true)
add_requires("gtest", {configs = {main = true}})

target("core")
    set_kind("static")
    add_files("core/src/*.cpp")
    add_includedirs("core/include", {public = true})

target("IBChessEngine")
    set_kind("binary")
    add_deps("core")
	add_files("engine/src/*.cpp")
    add_includedirs("engine/include")

target("tests")
    set_kind("binary")
    add_deps("core")
	add_files("tests/src/*.cpp")
    add_includedirs("tests/include")
    add_packages("gtest")
