import os

from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout
from conan.tools.files import copy

required_conan_version = ">=2.0"


class CoinloreCryptoApiConan(ConanFile):
    name = "coinlore-crypto-api"
    version = "1.0.0"
    description = (
        "Free cryptocurrency API client for C++: live prices, history, technicals and forecasts "
        "for 15,000+ coins from the CoinLore API v2. No API key needed."
    )
    license = "MIT"
    url = "https://github.com/coinlore/coinlore-crypto-api-cpp"
    homepage = "https://www.coinlore.com/cryptocurrency-data-api"
    topics = ("crypto", "cryptocurrency", "bitcoin", "api-client", "market-data", "coinlore")
    package_type = "library"
    settings = "os", "arch", "compiler", "build_type"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": False, "fPIC": True}
    exports_sources = "CMakeLists.txt", "LICENSE", "cmake/*", "include/*", "src/*"

    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")

    def layout(self):
        cmake_layout(self)

    def requirements(self):
        # nlohmann_json appears in the public headers; libcurl is private to the library.
        self.requires("nlohmann_json/[>=3.10 <4]", transitive_headers=True)
        self.requires("libcurl/[>=7.78 <9]")

    def validate(self):
        check_min_cppstd(self, 17)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["COINLORE_BUILD_TESTS"] = False
        tc.cache_variables["COINLORE_BUILD_EXAMPLES"] = False
        tc.generate()
        CMakeDeps(self).generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        copy(self, "LICENSE", self.source_folder, os.path.join(self.package_folder, "licenses"))
        CMake(self).install()

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "coinlore-crypto-api")
        self.cpp_info.set_property("cmake_target_name", "coinlore::crypto_api")
        self.cpp_info.libs = ["coinlore-crypto-api"]
        self.cpp_info.requires = ["nlohmann_json::nlohmann_json", "libcurl::libcurl"]
