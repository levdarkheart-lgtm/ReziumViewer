// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#include "../allogindata.h"
#include "../alloginart.h"
#include "../alsigninprogress.h"
#include <iostream>
#include <filesystem>
#include <chrono>

int main()
{
    using namespace ALLogin;
    int  failed = 0;
    auto check  = [&](bool ok, const char* what)
    {
        if (!ok)
        {
            std::cerr << what << '\n';
            ++failed;
        }
    };
    SignInProgress progress;
    progress.begin();
    check(progress.advance(10.f) == 10.f && progress.advance(12.f) == 12.f, "authentication milestones");
    check(progress.advance(40.f) == 40.f && progress.advance(30.f) == 40.f, "late update cannot regress");
    check(precacheFraction(10.f) == precacheFraction(1.f) && precacheFraction(1.f) < .91f, "slow avatar");
    check(progress.advance(99.9f) == 99.f && progress.advance(300.f) == 99.f &&
          !progress.entering(), "no rounded completion before presentation");
    progress.worldPresented();
    check(progress.entering() && progress.advance(100.f) == 100.f, "first real world");
    for (int epoch = 0; epoch < 44; ++epoch)
    {
        check(progress.advance(99.f) == 100.f && progress.entering(), "display change during fade");
        progress.worldPresented();
    }
    progress.begin();
    check(!progress.entering() && progress.advance(10.f) == 10.f, "new login resets progress");
    progress.end();
    check(progress.advance(100.f) == 100.f && progress.advance(5.f) == 5.f, "logout remains independent");

    check(inworld("<stats><inworld>28,493</inworld></stats>") == 28493, "grid total");
    check(inworld("<inworld>0</inworld>") == 0, "offline");
    for (auto value : { "", "12,22", "1,,23", "9999999999", "-1", "12e5", "1,23,456" })
        check(!inworld(std::string("<inworld>") + value + "</inworld>"), "malformed total");
    check(!inworld("<html>error</html>"), "failed response");
    check(destinations("invalid").empty(), "invalid JSON");
    auto places = destinations(R"({"destinations":[
      {"name":"First","location":"Peak%20Lounge/34/35/36","population":{"current":0},
       "assets":[{"type":"fullsize","data":"https://lecs-destinations-secondlife-com.s3.amazonaws.com/img/12/a.jpg"}]},
      {"name":"Second","location":"Test/1/1/1","pop":{"count":12}},
      {"name":"Third","location":"Test/1/1/1","population":-1,
       "assets":[{"type":"fullsize","data":"https://example.com/a.jpg"}]},
      {"name":"Bad","location":"Test/1/1/4097"},
      {"name":"Bad","location":"Bad%2Fname/1/1/1"},
      {"name":"Bad","location":"https://example.com/1/2/3"},
      {"name":"Fourth","location":"Test/1/1/1",
       "assets":[{"type":"fullsize","data":"https://lecs-destinations-secondlife-com.s3.amazonaws.com/img/34/b.png"}]}]})");
    if (places.size() != 4)
        return 1;
    check(places[0].region == "Peak Lounge" && places[0].x == 34 && places[0].z == 36, "coordinates");
    check(places[0].population == 0 && !places[0].image.empty(), "zero population");
    check(places[1].population == 12, "legacy count");
    check(!places[2].population && places[2].image.empty(), "invalid count and image");
    check(places[3].image.ends_with(".png"), "destination PNG");
    check(!places[3].population, "unknown population");
    for (int width : { 800, 1024, 1440, 2560, 3840 })
        for (int height : { 480, 500, 582, 600, 768, 1080, 1440 })
            for (bool grid : { false, true })
            {
                auto p = layout(width, height, grid);
                check(p.formWidth + p.guideWidth + p.margin * 3 <= width, "horizontal bounds");
                check(p.username + p.fieldHeight + 60 <= p.formHeight, "brand clearance");
                check(p.username - p.password >= p.fieldHeight + 32, "remember username clearance");
                check(p.password - p.location >= p.fieldHeight + 54, "remember password and caption clearance");
                check(!grid || p.location - p.server >= p.fieldHeight + 12, "server clearance");
                check(p.server - p.connect >= p.fieldHeight + 13, "login button clearance");
                check(p.connect - p.sign >= p.fieldHeight + 38, "help link clearance");
                check(p.formHeight + 2 * p.margin <= height, "vertical bounds");
                check(p.columns >= 1 && p.columns <= 4 && p.guideWidth >= 400, "gallery width");
            }
    check(layout(1024, 582, true).columns == 3, "compact card density");
    check(destinations({}).empty(), "empty feed");
    check(photo({}).full.bytes.empty(), "empty image");
    check(rounded(8).bytes.size() == 20 * 20 * 4, "rounded UI mask");
    auto checked   = checkbox(true);
    auto unchecked = checkbox(false);
    check(checked.bytes.size() == 16 * 16 * 4 && unchecked.bytes.size() == checked.bytes.size() && checked.bytes != unchecked.bytes,
          "distinct checkbox states");
    auto primary = primaryButton();
    check(primary.bytes.size() == 48 * 48 * 4 && primary.bytes[3] == 0 && primary.bytes[(24 * 48 + 24) * 4 + 3] == 255,
          "rounded primary button");
    namespace fs = std::filesystem;
    auto directory =
        (fs::temp_directory_path() / ("rezium-gallery-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())))
            .string();
    if (!fs::create_directory(directory))
        return 1;
    Photo entry{ primary, { 384, 224, std::vector<uint8_t>(384 * 224 * 4, 17) } };
    Photo tiny{ checkbox(true), entry.card };
    prepareBackdrop(tiny);
    check(tiny.quality == Quality::Resampled && tiny.full.width == 48 && tiny.full.height == 48 && tiny.card.bytes == entry.card.bytes,
          "small artwork uses bounded resampling and keeps card unchanged");
    auto pixels = tiny.full.bytes;
    prepareBackdrop(tiny);
    check(tiny.full.bytes == pixels, "prepared artwork is never scaled twice");
    entry.quality = Quality::SuperResolution;
    check(cachedPhoto(directory, "first").full.bytes.empty(), "cold cache");
    check(cachePhoto(directory, "first", entry), "write photo");
    auto hit = cachedPhoto(directory, "first");
    check(hit.quality == Quality::SuperResolution && hit.full.width == primary.width && hit.full.bytes == entry.full.bytes &&
              hit.card.bytes == entry.card.bytes,
          "lossless photo and card cache");
    check(cachedPhoto(directory, "changed").full.bytes.empty(), "new artwork URL misses");
    check(!cachePhoto(directory, "changed", {}), "failed photo is never cached");
    auto file = fs::directory_iterator(directory)->path();
    fs::last_write_time(file, fs::file_time_type::clock::now() - std::chrono::hours(25));
    check(cachedPhoto(directory, "first").full.bytes.empty(), "stale photo");
    check(cachePhoto(directory, "first", entry), "replace stale artwork");
    fs::resize_file(file, 42);
    check(cachedPhoto(directory, "first").full.bytes.empty(), "truncated photo");
    for (int i = 0; i < 10; ++i)
        check(cachePhoto(directory, std::to_string(i), entry), "rotate photo");
    check(std::distance(fs::directory_iterator(directory), fs::directory_iterator()) == 8, "bounded cache");
    fs::remove_all(directory);
    return failed != 0;
}
