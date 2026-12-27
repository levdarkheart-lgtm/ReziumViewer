// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#include "../allogindata.h"
#include "../alloginart.h"
#include <iostream>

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
    return failed != 0;
}
