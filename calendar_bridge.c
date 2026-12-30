#include <dispatch/dispatch.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdint.h>

extern void nepali_date_nav_cb(int64_t delta);
extern void nepali_date_wake_cb(void);
extern void nepali_date_tick_cb(void *ctx);
extern void nepali_date_menu_open_cb(void);
extern void nepali_date_menu_close_cb(void);

static id g_nav_target = nil;
static dispatch_source_t g_timer = NULL;
static int64_t g_menu_open = 0;

static void nd_on_nav(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    int64_t tag = ((int64_t(*)(id, SEL))objc_msgSend)(sender, sel_registerName("tag"));
    nepali_date_nav_cb(tag);
}

static void nd_on_wake(id self, SEL _cmd, id note) {
    (void)self;
    (void)_cmd;
    (void)note;
    nepali_date_wake_cb();
}

static void nd_menu_will_open(id self, SEL _cmd, id menu) {
    (void)self;
    (void)_cmd;
    (void)menu;
    g_menu_open = 1;
    nepali_date_menu_open_cb();
}

static void nd_menu_did_close(id self, SEL _cmd, id menu) {
    (void)self;
    (void)_cmd;
    (void)menu;
    g_menu_open = 0;
    nepali_date_menu_close_cb();
}

static void nd_init_nav_target(void *ctx) {
    (void)ctx;
    Class base = objc_getClass("NSObject");
    Class cls = objc_allocateClassPair(base, "NepaliDateNavTarget", 0);
    if (cls != Nil) {
        class_addMethod(cls, sel_registerName("onNav:"), (IMP)nd_on_nav, "v@:@");
        class_addMethod(cls, sel_registerName("onWake:"), (IMP)nd_on_wake, "v@:@");
        class_addMethod(cls, sel_registerName("menuWillOpen:"), (IMP)nd_menu_will_open, "v@:@");
        class_addMethod(cls, sel_registerName("menuDidClose:"), (IMP)nd_menu_did_close, "v@:@");
        objc_registerClassPair(cls);
        id alloc_obj = ((id(*)(Class, SEL))objc_msgSend)(cls, sel_registerName("alloc"));
        g_nav_target = ((id(*)(id, SEL))objc_msgSend)(alloc_obj, sel_registerName("init"));
    }
}

void *nepali_date_nav_target(void) {
    static dispatch_once_t once;
    dispatch_once_f(&once, NULL, nd_init_nav_target);
    return (void *)g_nav_target;
}

static void nd_timer_fire(void *ctx) {
    (void)ctx;
    nepali_date_tick_cb(NULL);
}

static void nd_init_timer(void *ctx) {
    (void)ctx;
    g_timer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, dispatch_get_main_queue());
    if (g_timer != NULL) {
        dispatch_source_set_event_handler_f(g_timer, nd_timer_fire);
        dispatch_resume(g_timer);
    }
}

void nepali_date_schedule_ns(int64_t delay_ns) {
    static dispatch_once_t once;
    dispatch_once_f(&once, NULL, nd_init_timer);
    if (g_timer == NULL) return;
    if (delay_ns < 50000000LL) delay_ns = 50000000LL;
    dispatch_time_t when = dispatch_time(DISPATCH_TIME_NOW, delay_ns);
    dispatch_source_set_timer(g_timer, when, DISPATCH_TIME_FOREVER, 10000000ULL);
}

int64_t nepali_date_is_menu_open(void) {
    return g_menu_open;
}

void nepali_date_set_menu_delegate(void *ns_menu) {
    if (!ns_menu) return;
    id target = (id)nepali_date_nav_target();
    if (!target) return;
    ((void(*)(id, SEL, id))objc_msgSend)((id)ns_menu, sel_registerName("setDelegate:"), target);
}

void nepali_date_clear_assoc(void *obj, const char *key) {
    if (!obj || !key) return;
    objc_setAssociatedObject((id)obj, key, nil, OBJC_ASSOCIATION_ASSIGN);
}

void nepali_date_register_wake_observer(void) {
    id target = (id)nepali_date_nav_target();
    if (!target) return;
    Class ws_cls = objc_getClass("NSWorkspace");
    id ws = ((id(*)(Class, SEL))objc_msgSend)(ws_cls, sel_registerName("sharedWorkspace"));
    if (!ws) return;
    id nc = ((id(*)(id, SEL))objc_msgSend)(ws, sel_registerName("notificationCenter"));
    if (!nc) return;
    Class str_cls = objc_getClass("NSString");
    id name = ((id(*)(Class, SEL, const char *))objc_msgSend)(
        str_cls, sel_registerName("stringWithUTF8String:"), "NSWorkspaceDidWakeNotification");
    ((void(*)(id, SEL, id, SEL, id, id))objc_msgSend)(
        nc, sel_registerName("addObserver:selector:name:object:"),
        target, sel_registerName("onWake:"), name, nil);
}

void nepali_date_register_login_item(void) {
    Class bundle_cls = objc_getClass("NSBundle");
    id bundle = ((id(*)(Class, SEL))objc_msgSend)(bundle_cls, sel_registerName("mainBundle"));
    if (!bundle) return;
    id path = ((id(*)(id, SEL))objc_msgSend)(bundle, sel_registerName("bundlePath"));
    if (!path) return;
    Class str_cls = objc_getClass("NSString");
    id suffix = ((id(*)(Class, SEL, const char *))objc_msgSend)(
        str_cls, sel_registerName("stringWithUTF8String:"), ".app");
    BOOL is_app = ((BOOL(*)(id, SEL, id))objc_msgSend)(path, sel_registerName("hasSuffix:"), suffix);
    if (!is_app) return;

    Class svc_cls = objc_getClass("SMAppService");
    if (svc_cls == Nil) return;
    id svc = ((id(*)(Class, SEL))objc_msgSend)(svc_cls, sel_registerName("mainAppService"));
    if (!svc) return;
    int64_t status = ((int64_t(*)(id, SEL))objc_msgSend)(svc, sel_registerName("status"));
    // Register when not registered yet (0 = NotRegistered, 3 = NotFound).
    // Respect 1 (Enabled) and 2 (RequiresApproval / disabled by user in System Settings).
    if (status == 0 || status == 3) {
        id err = nil;
        ((BOOL(*)(id, SEL, id *))objc_msgSend)(svc, sel_registerName("registerAndReturnError:"), &err);
    }
}

void nepali_date_clear_subviews(void *ns_view) {
    if (!ns_view) return;
    id view = (id)ns_view;
    SEL subviews_sel = sel_registerName("subviews");
    SEL count_sel = sel_registerName("count");
    SEL first_sel = sel_registerName("firstObject");
    SEL remove_sel = sel_registerName("removeFromSuperview");
    for (;;) {
        id arr = ((id(*)(id, SEL))objc_msgSend)(view, subviews_sel);
        if (!arr) break;
        uint64_t count = ((uint64_t(*)(id, SEL))objc_msgSend)(arr, count_sel);
        if (count == 0) break;
        id child = ((id(*)(id, SEL))objc_msgSend)(arr, first_sel);
        if (!child) break;
        ((void(*)(id, SEL))objc_msgSend)(child, remove_sel);
    }
}
