// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#include "allogindata.h"

#include "llsdjson.h"
#include "llsdutil.h"
#include "lluri.h"
#include <algorithm>
#include <charconv>

namespace ALLogin
{
namespace
{
    bool number(std::string_view text, int& value)
    {
        if (text.empty() || text.size() > 9 || text.front() == '-')
            return false;
        auto end    = text.data() + text.size();
        auto result = std::from_chars(text.data(), end, value);
        return result.ec == std::errc{} && result.ptr == end;
    }

    bool parseLocation(std::string_view location, Place& place)
    {
        // Only a region and three coordinates. Never dispatch a feed-provided URL.
        auto part = [&location]()
        {
            auto slash = location.find('/');
            auto field = location.substr(0, slash);
            location.remove_prefix(slash == location.npos ? location.size() : slash + 1);
            return field;
        };
        place.region = LLURI::unescape(std::string(part()));
        return !place.region.empty() && place.region.size() <= 255 && place.region.find_first_of("/\\?#:") == std::string::npos &&
               std::none_of(place.region.begin(), place.region.end(), [](unsigned char c) { return c < 32; }) && number(part(), place.x) &&
               number(part(), place.y) && number(location, place.z) && place.x < 256 && place.y < 256 && place.z <= 4096;
    }

    bool validImage(std::string_view url)
    {
        constexpr std::string_view base = "https://lecs-destinations-secondlife-com.s3.amazonaws.com/img/";
        if (!url.starts_with(base) || (!url.ends_with(".jpg") && !url.ends_with(".png")) || url.size() > 256)
            return false;
        url.remove_prefix(base.size());
        url.remove_suffix(4);
        return url.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ/_-") == url.npos;
    }
} // namespace

std::vector<Place> destinations(std::string_view json)
{
    LLSD               root;
    std::vector<Place> places;
    if (json.empty() || json.size() > 512 * 1024 || !LlsdFromJsonString(json, root))
        return places;
    const auto& items = std::as_const(root)["destinations"];
    if (!items.isArray())
        return places;
    for (const auto& item : llsd::inArray(items))
    {
        Place place;
        if (!item["name"].isString() || !item["location"].isString() || !parseLocation(item["location"].asString(), place))
            continue;
        place.name = item["name"].asString();
        if (place.name.empty() || place.name.size() > 512)
            continue;
        place.description = item["description"].asString();
        if (place.description.size() > 8192)
            place.description.clear();
        const LLSD& pop   = item["population"];
        const LLSD& count = pop.isInteger() ? pop : pop.has("current") ? pop["current"] : item["pop"]["count"];
        if (count.isInteger() && count.asInteger() >= 0)
            place.population = count.asInteger();
        if (item["assets"].isArray())
        {
            for (const auto& asset : llsd::inArray(item["assets"]))
            {
                auto url = asset["data"].asString();
                if (!validImage(url))
                    continue;
                if (asset["type"].asString() == "fullsize")
                {
                    place.image = std::move(url);
                    break;
                }
                if (place.image.empty())
                    place.image = std::move(url);
            }
        }
        places.push_back(std::move(place));
        if (places.size() == 25)
            break;
    }
    return places;
}

std::optional<int> inworld(std::string_view xml)
{
    auto start = xml.find("<inworld>");
    if (start == xml.npos)
        return {};
    xml.remove_prefix(start + 9);
    auto end = xml.find("</inworld>");
    if (end == xml.npos || end > 11)
        return {};
    std::string digits(xml.substr(0, end));
    auto        comma = digits.find(',');
    if (comma != digits.npos)
    {
        if (comma == 0 || comma > 3)
            return {};
        for (; comma < digits.size(); comma += 4)
            if (digits[comma] != ',' || digits.size() - comma < 4 || digits.find(',', comma + 1) < comma + 4)
                return {};
        if (comma != digits.size())
            return {};
        std::erase(digits, ',');
    }
    int value{};
    if (!number(digits, value))
        return {};
    return value;
}

Layout layout(int width, int height, bool grid)
{
    const int margin     = std::clamp(std::min(width / 26, (height - 460) / 3), 10, 76);
    const int formWidth  = std::clamp(width / 3, 300, 410);
    const int formHeight = std::min(height - 2 * margin, 640 + (grid ? 56 : 0));
    const int available  = formHeight - (grid ? 56 : 0);
    const int field      = std::clamp(available / 14, 28, 43);
    const int sign       = std::clamp(available / 19, 14, 33);
    const int connect    = sign + field + std::clamp(available / 12, 38, 54);
    const int server     = connect + field + 3 + std::clamp(available / 32, 10, 20);
    const int location   = server + (grid ? field + 12 : 0);
    const int password   = location + field + std::clamp(available / 9, 54, 68);
    const int username   = password + field + std::clamp(available / 14, 33, 45);

    // Keep thumbnails near their native 12:7 crop, including on ultrawide
    // screens. Reserve 34 on either side for arrows and 12 between cards.
    const int maxWidth   = std::clamp(height / 4, 168, 284);
    const int guide      = std::clamp(width - 3 * margin - formWidth, 180, maxWidth * 4 + 104);
    const int columns    = std::clamp((guide - 56) / 164, 1, 4);
    const int cardWidth  = (guide - 68 - (columns - 1) * 12) / columns;
    const int cardHeight = std::clamp(cardWidth * 7 / 12, 66, std::max(72, height / 5));
    return { margin, formWidth, formHeight, guide, columns, cardHeight, field, sign, connect, server, location, password, username };
}
} // namespace ALLogin
