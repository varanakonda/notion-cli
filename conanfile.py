from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout

class NotionCliConan(ConanFile):
    name = "notion-cli"
    version = "0.1.0"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeToolchain", "CMakeDeps"

    requires = (
        "nlohmann_json/3.11.3",
        "cli11/2.4.2",
        "catch2/3.7.1",
        "libcurl/8.11.1",
    )

    def layout(self):
        cmake_layout(self)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
