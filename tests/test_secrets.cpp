#include "app/doctor/keys.hpp"
#include "utils/shell_rc.hpp"

#include <doctest.h>

#include <stdexcept>
#include <string>

TEST_CASE("shell_rc: key baru masuk blok luna") {
    const std::string one = shell_rc::set("alias a=b\n", "KEY", "x");
    CHECK(one == "alias a=b\n\n# >>> luna >>>\nexport KEY='x'\n# <<< luna <<<\n");
    const std::string two = shell_rc::set(one, "LAIN", "y");
    CHECK(two.find("export KEY='x'\nexport LAIN='y'\n# <<< luna <<<") != std::string::npos);
}

TEST_CASE("shell_rc: key yang sudah ada diedit di tempat, tanpa salinan") {
    CHECK(shell_rc::set("export KEY=lama  # catatan\nalias a=b\n", "KEY", "baru") ==
          "export KEY='baru'  # catatan\nalias a=b\n");
    CHECK(shell_rc::set("KEY=\"lama\"\n", "KEY", "baru") == "export KEY='baru'\n");
    CHECK(shell_rc::set("export KEYS=1\n# export KEY=2\n", "KEY", "3").find("export KEYS=1") == 0);
}

TEST_CASE("shell_rc: kutip aman dan bisa diubah lagi") {
    const std::string first = shell_rc::set("", "KEY", "a'b $(x)");
    CHECK(first.find("export KEY='a'\\''b $(x)'") != std::string::npos);
    CHECK(shell_rc::set(first, "KEY", "c").find("export KEY='c'") != std::string::npos);
}

TEST_CASE("shell_rc: baris rumit dan masukan buruk ditolak") {
    CHECK_THROWS(shell_rc::set("export KEY=a; export B=2\n", "KEY", "x"));
    CHECK_THROWS(shell_rc::set("export KEY=$(pass show k)\n", "KEY", "x"));
    CHECK_THROWS(shell_rc::set("", "KEY", "a\nrm -rf /"));
    CHECK_THROWS(shell_rc::set("", "BURUK; rm", "x"));
    CHECK_THROWS(shell_rc::remove("if true; then\n  export KEY=1\nfi\n", "KEY"));
}

TEST_CASE("shell_rc: hapus membuang blok kosong") {
    const std::string one = shell_rc::set("alias a=b\n", "KEY", "x");
    CHECK(shell_rc::remove(one, "KEY") == "alias a=b\n\n");
    CHECK(shell_rc::remove("export KEY=1\nexport KEY=2\nz\n", "KEY") == "z\n");
}

TEST_CASE("clean_secret: spasi dan kutip hasil tempel") {
    CHECK(doctor::clean_secret("  \"abc\"\r\n") == "abc");
    CHECK(doctor::clean_secret("' abc '") == "abc");
    CHECK(doctor::clean_secret("a\"b") == "a\"b");
    CHECK(doctor::clean_secret("   ").empty());
}