#import <Foundation/Foundation.h>
#import <objc/runtime.h>
#include <dlfcn.h>
int main(int argc, char **argv) {
    @autoreleasepool {
        // With "incompatible", expect the official parsers to be left untouched.
        if (argc != 3 && argc != 4) return 2;
        BOOL incompatible = argc == 4;
        void *handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
        if (!handle) { puts(dlerror()); return 1; }
        int (*install)(void) = dlsym(handle, "AXJapaneseInstallParsers");
        if (!install || install() == incompatible) { puts("unexpected parser install result"); return 1; }
        id intent = [[[objc_getClass(argv[2]) alloc] init] autorelease];
        NSDictionary *parsers = [intent performSelector:@selector(parsers)];
        if (![parsers objectForKey:@"en"] || ([parsers objectForKey:@"ja"] == nil) != incompatible) return 1;
        if (incompatible) { puts("incompatible strings: official plugin kept, Japanese not added"); return 0; }
        BOOL weather = strstr(argv[2], "Weather") != NULL;
        NSString *input = weather ? @"明日の東京の天気" : @"アップルの株価";
        id request = [[parsers objectForKey:@"ja"] performSelector:@selector(requestForText:) withObject:input];
        if (!request) return 1;
        if (weather) {
            if (![[request valueForKey:@"place"] isEqual:@"東京"] || [[request valueForKey:@"dayOffset"] intValue] != 1) return 1;
        } else if (![[request valueForKey:@"symbol"] isEqual:@"aapl"]) return 1;
        NSString *english = weather ? @"weather in tokyo tomorrow" : @"apple stock price";
        id englishRequest = [[parsers objectForKey:@"en"] performSelector:@selector(requestForText:) withObject:english];
        if (!englishRequest) return 1;
        puts("official plugin loaded; Japanese request OK; original English parser OK");
    }
    return 0;
}
