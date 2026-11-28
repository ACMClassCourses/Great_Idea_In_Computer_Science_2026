#ifndef BLOOM_FILTER_NBA_LOCAL_WEB_HPP
#define BLOOM_FILTER_NBA_LOCAL_WEB_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace nba_local_web_detail {

// 这是一个哈希函数
inline std::uint64_t mix64(std::uint64_t value) {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31);
}

// 生成随机种子
inline std::uint64_t random_seed() {
    std::random_device rd;
    std::uint64_t high = static_cast<std::uint64_t>(rd());
    std::uint64_t low = static_cast<std::uint64_t>(rd());
    return mix64((high << 32) ^ low ^ static_cast<std::uint64_t>(std::time(NULL)));
}

// 按数量级（对数均匀）在 [1000, 200000] 内随机生成站点总页数
inline std::size_t pick_total_pages(std::uint64_t seed) {
    const double kMinLog = std::log10(1000.0);
    const double kMaxLog = std::log10(200000.0);
    double ratio = static_cast<double>(
        mix64(seed ^ 0xd1b54a32d192ed03ULL) % 1000000ULL) / 1000000.0;
    double value = std::pow(10.0, kMinLog + ratio * (kMaxLog - kMinLog));
    std::size_t pages = static_cast<std::size_t>(value + 0.5);
    if (pages < 1000) {
        return 1000;
    }
    if (pages > 200000) {
        return 200000;
    }
    return pages;
}

}  // namespace nba_local_web_detail

// 页由此页URL，内容，以及一堆URL链接组成
struct Page {
    std::string url;
    std::string content;
    std::vector<std::string> links;
};

class NBALocalWeb {
public:
    // 默认构造：随机种子，按数量级随机生成 1000 ~ 200000 页的未知规模站点
    NBALocalWeb()
        : total_pages_(0),
          seed_(nba_local_web_detail::random_seed()),
          fetched_(),
          fetched_count_(0),
          started_(false),
          start_clock_(0) {
        total_pages_ = nba_local_web_detail::pick_total_pages(seed_);
        fetched_.assign(total_pages_, 0);
    }

    // 指定种子构造：确定性随机生成 1000 ~ 200000 页（便于复现实验）
    explicit NBALocalWeb(std::uint64_t seed)
        : total_pages_(nba_local_web_detail::pick_total_pages(seed)),
          seed_(seed),
          fetched_(total_pages_, 0),
          fetched_count_(0),
          started_(false),
          start_clock_(0) {
    }

    void reset() {
        for (std::size_t i = 0; i < fetched_.size(); ++i) {
            fetched_[i] = 0;
        }
        fetched_count_ = 0;
        started_ = false;
        start_clock_ = 0;
    }

    std::vector<std::string> seed_urls() {
        mark_started();
        std::vector<std::string> seeds;
        if (total_pages_ == 0) {
            return seeds;
        }
        std::size_t seed_count = total_pages_ < 3 ? total_pages_ : 3;
        for (std::size_t i = 0; i < seed_count; ++i) {
            seeds.push_back(make_url(i));
        }
        return seeds;
    }

    Page fetch(const std::string& url) {
        mark_started();
        std::size_t page_id = 0;
        if (!parse_url(url, page_id)) {
            throw std::runtime_error("Invalid URL: " + url);
        }
        // 重复抓取会报错
        if (fetched_[page_id] != 0) {
            throw std::runtime_error("Duplicate fetch: " + url);
        }

        fetched_[page_id] = 1;
        ++fetched_count_;

        Page page;
        page.url = url;
        page.content = make_content(page_id);
        page.links = make_links(page_id);
        return page;
    }

    std::size_t fetched_count() const {
        return fetched_count_;
    }

    // 计算爬出网页比例
    double coverage() const {
        if (total_pages_ == 0) {
            return 1.0;
        }
        return static_cast<double>(fetched_count_)
            / static_cast<double>(total_pages_);
    }

    // 计算运行时间
    double elapsed_ms() const {
        if (!started_) {
            return 0.0;
        }
        std::clock_t now = std::clock();
        return 1000.0 * static_cast<double>(now - start_clock_)
            / static_cast<double>(CLOCKS_PER_SEC);
    }

    // 打印总页数、爬出率和用时
    void print_report(const std::string& label = "") const {
        if (!label.empty()) {
            std::cout << "[" << label << "] ";
        }
        std::cout << "total_pages=" << total_pages_
                  << " | coverage=" << std::fixed << std::setprecision(2)
                  << (coverage() * 100.0) << "%"
                  << " | time=" << elapsed_ms() << " ms\n";
    }

private:
    static const std::size_t kTeamCount = 30;
    static const std::size_t kCategoryCount = 6;

