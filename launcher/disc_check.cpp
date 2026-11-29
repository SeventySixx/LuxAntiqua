// The disc check (disc_check.h)
#include "disc_check.h"
#include "launcher_text.h" // (Lux Antiqua)

#include <cctype>
#include <cstdio>
#include <memory>
#include <optional>
#include <system_error>

#include "launcher_files.h"

extern "C" {
#include "port/disc_image.h"
#include "port/iso9660.h"
}

namespace launcher {

namespace fs = std::filesystem;

namespace {

constexpr std::string_view kBoot = "SLES_509.20"; // the European release (Lux Antiqua)
// its data: an archive for each of its languages, in place of the USA's KF4.DAT (port/platform/disc.c)
constexpr const char *kArchives[] = {"KF4_ENG.DAT", "KF4_FRA.DAT", "KF4_GER.DAT", "KF4_ITA.DAT", "KF4_SPA.DAT"};
constexpr unsigned kAllArchives = (1u << (sizeof(kArchives) / sizeof(kArchives[0]))) - 1;
constexpr std::uint32_t kMaxSystemCnf = 4096;

std::string upper(std::string_view text) {
    std::string out(text);
    for (char &c : out)
        c = (char)std::toupper((unsigned char)c);
    return out;
}

// what "BOOT2 = cdrom0:\SLES_509.20;1" boots: "SLES_509.20"
std::string boot_of(std::string_view system_cnf) {
    std::string text = upper(system_cnf);
    std::size_t at = text.find("BOOT2");
    if (at == std::string::npos)
        return {};
    at = text.find("CDROM0:", at);
    if (at == std::string::npos)
        return {};
    at += 7;
    while (at < text.size() && (text[at] == '\\' || text[at] == '/'))
        at++;
    std::size_t end = at;
    while (end < text.size() && text[end] != ';' && !std::isspace((unsigned char)text[end]))
        end++;
    return text.substr(at, end - at);
}

struct FileCloser {
    void operator()(FILE *f) const { std::fclose(f); }
};

struct ImageCloser {
    void operator()(DiscImage *image) const { disc_image_close(image); }
};

struct IsoListing {
    std::uint32_t system_cnf_lsn = 0;
    std::uint32_t system_cnf_size = 0;
    bool has_system_cnf = false;
    bool has_single_archive = false; // DATA\KF4.DAT: another release's
    unsigned archives = 0;           // the European archives found, a bit each
};

void note_file(void *context, const char *path, std::uint32_t lsn, std::uint32_t size) {
    auto *listing = static_cast<IsoListing *>(context);
    std::string name = upper(path);
    if (name == "\\SYSTEM.CNF") {
        listing->has_system_cnf = true;
        listing->system_cnf_lsn = lsn;
        listing->system_cnf_size = size;
    } else if (name == "\\DATA\\KF4.DAT") {
        listing->has_single_archive = true;
    } else {
        for (unsigned i = 0; i < sizeof(kArchives) / sizeof(kArchives[0]); i++)
            if (name == std::string("\\DATA\\") + kArchives[i])
                listing->archives |= 1u << i;
    }
}

DiscCheck check_image(const fs::path &path) {
    FILE *file = open_file(path, "rb");
    if (file == nullptr)
        return {DiscVerdict::unreadable, tr("The disc image cannot be opened."), {}};
    DiscImage *opened = nullptr;
    DiscImageResult result = disc_image_open(file, &opened); // (owns the file from here)
    if (result != DISC_IMAGE_OK) {
        std::string why = disc_image_result_text(result);
        why[0] = (char)std::toupper((unsigned char)why[0]);
        return {DiscVerdict::unreadable, why + ".", {}};
    }
    std::unique_ptr<DiscImage, ImageCloser> image(opened);
    IsoListing listing;
    if (iso9660_list(image.get(), nullptr, note_file, &listing) != ISO9660_OK)
        return {DiscVerdict::unreadable,
                tr("This file is not a disc image the game can read. Use an ISO (.iso) or CHD (.chd) image of the disc."),
                {}};
    std::string system_cnf;
    if (listing.has_system_cnf && listing.system_cnf_size <= kMaxSystemCnf) {
        std::uint32_t sectors = (listing.system_cnf_size + ISO9660_SECTOR_SIZE - 1) / ISO9660_SECTOR_SIZE;
        std::string buffer((std::size_t)(sectors ? sectors : 1) * ISO9660_SECTOR_SIZE, '\0');
        if (disc_image_read(image.get(), listing.system_cnf_lsn, sectors, buffer.data()))
            system_cnf = buffer.substr(0, listing.system_cnf_size);
    }
    return judge_disc(system_cnf, listing.archives == kAllArchives, listing.has_single_archive);
}

// a file in `dir` by name in any case
std::optional<fs::path> find_any_case(const fs::path &dir, std::string_view name) {
    std::error_code error;
    for (fs::directory_iterator it(dir, error), end; !error && it != end; it.increment(error)) {
        if (upper(it->path().filename().u8string()) == upper(name))
            return it->path();
    }
    return std::nullopt;
}

DiscCheck check_folder(const fs::path &dir) {
    std::string system_cnf;
    if (auto file = find_any_case(dir, "SYSTEM.CNF")) {
        std::error_code error;
        if (fs::file_size(*file, error) <= kMaxSystemCnf && !error) {
            std::unique_ptr<FILE, FileCloser> f(open_file(*file, "rb"));
            char buffer[kMaxSystemCnf];
            if (f)
                system_cnf.assign(buffer, std::fread(buffer, 1, sizeof(buffer), f.get()));
        }
    }
    bool has_single_archive = false;
    unsigned archives = 0;
    if (auto data = find_any_case(dir, "DATA")) {
        has_single_archive = find_any_case(*data, "KF4.DAT").has_value();
        for (unsigned i = 0; i < sizeof(kArchives) / sizeof(kArchives[0]); i++)
            if (find_any_case(*data, kArchives[i]))
                archives |= 1u << i;
    }
    return judge_disc(system_cnf, archives == kAllArchives, has_single_archive);
}

} // namespace

fs::path disc_meant(const fs::path &path) {
    std::error_code error;
    if (fs::is_regular_file(path, error) && upper(path.filename().u8string()) == "SYSTEM.CNF")
        return path.parent_path();
    return path;
}

namespace {

constexpr const char *kNeeded = tr_mark("Lux Antiqua needs the European release, King's Field IV (SLES-50920).");

// the region a PS2 product code's prefix names ("SLPS_250.57": "Japanese"), or "" when it is not one known
std::string region_of(std::string_view boot) {
    struct Prefix {
        std::string_view code, region;
    };
    static const Prefix kPrefixes[] = {{"SLUS", tr_mark("North American")}, {"SCUS", "North American"},
                                       {"SLES", tr_mark("European")},       {"SCES", "European"},
                                       {"SLPS", tr_mark("Japanese")},       {"SLPM", "Japanese"},
                                       {"SCPS", "Japanese"},                {"SLKA", tr_mark("Korean")}};
    std::string code = upper(std::string(boot.substr(0, 4)));
    for (const Prefix &prefix : kPrefixes)
        if (code == prefix.code)
            return std::string(prefix.region);
    return {};
}

} // namespace

DiscCheck judge_disc(std::string_view system_cnf, bool has_archives, bool has_single_archive) {
    std::string boot = boot_of(system_cnf);
    if (boot == kBoot && !has_archives)
        return {DiscVerdict::not_kf4,
                tr("This is King's Field IV's disc, but some of its DATA\\KF4_*.DAT files are missing from it: the "
                   "copy is incomplete. "
                   "Copy the whole disc again."),
                boot};
    if (system_cnf.empty())
        return {DiscVerdict::not_kf4, tr("This is not a PlayStation 2 disc: it has no SYSTEM.CNF."), boot};
    if (!has_archives && !has_single_archive)
        return {DiscVerdict::not_kf4,
                (boot.empty() ? std::string(tr("This is a PlayStation 2 disc, but not King's Field IV."))
                              : trf("This is a PlayStation 2 disc, but not King's Field IV (it starts %s).", boot.c_str())) +
                    " " + tr(kNeeded),
                boot};
    if (boot != kBoot) {
        std::string region = region_of(boot);
        std::string which =
            !region.empty() ? trf("This is the %s release of King's Field IV (%s).", tr(region.c_str()), boot.c_str())
            : boot.empty()  ? std::string(tr("This is a release of King's Field IV Lux Antiqua does not know."))
                            : trf("This is a release of King's Field IV Lux Antiqua does not know (%s).", boot.c_str());
        return {DiscVerdict::other_release, which + " " + tr(kNeeded), boot};
    }
    return {DiscVerdict::ok, {}, boot};
}

DiscCheck check_disc(const fs::path &given) {
    fs::path path = disc_meant(given);
    std::error_code error;
    if (path.empty() || !fs::exists(path, error))
        return {DiscVerdict::missing, trf("There is no disc at %s.", path.u8string().c_str()), {}};
    if (fs::is_directory(path, error))
        return check_folder(path);
    return check_image(path);
}

} // namespace launcher
