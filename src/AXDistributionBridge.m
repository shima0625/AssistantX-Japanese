#import <Foundation/Foundation.h>
#import <objc/runtime.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include "AXJapaneseParse.h"
#include "AXStringsCheck.h"
#ifdef AX_JAPANESE_WEATHER
#include "AXTextModelGuard.h"
#endif

// Forward the host table and interface unchanged to the official plugin.
// No public-source AXHostAPI layout is used by this compatibility layer.
static void *originalHandle;
static IMP originalParsers;
static const void *(*originalMain)(const void *, uint32_t);
static NSDictionary *replacementParsers(id self, SEL selector);
const void *AXPluginMain(const void *host, uint32_t version);

#ifdef AX_JAPANESE_WEATHER
#define AX_INTENT_CLASS "AXWeatherIntent"
#define AX_REQUEST_CLASS "AXWeatherRequest"
#define AX_PARSER_CLASS AXDistributionWeatherJapanese
#else
#define AX_INTENT_CLASS "AXStocksIntent"
#define AX_REQUEST_CLASS "AXStocksRequest"
#define AX_PARSER_CLASS AXDistributionStocksJapanese
#endif

static void AXJapaneseRecord(const char *event, uint32_t value) {
    FILE *file = fopen("/var/mobile/Library/Logs/AssistantXJapanese.log", "a");
    if (file) { fprintf(file, "%s %s %u\n", AX_INTENT_CLASS, event, value); fclose(file); }
}

@interface AX_PARSER_CLASS : NSObject
- (id)requestForText:(NSString *)text;
@end
@implementation AX_PARSER_CLASS
// The request object belongs to the official plugin. If a property is renamed
// there, leave the query unanswered instead of raising inside Siri.
- (id)requestForText:(NSString *)text {
    @try { return [self buildRequestForText:text]; }
    @catch (NSException *error) {
        AXJapaneseRecord("request-incompatible", 0);
        NSLog(@"[AXJapanese] request: %@", error);
        return nil;
    }
}
- (id)buildRequestForText:(NSString *)text {
    AXJapaneseQuery query;
#ifndef AX_JAPANESE_WEATHER
    NSString *(*shownText)(void) = dlsym(originalHandle, "AXRequestShownText");
    if (shownText) text = shownText() ?: text;
#endif
    const char *utf8 = [[text precomposedStringWithCompatibilityMapping] UTF8String];
#ifdef AX_JAPANESE_WEATHER
    if (!axja_weather(utf8, &query)) { AXJapaneseRecord("Japanese-unmatched", 0); return nil; }
#else
    if (!axja_stocks(utf8, &query)) { AXJapaneseRecord("Japanese-unmatched", 0); return nil; }
#endif
    AXJapaneseRecord("Japanese-matched", 1);
    id request = [[[objc_getClass(AX_REQUEST_CLASS) alloc] init] autorelease];
    if (!request) return nil;
    NSString *subject = [NSString stringWithUTF8String:query.subject];
#ifdef AX_JAPANESE_WEATHER
    // Use an alias only when the corresponding city is actually saved.
    NSArray *(*cities)(id *) = dlsym(originalHandle, "AXWeatherCities");
    if (subject.length && cities) {
        id local = nil;
        NSArray *saved = cities(&local);
        NSMutableArray *all = saved ? [[saved mutableCopy] autorelease] : [NSMutableArray array];
        if (local) [all addObject:local];
        NSString *key = [NSString stringWithUTF8String:axja_city_key([[subject lowercaseString] UTF8String])];
        NSMutableSet *names = [NSMutableSet set];
        for (id city in all) {
            NSString *name = [city valueForKey:@"name"];
            if (![name isKindOfClass:[NSString class]]) continue;
            NSString *candidate = [NSString stringWithUTF8String:axja_city_key([[name lowercaseString] UTF8String])];
            if ([candidate isEqual:key]) [names addObject:name];
        }
        if (names.count == 1) subject = [names anyObject];
    }
    [request setValue:@(query.day) forKey:@"dayOffset"];
    [request setValue:@(query.forecast ? 1 : 0) forKey:@"view"];
    [request setValue:subject.length ? subject : nil forKey:@"place"];
    [request setValue:@(query.temperature ? 2 : query.rain ? 1 : 0) forKey:@"insight"];
    [request setValue:@(query.extreme) forKey:@"extreme"];
#else
    [request setValue:[NSNumber numberWithBool:YES] forKey:@"readsAsStocks"];
    [request setValue:@(query.market) forKey:@"asksAboutMarket"];
    [request setValue:@0 forKey:@"insight"];
    [request setValue:subject.length ? @[subject] : @[] forKey:@"words"];
    NSCharacterSet *symbols = [NSCharacterSet characterSetWithCharactersInString:@"abcdefghijklmnopqrstuvwxyz0123456789.^=-"];
    if (subject.length && [subject rangeOfCharacterFromSet:[symbols invertedSet]].location == NSNotFound)
        [request setValue:subject forKey:@"symbol"];
#endif
    return request;
}
@end

