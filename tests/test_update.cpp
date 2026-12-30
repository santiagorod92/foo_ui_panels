#include "test.h"
#include "update/update_core.h"
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "../third_party/miniz/miniz.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

using namespace pui::update;
namespace fs = std::filesystem;

namespace {

std::string make_zip(const std::vector<std::pair<std::string, std::string>>& files) {
    mz_zip_archive z{};
    mz_zip_writer_init_heap(&z, 0, 0);
    for (const auto& f : files) mz_zip_writer_add_mem(&z, f.first.c_str(), f.second.data(), f.second.size(), MZ_DEFAULT_COMPRESSION);
    void* buf = nullptr;
    size_t size = 0;
    mz_zip_writer_finalize_heap_archive(&z, &buf, &size);
    std::string out(static_cast<const char*>(buf), size);
    mz_free(buf);
    mz_zip_writer_end(&z);
    return out;
}

std::string package() {
    return make_zip({ { "foo_x.dll", "x86" }, { "x64/foo_x.dll", "x64" }, { "arm64ec/foo_x.dll", "arm" },
                      { "mac/foo_x.component/Contents/Info.plist", "plist" },
                      { "mac/foo_x.component/Contents/MacOS/foo_x", "macho" },
                      { "mac/foo_x.component/Contents/_CodeSignature/CodeResources", "sig" } });
}

std::string release_json(const std::string& tag, const std::string& digest) {
    return "{\"tag_name\":\"" + tag + "\",\"draft\":false,\"prerelease\":false,\"body\":\"## [1.2.0](x) (2026)\\n\\n### Highlights\\n- **Faster** `scan`\\n\","
           "\"assets\":[{\"name\":\"foo_x_1.2.0.fb2k-component\",\"size\":42,\"digest\":\"" + digest + "\","
           "\"browser_download_url\":\"https://github.com/o/foo_x/releases/download/v1.2.0/foo_x_1.2.0.fb2k-component\"}]}";
}

std::string read(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

fs::path temp_dir(const char* name) {
    const fs::path d = fs::temp_directory_path() / name;
    fs::remove_all(d);
    fs::create_directories(d);
    return d;
}

}

TEST("update: versions compare as semver, a pre-release below its release") {
    CHECK(parse_version("v1.23.0").release);
    CHECK(!parse_version("1.24.0-dev.1+abc").release);
    CHECK(parse_version("1.24.0-dev.1+abc").valid);
    CHECK(!parse_version("1.2").valid);
    CHECK(!parse_version("1.2.3x").valid);
    CHECK(!parse_version("").valid);
    CHECK(is_newer("1.24.0", "1.23.9"));
    CHECK(is_newer("1.10.0", "1.9.0"));
    CHECK(is_newer("1.24.0", "1.24.0-dev.3"));
    CHECK(!is_newer("1.24.0", "1.24.0"));
    CHECK(!is_newer("1.23.0", "1.24.0-dev.1"));
    CHECK(!is_newer("1.25.0-rc.1", "1.24.0"));
    CHECK(!is_newer("1.25.0", "garbage"));
}

TEST("update: every known component has a repo on github") {
    CHECK_EQ(known_components().size(), (size_t)3);
    for (const auto& c : known_components()) CHECK_EQ(std::string(c.repo), "santiagorod92/" + std::string(c.file));
}

TEST("update: the latest release gives the package, its size and checksum") {
    const std::string digest = "sha256:" + std::string(64, 'A');
    Release r;
    std::string error;
    CHECK(parse_release(release_json("v1.2.0", digest), "foo_x", r, error));
    CHECK_EQ(r.version, "1.2.0");
    CHECK_EQ(r.sha256, std::string(64, 'a'));
    CHECK_EQ(r.size, (std::uint64_t)42);
    CHECK_EQ(r.url, "https://github.com/o/foo_x/releases/download/v1.2.0/foo_x_1.2.0.fb2k-component");
    CHECK(!parse_release(release_json("v1.2.0", digest), "foo_y", r, error));
    CHECK(error.find("foo_y_1.2.0.fb2k-component") != std::string::npos);
    CHECK(!parse_release(release_json("v1.2.0", ""), "foo_x", r, error));
    CHECK(error.find("SHA-256") != std::string::npos);
    CHECK(!parse_release(release_json("v1.2.0", "sha256:" + std::string(64, 'g')), "foo_x", r, error));
    CHECK(!parse_release(release_json("nightly", digest), "foo_x", r, error));
    CHECK(!parse_release("not json", "foo_x", r, error));
    std::string other = release_json("v1.2.0", digest);
    other.replace(other.find("https://github.com/"), 19, "https://evil.example/");
    CHECK(!parse_release(other, "foo_x", r, error));
    std::string pre = release_json("v1.2.0", digest);
    pre.replace(pre.find("\"prerelease\":false"), 18, "\"prerelease\":true");
    CHECK(!parse_release(pre, "foo_x", r, error));
}

TEST("update: release notes become a short plain excerpt") {
    CHECK_EQ(notes_excerpt("## [1.2.0](x) (2026)\n\n### Highlights\n- **Faster** `scan`, *really*\n", 5, 100),
             "Highlights:\n\xE2\x80\xA2 Faster scan, really\n");
    CHECK_EQ(notes_excerpt("- a\n- b\n- c\n", 2, 100), "\xE2\x80\xA2 a\n\xE2\x80\xA2 b\n");
    CHECK_EQ(notes_excerpt("- one two three four five six\n", 1, 18), "\xE2\x80\xA2 one two three\xE2\x80\xA6\n");
    CHECK_EQ(notes_excerpt("", 3, 100), "");
}

TEST("update: sha256 matches the standard test vectors") {
    CHECK_EQ(sha256_hex(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK_EQ(sha256_hex("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK_EQ(sha256_hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
             "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    CHECK_EQ(sha256_hex(std::string(1000000, 'a')), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

TEST("update: the package part for each platform is extracted") {
    std::vector<Entry> e;
    std::string error;
    CHECK(extract_package(package(), "foo_x", "x64/", e, error));
    CHECK_EQ(e.size(), (size_t)1);
    CHECK_EQ(e[0].path, "foo_x.dll");
    CHECK_EQ(e[0].data, "x64");
    CHECK(extract_package(package(), "foo_x", "", e, error));
    CHECK_EQ(e.size(), (size_t)1);
    CHECK_EQ(e[0].data, "x86");
    CHECK(extract_package(package(), "foo_x", "arm64ec/", e, error));
    CHECK_EQ(e[0].data, "arm");
    CHECK(extract_package(package(), "foo_x", "mac/", e, error));
    CHECK_EQ(e.size(), (size_t)3);
    int executables = 0;
    for (const auto& x : e) {
        CHECK(x.path.rfind("foo_x.component/Contents/", 0) == 0);
        if (x.executable) { ++executables; CHECK_EQ(x.path, "foo_x.component/Contents/MacOS/foo_x"); }
    }
    CHECK_EQ(executables, 1);
    CHECK(platform_dir() != nullptr);
}

TEST("update: a package without the binary or with unsafe paths is refused") {
    std::vector<Entry> e;
    std::string error;
    CHECK(!extract_package(package(), "foo_y", "x64/", e, error));
    CHECK(e.empty());
    CHECK(!extract_package(make_zip({ { "x64/foo_x.dll", "a" }, { "x64/../evil.dll", "b" } }), "foo_x", "x64/", e, error));
    CHECK(error.find("unsafe") != std::string::npos);
    CHECK(!extract_package(make_zip({ { "x64/foo_x.dll", "a" }, { "x64/sub\\evil.dll", "b" } }), "foo_x", "x64/", e, error));
    CHECK(!extract_package("not a zip", "foo_x", "x64/", e, error));
    CHECK(!extract_package(make_zip({ { "mac/foo_x.component/Contents/Info.plist", "p" } }), "foo_x", "mac/", e, error));
}

TEST("update: staging moves the update into pending in one step") {
    const fs::path root = temp_dir("pui_update_stage");
    const fs::path uc = root / "user-components";
    fs::create_directories(uc / "foo_x");
    std::ofstream(uc / "foo_x" / "foo_x.dll") << "old";
    std::ofstream(uc / "foo_x" / "main.txt") << "skin";
    fs::create_directories(uc / "foo_x" / "panels");
    std::ofstream(uc / "foo_x" / "panels" / "a.txt") << "panel";
    fs::create_directories(uc / "foo_x" / "foo_x.component" / "Contents");
    std::ofstream(uc / "foo_x" / "foo_x.component" / "Contents" / "old.plist") << "old";
    fs::create_directories(uc / "pending" / "foo_x");
    std::ofstream(uc / "pending" / "foo_x" / "stale.txt") << "stale";
    std::vector<Entry> e;
    std::string error;
    CHECK(extract_package(package(), "foo_x", "mac/", e, error));
    CHECK(stage(e, (root / "work").string(), uc.string(), "foo_x", error));
    CHECK_EQ(read(uc / "pending" / "foo_x" / "foo_x.component" / "Contents" / "MacOS" / "foo_x"), "macho");
    CHECK(!fs::exists(uc / "pending" / "foo_x" / "stale.txt"));
    CHECK_EQ(read(uc / "foo_x" / "foo_x.dll"), "old");
    CHECK_EQ(read(uc / "pending" / "foo_x" / "main.txt"), "skin");
    CHECK_EQ(read(uc / "pending" / "foo_x" / "panels" / "a.txt"), "panel");
    CHECK_EQ(read(uc / "pending" / "foo_x" / "foo_x.dll"), "old");
    CHECK(!fs::exists(uc / "pending" / "foo_x" / "foo_x.component" / "Contents" / "old.plist"));
    CHECK_EQ(read(uc / "foo_x" / "main.txt"), "skin");
    CHECK(!fs::exists(root / "work"));
#ifndef _WIN32
    const auto perms = fs::status(uc / "pending" / "foo_x" / "foo_x.component" / "Contents" / "MacOS" / "foo_x").permissions();
    CHECK((perms & fs::perms::owner_exec) != fs::perms::none);
#endif
    CHECK(!stage({ Entry{ "../escape", "x", false } }, (root / "work").string(), uc.string(), "foo_x", error));
    CHECK(!fs::exists(uc / "escape"));
    fs::remove_all(root);
}

TEST("update: the user-components folder is found from the component's own path") {
    const fs::path root = temp_dir("pui_update_find");
    const fs::path uc = root / "user-components-x64";
    fs::create_directories(uc / "foo_x");
    std::ofstream(uc / "foo_x" / "foo_x.dll") << "dll";
    const fs::path mac = root / "user-components" / "foo_x" / "foo_x.component" / "Contents" / "MacOS";
    fs::create_directories(mac);
    std::ofstream(mac / "foo_x") << "macho";
    CHECK_EQ(find_user_components((uc / "foo_x" / "foo_x.dll").string(), "foo_x"), uc.string());
    CHECK_EQ(find_user_components((mac / "foo_x").string(), "foo_x"), (root / "user-components").string());
    CHECK_EQ(find_user_components((root / "components" / "foo_x.dll").string(), "foo_x"), "");
    CHECK(component_folder(uc.string(), "foo_x"));
    CHECK(!component_folder(uc.string(), "foo_y"));
    fs::remove_all(root);
}
