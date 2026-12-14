from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout


class NovaGui(ConanFile):
    name = "novagui"
    version = "2.0.0-beta.1"
    license = "MIT"
    package_type = "static-library"
    settings = "os", "compiler", "build_type", "arch"
    exports_sources = ("CMakeLists.txt", "cmake/*", "novagui/*", "assets/*",
                       "tinygui.h", "stb_image.h", "examples/consumer/*",
                       "licenses/*", "LICENSE", "README.md", "THIRD_PARTY.md")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        for key in ("BUILD_TESTING", "NOVAGUI_BUILD_DEMO", "NOVAGUI_BUILD_SHOWCASE",
                    "NOVAGUI_BUILD_MCP"):
            tc.variables[key] = False
        tc.variables["CMAKE_INSTALL_LIBDIR"] = "lib"
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        CMake(self).install()

    def package_info(self):
        self.cpp_info.set_property("cmake_find_mode", "none")
        self.cpp_info.builddirs = ["lib/cmake/NovaGUI"]