    // 开始计时
    void mark_started() {
        if (!started_) {
            started_ = true;
            start_clock_ = std::clock();
        }
    }

    // 选一个队伍
    static const char* team_slug(std::size_t index) {
        static const char* kSlugs[kTeamCount] = {
            "lakers", "warriors", "celtics", "nuggets", "mavericks",
            "bucks", "thunder", "spurs", "timberwolves", "suns",
            "sixers", "knicks", "heat", "cavaliers", "pacers",
            "clippers", "rockets", "grizzlies", "kings", "magic",
            "hawks", "pelicans", "bulls", "raptors", "pistons",
            "hornets", "nets", "jazz", "blazers", "wizards"
        };
        return kSlugs[index % kTeamCount];
    }

    // 选一个队伍名称
    static const char* team_name(std::size_t index) {
        static const char* kNames[kTeamCount] = {
            "Los Angeles Lakers", "Golden State Warriors", "Boston Celtics",
            "Denver Nuggets", "Dallas Mavericks", "Milwaukee Bucks",
            "Oklahoma City Thunder", "San Antonio Spurs", "Minnesota Timberwolves",
            "Phoenix Suns", "Philadelphia 76ers", "New York Knicks",
            "Miami Heat", "Cleveland Cavaliers", "Indiana Pacers",
            "LA Clippers", "Houston Rockets", "Memphis Grizzlies",
            "Sacramento Kings", "Orlando Magic", "Atlanta Hawks",
            "New Orleans Pelicans", "Chicago Bulls", "Toronto Raptors",
            "Detroit Pistons", "Charlotte Hornets", "Brooklyn Nets",
            "Utah Jazz", "Portland Trail Blazers", "Washington Wizards"
        };
        return kNames[index % kTeamCount];
    }

    // 选一个球星
    static const char* team_star(std::size_t index) {
        static const char* kStars[kTeamCount] = {
            "LeBron James", "Stephen Curry", "Jayson Tatum",
            "Nikola Jokic", "Luka Doncic", "Giannis Antetokounmpo",
            "Shai Gilgeous-Alexander", "Victor Wembanyama", "Anthony Edwards",
            "Kevin Durant", "Joel Embiid", "Jalen Brunson",
            "Jimmy Butler", "Donovan Mitchell", "Tyrese Haliburton",
            "Kawhi Leonard", "Alperen Sengun", "Ja Morant",
            "De'Aaron Fox", "Paolo Banchero", "Trae Young",
            "Zion Williamson", "Coby White", "Scottie Barnes",
            "Cade Cunningham", "LaMelo Ball", "Cam Thomas",
            "Lauri Markkanen", "Anfernee Simons", "Jordan Poole"
        };
        return kStars[index % kTeamCount];
    }

    // 选择类别
    static const char* category_slug(std::size_t index) {
        static const char* kCategories[kCategoryCount] = {
            "game", "recap", "player", "stats", "trade", "playoffs"
        };
        return kCategories[index % kCategoryCount];
    }

    // 给page随机一个team
    std::size_t page_team(std::size_t page_id) const {
        if (page_id < kTeamCount) {
            return page_id;
        }
        std::uint64_t h = nba_local_web_detail::mix64(
            static_cast<std::uint64_t>(page_id) ^ (seed_ * 0x9e3779b97f4a7c15ULL));
        return static_cast<std::size_t>(h % kTeamCount);
    }

    // 给page随机一个类别
    std::size_t page_category(std::size_t page_id) const {
        std::uint64_t h = nba_local_web_detail::mix64(
            static_cast<std::uint64_t>(page_id) + seed_ + 17ULL);
        return static_cast<std::size_t>(h % kCategoryCount);
    }

    // 为一个page_id创建一个url
    std::string make_url(std::size_t page_id) const {
        std::size_t team = page_team(page_id);
        if (page_id < kTeamCount) {
            return std::string("https://nba.local.web/")
                + team_slug(team) + "/home/" + std::to_string(page_id);
        }
        std::size_t category = page_category(page_id);
        return std::string("https://nba.local.web/")
            + team_slug(team) + "/" + category_slug(category)
            + "/" + std::to_string(page_id);
    }

    // 找到url对应的page_id
    bool parse_url(const std::string& url, std::size_t& page_id) const {
        if (total_pages_ == 0) {
            return false;
        }
        std::size_t slash = url.rfind('/');
        if (slash == std::string::npos || slash + 1 >= url.size()) {
            return false;
        }

        std::size_t value = 0;
        for (std::size_t i = slash + 1; i < url.size(); ++i) {
            char ch = url[i];
            if (ch < '0' || ch > '9') {
                return false;
            }
            std::size_t digit = static_cast<std::size_t>(ch - '0');
            if (value > (total_pages_ - 1) / 10) {
                return false;
            }
            value = value * 10 + digit;
            if (value >= total_pages_) {
                return false;
            }
        }
        // 调用make_url验证page
        if (make_url(value) != url) {
            return false;
        }
        page_id = value;
        return true;
    }

