#import <Foundation/Foundation.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>

// Only text-response calls bypass the local ASR readiness check.
// The audio decoder and its model loading checks are not hooked.
static pthread_key_t axTextDepth;
static BOOL (*axOriginalUsable)(void *);
static BOOL (*axOriginalRecognized)(NSString *, NSString *, NSSet *);
static void (*axOriginalRequest)(NSString *, NSString *);
static void (*axOriginalPick)(NSString *, NSString *, NSString *, BOOL);

static uintptr_t axDepth(void) { return (uintptr_t)pthread_getspecific(axTextDepth); }
static void axEnter(void) { pthread_setspecific(axTextDepth, (void *)(axDepth() + 1)); }
static void axLeave(void) { pthread_setspecific(axTextDepth, (void *)(axDepth() - 1)); }
static BOOL axUsable(void *problem) {
    return axDepth() ? YES : axOriginalUsable(problem);
}
static BOOL axRecognized(NSString *text, NSString *refId, NSSet *plugins) {
    axEnter();
    @try { return axOriginalRecognized(text, refId, plugins); }
    @finally { axLeave(); }
}
static void axRequest(NSString *text, NSString *refId) {
    axEnter();
    @try { axOriginalRequest(text, refId); }
    @finally { axLeave(); }
}
static void axPick(NSString *text, NSString *shown, NSString *refId, BOOL bubble) {
    axEnter();
    @try { axOriginalPick(text, shown, refId, bubble); }
    @finally { axLeave(); }
}

static int AXInstallTextModelGuard(void) {
    static BOOL installed;
    if (installed) return 1;
    void *host = dlopen("/Library/MobileSubstrate/DynamicLibraries/AssistantdX.dylib", RTLD_LAZY | RTLD_NOLOAD);
    void *substrate = dlopen("/usr/lib/libsubstrate.dylib", RTLD_LAZY);
    void (*hook)(void *, void *, void **) = substrate ? dlsym(substrate, "MSHookFunction") : NULL;
    void *usable = host ? dlsym(host, "AXSiriLanguageUsable") : NULL;
    void *recognized = host ? dlsym(host, "AXInjectAnswerRecognized") : NULL;
    void *request = host ? dlsym(host, "AXInjectAnswerRequest") : NULL;
    void *pick = host ? dlsym(host, "AXInjectDeliverPick") : NULL;
    if (!hook || !usable || !recognized || !request || !pick) return 0;
    if (pthread_key_create(&axTextDepth, NULL)) return 0;
    hook(usable, (void *)axUsable, (void **)&axOriginalUsable);
    hook(recognized, (void *)axRecognized, (void **)&axOriginalRecognized);
    hook(request, (void *)axRequest, (void **)&axOriginalRequest);
    hook(pick, (void *)axPick, (void **)&axOriginalPick);
    installed = YES;
    return 1;
}
