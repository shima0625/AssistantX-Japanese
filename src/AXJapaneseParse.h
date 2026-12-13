#ifndef AX_JAPANESE_PARSE_H
#define AX_JAPANESE_PARSE_H
#include <string.h>
#include <ctype.h>

/* UTF-8 parser shared by the iOS wrappers and the native regression tests. */
typedef struct {
    char subject[512];
    int day; /* -1: now, 0: today, 1: tomorrow, 2: day after tomorrow */
    int forecast, temperature, extreme, rain, market, change;
} AXJapaneseQuery;

static int axja_has(const char *s, const char *word) { return strstr(s, word) != NULL; }
static void axja_remove(char *s, const char *word) {
    char *p;
    while ((p = strstr(s, word))) memmove(p, p + strlen(word), strlen(p + strlen(word)) + 1);
}
static int axja_normalize(const char *input, char *out, size_t capacity) {
    if (!input || strlen(input) >= capacity) return 0;
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)input; *p; ++p) {
        if (*p < 128 && isspace(*p)) continue;
        out[n++] = *p < 128 ? (char)tolower(*p) : (char)*p;
    }
    out[n] = 0;
    axja_remove(out, "　");
    return n != 0;
}
static int axja_other_intent(const char *s) {
    const char *blocked[] = {"メモ", "リマイン", "アラーム", "タイマー", "知らせて", "通知", "検索", "調べ方", "とは", "意味", "ニュース", "歌", "曲", "電話", "メール", "送って", "案内", NULL};
    for (int i = 0; blocked[i]; ++i) if (axja_has(s, blocked[i])) return 1;
    return 0;
}
static int axja_tail(const char *s) {
    const char *tails[] = {"", "は", "を", "教えて", "教えてください", "を教えて", "を教えてください", "はどう", "はどうですか", "どう", "どうですか", "は何", "は何ですか", "は何度", "何度", "はいくら", "いくら", "を見せて", "を表示して", "を調べて", "を知りたい", "はどうなってる", NULL};
    for (int i = 0; tails[i]; ++i) if (!strcmp(s, tails[i])) return 1;
    return 0;
}
static void axja_strip_end(char *s, const char *suffix) {
    size_t n = strlen(s), k = strlen(suffix);
    if (n >= k && !strcmp(s + n - k, suffix)) s[n-k] = 0;
}
static inline const char *axja_city_key(const char *name) {
    const char *cities[][2] = {{"東京", "tokyo"}, {"大阪", "osaka"}, {"京都", "kyoto"}, {"札幌", "sapporo"}, {"横浜", "yokohama"}, {"名古屋", "nagoya"}, {"神戸", "kobe"}, {"福岡", "fukuoka"}, {"仙台", "sendai"}, {"広島", "hiroshima"}, {"那覇", "naha"}, {"千代田", "chiyoda"}, {"千代田区", "chiyoda"}, {NULL, NULL}};
    for (int i = 0; cities[i][0]; ++i) if (!strcmp(name, cities[i][0])) return cities[i][1];
    return name;
}
static inline int axja_weather(const char *input, AXJapaneseQuery *q) {
    char s[1024];
    memset(q, 0, sizeof(*q)); q->day = -1;
    if (!axja_normalize(input, s, sizeof(s)) || axja_other_intent(s)) return 0;
    axja_strip_end(s, "？"); axja_strip_end(s, "?"); axja_strip_end(s, "。");
    /* Refuse dates we cannot represent rather than silently answering for today. */
    const char *unsupported[] = {"昨日", "一昨日", "来週", "来月", "来年", "月曜", "火曜", "水曜", "木曜", "金曜", "土曜", "日曜", "週末", "日後", "週間後", "今夜", "今晩", "夜", NULL};
    /* Remove supported relative dates before checking absolute dates. */
    if (axja_has(s, "明後日") || axja_has(s, "あさって")) q->day = 2;
    else if (axja_has(s, "明日") || axja_has(s, "あした")) q->day = 1;
    else if (axja_has(s, "今日") || axja_has(s, "きょう")) q->day = 0;
    const char *times[] = {"明後日", "あさって", "明日", "あした", "今日", "きょう", "今の", "現在の", NULL};
    for (int i = 0; times[i]; ++i) axja_remove(s, times[i]);
    for (int i = 0; unsupported[i]; ++i) if (axja_has(s, unsupported[i])) return 0;
    for (const char *d = s; *d; ++d) if (*d >= '0' && *d <= '9') return 0;
    while (strstr(s, "のの")) { char *p = strstr(s, "のの"); memmove(p, p + strlen("の"), strlen(p + strlen("の")) + 1); }
    const char *keys[] = {"最高気温", "最低気温", "天気予報", "天気", "気温", "雨は降る", "雨が降る", "雨降る", "傘はいる", "傘いる", NULL};
    char *p = NULL; int key = -1;
    for (int i = 0; keys[i]; ++i) if ((p = strstr(s, keys[i]))) { key = i; break; }
    if (!p) return 0;
    const char *tail = p + strlen(keys[key]);
    if (!axja_tail(tail) && !(key >= 5 && (!strcmp(tail, "の") || !strcmp(tail, "か") || !strcmp(tail, "かな")))) return 0;
    *p = 0;
    while (!strncmp(s, "の", strlen("の"))) memmove(s, s + strlen("の"), strlen(s + strlen("の")) + 1);
    axja_strip_end(s, "の"); axja_strip_end(s, "では"); axja_strip_end(s, "で"); axja_strip_end(s, "は");
    if (strlen(s) >= sizeof(q->subject)) return 0;
    if (strcmp(s, "ここ") && strcmp(s, "現在地") && strcmp(s, "今いる場所")) strcpy(q->subject, s);
    q->temperature = key == 0 || key == 1 || key == 4;
    q->extreme = key == 0 ? 1 : key == 1 ? 2 : 0;
    q->rain = key >= 5;
    q->forecast = q->day > 0 || key == 2 || key >= 8;
    return 1;
}
static inline int axja_stocks(const char *input, AXJapaneseQuery *q) {
    char s[1024];
    memset(q, 0, sizeof(*q));
    if (!axja_normalize(input, s, sizeof(s)) || axja_other_intent(s)) return 0;
    axja_strip_end(s, "？"); axja_strip_end(s, "?"); axja_strip_end(s, "。");
    if (axja_has(s, "明日") || axja_has(s, "昨日") || axja_has(s, "来週") || axja_has(s, "先週") || axja_has(s, "予想")) return 0;
    if (!strncmp(s, "今日の", strlen("今日の"))) memmove(s, s + strlen("今日の"), strlen(s + strlen("今日の")) + 1);
    if (!strcmp(s, "株価") || !strcmp(s, "株価は") || !strcmp(s, "株価を教えて") || !strcmp(s, "株式市場はどう") || !strcmp(s, "持ち株はどう")) { q->market = 1; return 1; }
    char *p = strstr(s, "株価");
    if (!p || !axja_tail(p + strlen("株価"))) return 0;
    *p = 0; axja_strip_end(s, "の");
    if (!*s || strlen(s) >= sizeof(q->subject)) return 0;
    const char *aliases[][2] = {{"アップル", "aapl"}, {"apple", "aapl"}, {"マイクロソフト", "msft"}, {"テスラ", "tsla"}, {"アマゾン", "amzn"}, {"トヨタ", "7203.t"}, {"トヨタ自動車", "7203.t"}, {"任天堂", "7974.t"}, {"ソニー", "6758.t"}, {"日経平均", "^n225"}, {"日経平均株価", "^n225"}, {NULL, NULL}};
    for (int i = 0; aliases[i][0]; ++i) if (!strcmp(s, aliases[i][0])) { strcpy(q->subject, aliases[i][1]); return 1; }
    if (strlen(s) == 4 && strspn(s, "0123456789") == 4) { strcpy(q->subject, s); strcat(q->subject, ".t"); return 1; }
    strcpy(q->subject, s);
    return 1;
}
#endif