    std::string make_content(std::size_t page_id) const {
        std::size_t team = page_team(page_id);
        if (page_id < kTeamCount) {
            return std::string("Title: ") + team_name(team) + " Team Hub\n"
                + "Star: " + team_star(team) + "\n"
                + "Summary: Official NBA local hub for " + team_name(team)
                + " (page #" + std::to_string(page_id) + ").";
        }

        std::uint64_t h = nba_local_web_detail::mix64(
            static_cast<std::uint64_t>(page_id) * 0x94d049bb133111ebULL ^ seed_);
        std::size_t opp = (team + 1 + static_cast<std::size_t>(h % (kTeamCount - 1)))
            % kTeamCount;
        std::size_t category = page_category(page_id);

        if (category == 0 || category == 1) {
            int home_score = 96 + static_cast<int>((h >> 8) % 36ULL);
            int away_score = 96 + static_cast<int>((h >> 16) % 36ULL);
            if (home_score == away_score) {
                home_score += 3;
            }
            int star_pts = 20 + static_cast<int>((h >> 24) % 25ULL);
            return std::string("Title: ") + team_name(team) + " "
                + std::to_string(home_score) + " - "
                + std::to_string(away_score) + " " + team_name(opp)
                + " (Game #" + std::to_string(page_id) + ")\n"
                + "Spotlight: " + team_star(team) + " ("
                + std::to_string(star_pts) + " pts)\n"
                + "Summary: NBA local game recap between "
                + team_name(team) + " and " + team_name(opp) + ".";
        }

        if (category == 2 || category == 3) {
            int ppg = 18 + static_cast<int>((h >> 8) % 16ULL);
            int apg = 4 + static_cast<int>((h >> 16) % 8ULL);
            return std::string("Title: ") + team_star(team)
                + " Season Stats (#" + std::to_string(page_id) + ")\n"
                + "Team: " + team_name(team) + "\n"
                + "Summary: NBA local stats snapshot for " + team_star(team)
                + " (" + std::to_string(ppg) + " ppg, "
                + std::to_string(apg) + " apg).";
        }

        return std::string("Title: NBA ")
            + (category == 4 ? "Trade Rumor" : "Playoff Race")
            + " (#" + std::to_string(page_id) + ")\n"
            + "Teams: " + team_name(team) + ", " + team_name(opp) + "\n"
            + "Summary: NBA local report following " + team_star(team)
            + " and " + team_star(opp) + ".";
    }

    std::vector<std::string> make_links(std::size_t page_id) const {
        std::vector<std::string> links;
        if (total_pages_ == 1) {
            links.push_back(make_url(0));
            return links;
        }

        std::uint64_t state = nba_local_web_detail::mix64(
            static_cast<std::uint64_t>(page_id) * 0xbf58476d1ce4e5b9ULL ^ seed_);
        int random_edges = 4 + static_cast<int>(state % 3ULL);
        int hot_edges = 3 + static_cast<int>((state >> 8) % 3ULL);
        links.reserve(static_cast<std::size_t>(3 + random_edges + hot_edges));

        // 两条保底环边，保证全图 100% 连通且有冗余路径。
        links.push_back(make_url((page_id + 1) % total_pages_));
        links.push_back(make_url((page_id + 3) % total_pages_));

        // 指回当前页面所属 NBA 球队主页的导航链接。
        std::size_t team_hub = page_team(page_id);
        if (team_hub < total_pages_) {
            links.push_back(make_url(team_hub));
        }

        // 全站伪随机跳转链接，反复回访各时期旧页面。
        for (int i = 0; i < random_edges; ++i) {
            state = nba_local_web_detail::mix64(state + static_cast<std::uint64_t>(i + 1));
            std::size_t target = static_cast<std::size_t>(state % total_pages_);
            links.push_back(make_url(target));
        }

        // 指向球队主页与热门页面的链接，制造高频重复 URL。
        std::size_t hot_pool = total_pages_ < 100 ? total_pages_ : 100;
        for (int i = 0; i < hot_edges; ++i) {
            state = nba_local_web_detail::mix64(state + static_cast<std::uint64_t>(i + 101));
            std::size_t target = static_cast<std::size_t>(state % hot_pool);
            links.push_back(make_url(target));
        }

        return links;
    }

    std::size_t total_pages_;
    std::uint64_t seed_;
    std::vector<std::uint8_t> fetched_;
    std::size_t fetched_count_;
    bool started_;
    std::clock_t start_clock_;
};

#endif
