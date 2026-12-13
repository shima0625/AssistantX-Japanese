#include <assert.h>
#include <stdio.h>
#include "../src/AXJapaneseParse.h"

int main(void) {
    AXJapaneseQuery q;
    struct { const char *text, *place; int day, forecast, temp, extreme, rain; } weather[] = {
        {"東京の天気", "東京", -1, 0, 0, 0, 0},
        {"明日の東京の天気は？", "東京", 1, 1, 0, 0, 0},
        {"東京の明日の天気を教えて", "東京", 1, 1, 0, 0, 0},
        {"明後日の大阪の天気予報", "大阪", 2, 1, 0, 0, 0},
        {"今の気温は何度", "", -1, 0, 1, 0, 0},
        {"今日の最高気温", "", 0, 0, 1, 1, 0},
        {"明日の最低気温", "", 1, 1, 1, 2, 0},
        {"ここでは雨が降る？", "", -1, 0, 0, 0, 1},
        {"明日傘いる？", "", 1, 1, 0, 0, 1},
        {"東京 の 天気 を 教えて", "東京", -1, 0, 0, 0, 0},
        {"現在地の天気", "", -1, 0, 0, 0, 0},
        {"日光の天気", "日光", -1, 0, 0, 0, 0},
    };
    for (size_t i = 0; i < sizeof(weather)/sizeof(*weather); ++i) {
        assert(axja_weather(weather[i].text, &q));
        assert(!strcmp(q.subject, weather[i].place));
        assert(q.day == weather[i].day && q.forecast == weather[i].forecast);
        assert(q.temperature == weather[i].temp && q.extreme == weather[i].extreme && q.rain == weather[i].rain);
    }
    const char *reject[] = {"天気をメモして", "雨の歌を流して", "自宅まで案内して", "来週の天気", "昨日の天気", "12月24日の天気", "明日の夜の天気", "月曜日の天気", "天気とは", "天気を検索して", "天気アプリを開いて", "株価を通知して", "明日のアップルの株価", "", NULL};
    for (int i = 0; reject[i]; ++i) { assert(!axja_weather(reject[i], &q)); assert(!axja_stocks(reject[i], &q)); }
    struct { const char *text, *symbol; } stocks[] = {
        {"アップルの株価", "aapl"}, {"今日のトヨタの株価は？", "7203.t"},
        {"7974の株価を教えて", "7974.t"}, {"AAPL の株価はいくら", "aapl"},
        {"ソニーの株価を見せて", "6758.t"}, {"日経平均の株価", "^n225"},
        {"任天堂の株価", "7974.t"}, {"テスト会社の株価", "テスト会社"},
        {"7203.Tの株価", "7203.t"},
    };
    for (size_t i = 0; i < sizeof(stocks)/sizeof(*stocks); ++i) {
        assert(axja_stocks(stocks[i].text, &q)); assert(!strcmp(q.subject, stocks[i].symbol));
        assert(!q.market);
    }
    assert(axja_stocks("株価を教えて", &q) && q.market);
    assert(!strcmp(axja_city_key("東京"), axja_city_key("tokyo")));
    assert(!strcmp(axja_city_key("大阪"), "osaka"));
    assert(!strcmp(axja_city_key("日光"), "日光"));
    assert(!axja_weather(NULL, &q)); assert(!axja_stocks(NULL, &q));
    char huge[2048]; memset(huge, 'x', sizeof(huge)); huge[sizeof(huge)-1] = 0;
    assert(!axja_weather(huge, &q)); assert(!axja_stocks(huge, &q));
    puts("日本語解析: 地名・日付・銘柄・対象外の入力・入力長のテストに成功しました。");
    return 0;
}