static NSDictionary *replacementParsers(id self, SEL selector) {
    NSDictionary *existing = ((id (*)(id, SEL))originalParsers)(self, selector);
    NSMutableDictionary *result = existing ? [[existing mutableCopy] autorelease] : [NSMutableDictionary dictionary];
    // Prefer an official Japanese parser if AssistantX ever ships one.
    if (![result objectForKey:@"ja"])
        [result setObject:[[[AX_PARSER_CLASS alloc] init] autorelease] forKey:@"ja"];
    return result;
}

static NSString *pluginPath(void) {
    Dl_info info;
    if (!dladdr((const void *)&AXPluginMain, &info) || !info.dli_fname) return nil;
    return [NSString stringWithUTF8String:info.dli_fname];
}

static int loadOriginal(void) {
    if (originalMain) return 1;
    NSString *path = [pluginPath() stringByAppendingString:@".assistantx-original"];
    if (!path) return 0;
    originalHandle = dlopen([path fileSystemRepresentation], RTLD_NOW | RTLD_LOCAL);
    if (!originalHandle) { NSLog(@"[AXJapanese] dlopen: %s", dlerror()); return 0; }
    originalMain = dlsym(originalHandle, "AXPluginMain");
    return originalMain != NULL;
}

// Also used by the on-device smoke test, without invoking host callbacks.
int AXJapaneseInstallParsers(void) {
    if (originalParsers) return 1;
    if (!loadOriginal()) return 0;
    NSString *key = axIncompatibleString([pluginPath() stringByDeletingLastPathComponent]);
    if (key) { NSLog(@"[AXJapanese] incompatible string: %@", key); return 0; }
    Method method = class_getInstanceMethod(objc_getClass(AX_INTENT_CLASS), @selector(parsers));
    if (!method || !objc_getClass(AX_REQUEST_CLASS)) return 0;
    originalParsers = method_getImplementation(method);
    method_setImplementation(method, (IMP)replacementParsers);
    return 1;
}

// The official plugin always starts, even when Japanese cannot be added to it.
const void *AXPluginMain(const void *host, uint32_t version) {
    @autoreleasepool {
        if (!loadOriginal()) return NULL;
        int japanese = 0;
        @try { japanese = AXJapaneseInstallParsers(); }
        @catch (NSException *error) { NSLog(@"[AXJapanese] install: %@", error); }
        AXJapaneseRecord("japanese-installed", japanese);
        const void *result = originalMain(host, version);
#ifdef AX_JAPANESE_WEATHER
        if (result && japanese) AXJapaneseRecord("text-model-guard", AXInstallTextModelGuard());
#endif
        AXJapaneseRecord(result ? "host-ready" : "host-rejected", version);
        return result;
    }
}
