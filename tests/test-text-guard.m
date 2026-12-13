#import <Foundation/Foundation.h>
#include <assert.h>
#include "../src/AXTextModelGuard.h"
static BOOL unavailable(void *problem) { return NO; }
static void *otherThread(void *unused) { assert(!axUsable(NULL)); return NULL; }
static void requestStub(NSString *text, NSString *ref) { assert(axUsable(NULL)); }
static void pickStub(NSString *text, NSString *shown, NSString *ref, BOOL bubble) { assert(axUsable(NULL)); }
static BOOL recognizedStub(NSString *text, NSString *ref, NSSet *plugins) {
    assert(axUsable(NULL));
    pthread_t thread; assert(!pthread_create(&thread, NULL, otherThread, NULL)); pthread_join(thread, NULL);
    axRequest(text, ref);
    if ([text isEqual:@"throw"]) @throw [NSException exceptionWithName:@"test" reason:nil userInfo:nil];
    return YES;
}
int main(void) {
    @autoreleasepool {
        assert(!pthread_key_create(&axTextDepth, NULL));
        axOriginalUsable = unavailable;
        axOriginalRecognized = recognizedStub;
        axOriginalRequest = requestStub;
        axOriginalPick = pickStub;
        assert(!axUsable(NULL));
        assert(axRecognized(@"weather", @"test", nil));
        assert(!axUsable(NULL));
        axPick(@"pick", @"city", @"test", NO);
        assert(!axUsable(NULL));
        @try { axRecognized(@"throw", @"test", nil); assert(0); } @catch (NSException *error) {}
        assert(!axUsable(NULL));
        puts("text-only guard: nesting, thread isolation, pick and exception cleanup OK");
    }
    return 0;
}
