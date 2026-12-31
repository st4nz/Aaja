#include <dispatch/dispatch.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern void nepali_date_nav_cb(int64_t delta);
extern void nepali_date_wake_cb(void);
extern void nepali_date_memory_pressure_cb(void);
extern void nepali_date_tick_cb(void *ctx);
extern void nepali_date_menu_open_cb(void);
extern void nepali_date_menu_close_cb(void);
extern void nepali_date_check_update_cb(void);
extern void nepali_date_toggle_compact_cb(void);
extern void nepali_date_update_result_cb(const char *json, int64_t manual, int64_t ok);

static id g_nav_target = nil;
static dispatch_source_t g_timer = NULL;
static dispatch_source_t g_mem_source = NULL;
static int64_t g_menu_open = 0;

static int g_update_in_flight = 0;
static int64_t g_update_manual = 0;
static id g_update_buf = nil;
static const size_t MAX_UPDATE_BYTES = 65536;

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

static void nd_on_check_update(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    (void)sender;
    nepali_date_check_update_cb();
}

static void nd_on_toggle_compact(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    (void)sender;
    nepali_date_toggle_compact_cb();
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

static void nd_url_did_receive_data(id self, SEL _cmd, id session, id task, id data) {
    (void)self;
    (void)_cmd;
    (void)session;
    (void)task;
    if (!g_update_buf || !data) return;
    size_t cur_len = ((size_t(*)(id, SEL))objc_msgSend)(g_update_buf, sel_registerName("length"));
    size_t add_len = ((size_t(*)(id, SEL))objc_msgSend)(data, sel_registerName("length"));
    if (cur_len + add_len <= MAX_UPDATE_BYTES) {
        ((void(*)(id, SEL, id))objc_msgSend)(g_update_buf, sel_registerName("appendData:"), data);
    }
}

static void nd_url_did_complete(id self, SEL _cmd, id session, id task, id error) {
    (void)self;
    (void)_cmd;
    int64_t ok = 0;
    char *cstr = NULL;

    if (!error && task && g_update_buf) {
        id resp = ((id(*)(id, SEL))objc_msgSend)(task, sel_registerName("response"));
        int64_t code = resp ? ((int64_t(*)(id, SEL))objc_msgSend)(resp, sel_registerName("statusCode")) : 0;
        size_t len = ((size_t(*)(id, SEL))objc_msgSend)(g_update_buf, sel_registerName("length"));
        if (code == 200 && len > 0 && len <= MAX_UPDATE_BYTES) {
            const void *bytes = ((const void *(*)(id, SEL))objc_msgSend)(g_update_buf, sel_registerName("bytes"));
            if (bytes) {
                cstr = (char *)malloc(len + 1);
                if (cstr) {
                    memcpy(cstr, bytes, len);
                    cstr[len] = '\0';
                    ok = 1;
                }
            }
        }
    }

    int64_t manual = g_update_manual;
    if (g_update_buf) {
        ((void(*)(id, SEL))objc_msgSend)(g_update_buf, sel_registerName("release"));
        g_update_buf = nil;
    }
    if (session) {
        ((void(*)(id, SEL))objc_msgSend)(session, sel_registerName("finishTasksAndInvalidate"));
    }
    g_update_in_flight = 0;

    nepali_date_update_result_cb(cstr ? cstr : "", manual, ok);
    free(cstr);
}

static void nd_init_nav_target(void *ctx) {
    (void)ctx;
    Class base = objc_getClass("NSObject");
    Class cls = objc_allocateClassPair(base, "NepaliDateNavTarget", 0);
    if (cls != Nil) {
        class_addMethod(cls, sel_registerName("onNav:"), (IMP)nd_on_nav, "v@:@");
        class_addMethod(cls, sel_registerName("onWake:"), (IMP)nd_on_wake, "v@:@");
        class_addMethod(cls, sel_registerName("onCheckUpdate:"), (IMP)nd_on_check_update, "v@:@");
        class_addMethod(cls, sel_registerName("onToggleCompact:"), (IMP)nd_on_toggle_compact, "v@:@");
        class_addMethod(cls, sel_registerName("menuWillOpen:"), (IMP)nd_menu_will_open, "v@:@");
        class_addMethod(cls, sel_registerName("menuDidClose:"), (IMP)nd_menu_did_close, "v@:@");
        class_addMethod(cls, sel_registerName("URLSession:dataTask:didReceiveData:"), (IMP)nd_url_did_receive_data, "v@:@@@");
        class_addMethod(cls, sel_registerName("URLSession:task:didCompleteWithError:"), (IMP)nd_url_did_complete, "v@:@@@");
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

static id nd_nsstr(const char *s) {
    Class str_cls = objc_getClass("NSString");
    return ((id(*)(Class, SEL, const char *))objc_msgSend)(
        str_cls, sel_registerName("stringWithUTF8String:"), s ? s : "");
}

void nepali_date_check_update(int64_t manual) {
    if (g_update_in_flight) return;

    Class defs_cls = objc_getClass("NSUserDefaults");
    id defs = ((id(*)(Class, SEL))objc_msgSend)(defs_cls, sel_registerName("standardUserDefaults"));
    Class date_cls = objc_getClass("NSDate");
    id now_date = ((id(*)(Class, SEL))objc_msgSend)(date_cls, sel_registerName("date"));
    double now_ts = ((double(*)(id, SEL))objc_msgSend)(now_date, sel_registerName("timeIntervalSince1970"));
    id key = nd_nsstr("aaja.last_update_check");

    if (!manual && defs) {
        double last_ts = ((double(*)(id, SEL, id))objc_msgSend)(defs, sel_registerName("doubleForKey:"), key);
        if (last_ts > 0.0 && (now_ts - last_ts) < 86400.0) {
            return;
        }
    }
    if (defs) {
        ((void(*)(id, SEL, double, id))objc_msgSend)(defs, sel_registerName("setDouble:forKey:"), now_ts, key);
    }

    id delegate = (id)nepali_date_nav_target();
    Class url_cls = objc_getClass("NSURL");
    id url = ((id(*)(Class, SEL, id))objc_msgSend)(
        url_cls, sel_registerName("URLWithString:"),
        nd_nsstr("https://api.github.com/repos/st4nz/Aaja/releases/latest"));
    if (!url || !delegate) return;

    Class req_cls = objc_getClass("NSMutableURLRequest");
    id req = ((id(*)(Class, SEL, id))objc_msgSend)(req_cls, sel_registerName("requestWithURL:"), url);
    if (!req) return;
    ((void(*)(id, SEL, double))objc_msgSend)(req, sel_registerName("setTimeoutInterval:"), 10.0);
    ((void(*)(id, SEL, id, id))objc_msgSend)(
        req, sel_registerName("setValue:forHTTPHeaderField:"),
        nd_nsstr("application/vnd.github+json"), nd_nsstr("Accept"));
    ((void(*)(id, SEL, id, id))objc_msgSend)(
        req, sel_registerName("setValue:forHTTPHeaderField:"),
        nd_nsstr("Aaja/0.1.4"), nd_nsstr("User-Agent"));

    Class cfg_cls = objc_getClass("NSURLSessionConfiguration");
    id cfg = ((id(*)(Class, SEL))objc_msgSend)(cfg_cls, sel_registerName("ephemeralSessionConfiguration"));
    Class q_cls = objc_getClass("NSOperationQueue");
    id main_q = ((id(*)(Class, SEL))objc_msgSend)(q_cls, sel_registerName("mainQueue"));
    Class sess_cls = objc_getClass("NSURLSession");
    id session = ((id(*)(Class, SEL, id, id, id))objc_msgSend)(
        sess_cls, sel_registerName("sessionWithConfiguration:delegate:delegateQueue:"),
        cfg, delegate, main_q);
    if (!session) return;

    Class data_cls = objc_getClass("NSMutableData");
    g_update_buf = ((id(*)(Class, SEL))objc_msgSend)(data_cls, sel_registerName("alloc"));
    g_update_buf = ((id(*)(id, SEL))objc_msgSend)(g_update_buf, sel_registerName("init"));
    g_update_manual = manual;
    g_update_in_flight = 1;

    id task = ((id(*)(id, SEL, id))objc_msgSend)(session, sel_registerName("dataTaskWithRequest:"), req);
    if (task) {
        ((void(*)(id, SEL))objc_msgSend)(task, sel_registerName("resume"));
    } else {
        ((void(*)(id, SEL))objc_msgSend)(g_update_buf, sel_registerName("release"));
        g_update_buf = nil;
        ((void(*)(id, SEL))objc_msgSend)(session, sel_registerName("finishTasksAndInvalidate"));
        g_update_in_flight = 0;
    }
}

static void nd_startup_update_fire(void *ctx) {
    (void)ctx;
    nepali_date_check_update(0);
}

void nepali_date_schedule_startup_update_check(void) {
    dispatch_time_t when = dispatch_time(DISPATCH_TIME_NOW, 5LL * 1000000000LL);
    dispatch_after_f(when, dispatch_get_main_queue(), NULL, nd_startup_update_fire);
}

void nepali_date_set_update_target(void *ns_menu_item) {
    if (!ns_menu_item) return;
    id target = (id)nepali_date_nav_target();
    if (!target) return;
    ((void(*)(id, SEL, id))objc_msgSend)((id)ns_menu_item, sel_registerName("setTarget:"), target);
    ((void(*)(id, SEL, SEL))objc_msgSend)((id)ns_menu_item, sel_registerName("setAction:"), sel_registerName("onCheckUpdate:"));
}

void nepali_date_set_compact_target(void *ns_menu_item) {
    if (!ns_menu_item) return;
    id target = (id)nepali_date_nav_target();
    if (!target) return;
    ((void(*)(id, SEL, id))objc_msgSend)((id)ns_menu_item, sel_registerName("setTarget:"), target);
    ((void(*)(id, SEL, SEL))objc_msgSend)((id)ns_menu_item, sel_registerName("setAction:"), sel_registerName("onToggleCompact:"));
}

void nepali_date_style_settings_item(void *ns_menu_item, void *ns_submenu) {
    if (!ns_menu_item) return;
    id item = (id)ns_menu_item;
    Class img_cls = objc_getClass("NSImage");
    if (img_cls != Nil) {
        id sym = ((id(*)(Class, SEL, id, id))objc_msgSend)(
            img_cls, sel_registerName("imageWithSystemSymbolName:accessibilityDescription:"),
            nd_nsstr("gearshape"), nd_nsstr("Settings"));
        if (sym) {
            ((void(*)(id, SEL, id))objc_msgSend)(item, sel_registerName("setImage:"), sym);
        }
    }
    if (ns_submenu) {
        ((void(*)(id, SEL, id))objc_msgSend)(item, sel_registerName("setSubmenu:"), (id)ns_submenu);
    }
}

void nepali_date_set_item_hint(void *ns_menu_item, const char *subtitle, const char *tooltip) {
    if (!ns_menu_item) return;
    id item = (id)ns_menu_item;
    if (subtitle && subtitle[0] != '\0') {
        ((void(*)(id, SEL, id))objc_msgSend)(item, sel_registerName("setSubtitle:"), nd_nsstr(subtitle));
    }
    if (tooltip && tooltip[0] != '\0') {
        ((void(*)(id, SEL, id))objc_msgSend)(item, sel_registerName("setToolTip:"), nd_nsstr(tooltip));
    }
}

void nepali_date_set_gear_icon(void *ns_button) {
    if (!ns_button) return;
    Class img_cls = objc_getClass("NSImage");
    if (img_cls == Nil) return;
    id sym = ((id(*)(Class, SEL, id, id))objc_msgSend)(
        img_cls, sel_registerName("imageWithSystemSymbolName:accessibilityDescription:"),
        nd_nsstr("gearshape"), nd_nsstr("Settings"));
    if (sym) {
        ((void(*)(id, SEL, id))objc_msgSend)((id)ns_button, sel_registerName("setImage:"), sym);
    }
}

void nepali_date_set_btn_update_target(void *ns_button) {
    if (!ns_button) return;
    id target = (id)nepali_date_nav_target();
    if (!target) return;
    ((void(*)(id, SEL, id))objc_msgSend)((id)ns_button, sel_registerName("setTarget:"), target);
    ((void(*)(id, SEL, SEL))objc_msgSend)((id)ns_button, sel_registerName("setAction:"), sel_registerName("onCheckUpdate:"));
}

void nepali_date_set_btn_quit_target(void *ns_button) {
    if (!ns_button) return;
    Class app_cls = objc_getClass("NSApplication");
    id app = ((id(*)(Class, SEL))objc_msgSend)(app_cls, sel_registerName("sharedApplication"));
    if (!app) return;
    ((void(*)(id, SEL, id))objc_msgSend)((id)ns_button, sel_registerName("setTarget:"), app);
    ((void(*)(id, SEL, SEL))objc_msgSend)((id)ns_button, sel_registerName("setAction:"), sel_registerName("terminate:"));
}

struct NdRect { double x, y, w, h; };

void nepali_date_add_switch(void *parent_view, double x, double y, double w, double h, int64_t is_on) {
    if (!parent_view) return;
    Class sw_cls = objc_getClass("NSSwitch");
    id target = (id)nepali_date_nav_target();
    if (sw_cls == Nil || !target) return;
    id sw = ((id(*)(Class, SEL))objc_msgSend)(sw_cls, sel_registerName("alloc"));
    struct NdRect frame = { x, y, w, h };
    sw = ((id(*)(id, SEL, struct NdRect))objc_msgSend)(sw, sel_registerName("initWithFrame:"), frame);
    if (!sw) return;
    ((void(*)(id, SEL, int64_t))objc_msgSend)(sw, sel_registerName("setState:"), is_on ? 1 : 0);
    ((void(*)(id, SEL, id))objc_msgSend)(sw, sel_registerName("setTarget:"), target);
    ((void(*)(id, SEL, SEL))objc_msgSend)(sw, sel_registerName("setAction:"), sel_registerName("onToggleCompact:"));
    ((void(*)(id, SEL, id))objc_msgSend)((id)parent_view, sel_registerName("addSubview:"), sw);
    ((void(*)(id, SEL))objc_msgSend)(sw, sel_registerName("release"));
}

int64_t nepali_date_get_pref(const char *key) {
    if (!key) return 0;
    Class defs_cls = objc_getClass("NSUserDefaults");
    id defs = ((id(*)(Class, SEL))objc_msgSend)(defs_cls, sel_registerName("standardUserDefaults"));
    if (!defs) return 0;
    return ((int64_t(*)(id, SEL, id))objc_msgSend)(defs, sel_registerName("integerForKey:"), nd_nsstr(key));
}

void nepali_date_set_pref(const char *key, int64_t value) {
    if (!key) return;
    Class defs_cls = objc_getClass("NSUserDefaults");
    id defs = ((id(*)(Class, SEL))objc_msgSend)(defs_cls, sel_registerName("standardUserDefaults"));
    if (!defs) return;
    ((void(*)(id, SEL, int64_t, id))objc_msgSend)(defs, sel_registerName("setInteger:forKey:"), value, nd_nsstr(key));
}

void nepali_date_show_alert(const char *title, const char *body, const char *primary, const char *secondary, const char *open_url) {
    Class app_cls = objc_getClass("NSApplication");
    id app = ((id(*)(Class, SEL))objc_msgSend)(app_cls, sel_registerName("sharedApplication"));
    if (app) {
        ((void(*)(id, SEL, BOOL))objc_msgSend)(app, sel_registerName("activateIgnoringOtherApps:"), 1);
    }
    Class alert_cls = objc_getClass("NSAlert");
    id alert = ((id(*)(Class, SEL))objc_msgSend)(alert_cls, sel_registerName("alloc"));
    alert = ((id(*)(id, SEL))objc_msgSend)(alert, sel_registerName("init"));
    if (!alert) return;

    ((void(*)(id, SEL, id))objc_msgSend)(alert, sel_registerName("setMessageText:"), nd_nsstr(title));
    ((void(*)(id, SEL, id))objc_msgSend)(alert, sel_registerName("setInformativeText:"), nd_nsstr(body));
    if (primary && primary[0] != '\0') {
        ((id(*)(id, SEL, id))objc_msgSend)(alert, sel_registerName("addButtonWithTitle:"), nd_nsstr(primary));
    }
    if (secondary && secondary[0] != '\0') {
        ((id(*)(id, SEL, id))objc_msgSend)(alert, sel_registerName("addButtonWithTitle:"), nd_nsstr(secondary));
    }

    int64_t resp = ((int64_t(*)(id, SEL))objc_msgSend)(alert, sel_registerName("runModal"));
    ((void(*)(id, SEL))objc_msgSend)(alert, sel_registerName("release"));

    if (resp == 1000 && open_url && open_url[0] != '\0') {
        Class url_cls = objc_getClass("NSURL");
        id url = ((id(*)(Class, SEL, id))objc_msgSend)(url_cls, sel_registerName("URLWithString:"), nd_nsstr(open_url));
        if (url) {
            Class ws_cls = objc_getClass("NSWorkspace");
            id ws = ((id(*)(Class, SEL))objc_msgSend)(ws_cls, sel_registerName("sharedWorkspace"));
            if (ws) {
                ((BOOL(*)(id, SEL, id))objc_msgSend)(ws, sel_registerName("openURL:"), url);
            }
        }
    }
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

static void nd_memory_pressure_fire(void *ctx) {
    (void)ctx;
    nepali_date_memory_pressure_cb();
}

static void nd_init_memory_pressure(void *ctx) {
    (void)ctx;
    g_mem_source = dispatch_source_create(DISPATCH_SOURCE_TYPE_MEMORYPRESSURE, 0,
        DISPATCH_MEMORYPRESSURE_WARN | DISPATCH_MEMORYPRESSURE_CRITICAL, dispatch_get_main_queue());
    if (g_mem_source != NULL) {
        dispatch_source_set_event_handler_f(g_mem_source, nd_memory_pressure_fire);
        dispatch_resume(g_mem_source);
    }
}

void nepali_date_register_memory_pressure(void) {
    static dispatch_once_t once;
    dispatch_once_f(&once, NULL, nd_init_memory_pressure);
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
    id name = nd_nsstr("NSWorkspaceDidWakeNotification");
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
    id suffix = nd_nsstr(".app");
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
