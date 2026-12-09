import os

from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout
from conan.tools.files import copy, get, rmdir

required_conan_version = ">=2.0.9"


class CoinloreCryptoApiConan(ConanFile):
    name = "coinlore-crypto-api"
    description = (
        "Free cryptocurrency API client for C++: live prices, history, technicals and forecasts "
        "for 15,000+ coins from the CoinLore API v2. No API key needed."
    )
    license = "MIT"
    url = "https://github.com/conan-io/conan-center-index"
    homepage = "https://github.com/coinlore/coinlore-crypto-api-cpp"
    topics = ("crypto", "cryptocurrency", "bitcoin", "api-client", "market-data", "coinlore")
    package_type = "library"
    settings = "os", "arch", "compiler", "build_type"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": False, "fPIC": True}
    implements = ["auto_shared_fpic"]

    def layout(self):
        cmake_layout(self, src_folder="src")

    def requirements(self):
        # nlohmann_json appears in the public headers; libcurl is private to the library.
        self.requires("nlohmann_json/3.12.0", transitive_headers=True)
        self.requires("libcurl/[>=7.78.0 <9]")

    def validate(self):
        check_min_cppstd(self, 17)

    def source(self):
        get(self, **self.conan_data["sources"][self.version], strip_root=True)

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
        cmake = CMake(self)
        cmake.install()
        rmdir(self, os.path.join(self.package_folder, "lib", "cmake"))

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "coinlore-crypto-api")
        self.cpp_info.set_property("cmake_target_name", "coinlore::crypto_api")
        self.cpp_info.libs = ["coinlore-crypto-api"]
        self.cpp_info.requires = ["nlohmann_json::nlohmann_json", "libcurl::libcurl"]
