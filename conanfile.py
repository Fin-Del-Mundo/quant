from conan import ConanFile
from conan.tools.cmake import cmake_layout

class MyQuantRecipe(ConanFile):
    name = "my_quant"
    version = "0.1.0"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"

    def requirements(self):
        # 日志库
        self.requires("glog/0.7.1")

        # JSON 解析
        self.requires("nlohmann_json/3.11.3")

        # 网络库（事件驱动）
        self.requires("libevent/2.1.12")

        # 测试框架
        self.requires("gtest/1.14.0")

        # 注意：InfluxDB C++ 客户端需要单独处理，暂时不通过 Conan 安装
        # 可以使用 libcurl 进行 HTTP 请求来与 InfluxDB 交互
        self.requires("libcurl/8.4.0")

    def layout(self):
        cmake_layout(self)

    def configure(self):
        # 使用共享库以减少编译时间
        self.options["glog"].shared = True
        self.options["libevent"].shared = True

    def build_requirements(self):
        # 不通过 Conan 安装构建工具，使用系统的 cmake
        pass
