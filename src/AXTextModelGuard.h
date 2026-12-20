#import <Foundation/Foundation.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>

// Only text-response calls bypass the local ASR readiness check.
// The audio decoder and its model loading checks are not hooked.
// Arguments are passed through untyped, so the hooks do not depend on how many
// object, pointer or BOOL arguments the installed AssistantX version uses.
#define AX_PARAMS void *a, void *b, void *c, void *d, void *e, void *f, void *g, void *h
#define AX_ARGS a, b, c, d, e, f, g, h
typedef uintptr_t (*AXAnyFunction)(AX_PARAMS);
static pthread_key_t axTextDepth;
static AXAnyFunction axOriginalUsable, axOriginalRecognized, axOriginalRequest, axOriginalPick;

static uintptr_t axDepth(void) { return (uintptr_t)pthread_getspecific(axTextDepth); }
static uintptr_t axTextCall(AXAnyFunction original, AX_PARAMS) {
    pthread_setspecific(axTextDepth, (void *)(axDepth() + 1));
    @try { return original(AX_ARGS); }
    @finally { pthread_setspecific(axTextDepth, (void *)(axDepth() - 1)); }
}
static uintptr_t axUsable(AX_PARAMS) { return axDepth() ? YES : axOriginalUsable(AX_ARGS); }
static uintptr_t axRecognized(AX_PARAMS) { return axTextCall(axOriginalRecognized, AX_ARGS); }
static uintptr_t axRequest(AX_PARAMS) { return axTextCall(axOriginalRequest, AX_ARGS); }
static uintptr_t axPick(AX_PARAMS) { return axTextCall(axOriginalPick, AX_ARGS); }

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
