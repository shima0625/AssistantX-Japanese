#import <Foundation/Foundation.h>
#include <assert.h>
#include "../src/AXTextModelGuard.h"
#include "../src/AXStringsCheck.h"
// Called through the typed signatures AssistantX uses, as the real hooks are.
typedef BOOL (*Usable)(void *);
typedef BOOL (*Recognized)(NSString *, NSString *, NSSet *);
typedef void (*Request)(NSString *, NSString *);
typedef void (*Pick)(NSString *, NSString *, NSString *, BOOL);
typedef BOOL (*Longer)(NSString *, NSString *, NSSet *, BOOL, id, id);
static Usable usable = (Usable)axUsable;
static BOOL unavailable(void *problem) { if (problem) *(NSInteger *)problem = 2; return NO; }
static void *otherThread(void *unused) { assert(!usable(NULL)); return NULL; }
static void requestStub(NSString *text, NSString *ref) { assert(usable(NULL)); assert([ref isEqual:@"test"]); }
static void pickStub(NSString *text, NSString *shown, NSString *ref, BOOL bubble) {
    assert(usable(NULL)); assert([shown isEqual:@"city"] && [ref isEqual:@"test"] && bubble == YES);
}
static BOOL recognizedStub(NSString *text, NSString *ref, NSSet *plugins) {
    assert(usable(NULL));
    pthread_t thread; assert(!pthread_create(&thread, NULL, otherThread, NULL)); pthread_join(thread, NULL);
    ((Request)axRequest)(text, ref);
    if ([text isEqual:@"throw"]) @throw [NSException exceptionWithName:@"test" reason:nil userInfo:nil];
    return ![text isEqual:@"no"];
}
static BOOL longerStub(NSString *text, NSString *ref, NSSet *plugins, BOOL flag, id fifth, id sixth) {
    return flag && [fifth isEqual:@"five"] && [sixth isEqual:@"six"];
}
int main(void) {
    @autoreleasepool {
        assert(!pthread_key_create(&axTextDepth, NULL));
        axOriginalUsable = (AXAnyFunction)unavailable;
        axOriginalRecognized = (AXAnyFunction)recognizedStub;
        axOriginalRequest = (AXAnyFunction)requestStub;
        axOriginalPick = (AXAnyFunction)pickStub;
        Recognized recognized = (Recognized)axRecognized;
        NSInteger problem = 0;
        assert(!usable(&problem) && problem == 2);
        assert(recognized(@"weather", @"test", nil) && !recognized(@"no", @"test", nil));
        assert(!usable(NULL));
        ((Pick)axPick)(@"pick", @"city", @"test", YES);
        assert(!usable(NULL));
        @try { recognized(@"throw", @"test", nil); assert(0); } @catch (NSException *error) {}
        assert(!usable(NULL));
        axOriginalRecognized = (AXAnyFunction)longerStub;
        assert(((Longer)axRecognized)(@"a", @"b", nil, YES, @"five", @"six"));
        puts("text-only guard: nesting, threads, exceptions and extra arguments OK");
        assert([axFormatSignature(@"%2$@ is %1$.1f%%") isEqual:axFormatSignature(@"%.1f %@")]);
        assert(![axFormatSignature(@"%@ %d") isEqual:axFormatSignature(@"%@ %@")]);
        assert(![axFormatSignature(@"%ld") isEqual:axFormatSignature(@"%d")]);
        assert([axFormatSignature(@"100%%") isEqual:@""]);
        puts("string format check OK");
    }
    return 0;
}
